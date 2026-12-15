
#pragma once

#include <stdexcept>
#include <vector>
#include <unordered_map>
#include "Message/EventBus.h"
#include "DataPath.h"
#include "JsonReloadSignal.h"


template<typename T>
class JsonDataManager
{
public:

	using DataList = std::vector<std::unique_ptr<T>>;
	using DataMap = std::unordered_map<std::string, DataList>;

    // オブジェクトデータの取得
    T* GetData(std::string_view key)
    {
        auto it = m_datas.find(std::string(key));

        if (it == m_datas.end() || it->second.empty())
            return nullptr;

        const auto count = m_activeCounts.find(std::string(key));
        if (count != m_activeCounts.end() && count->second == 0) return nullptr;
        return it->second.front().get();
    }

	// オブジェクトのデータ取得
    std::vector<T> GetDataList(std::string_view key) const
    {
        std::vector<T> result;

        auto it = m_datas.find(std::string(key));

        if (it == m_datas.end())
            return result;

        result.reserve(it->second.size());

        const auto count = m_activeCounts.find(std::string(key));
        const std::size_t active = count == m_activeCounts.end() ? it->second.size() : count->second;
        for (std::size_t i = 0; i < active; ++i)
        {
            const auto& data = it->second[i];
            if (data)
                result.push_back(*data);
        }

        return result;
    }
    // 全データの取得
    DataMap& GetDatas() { return m_datas; }
    JsonReloadSubscription SubscribeReload(std::function<void()> callback)
    {
        return m_reloadCompleted.Subscribe(std::move(callback));
    }

    
	~JsonDataManager() {};

	static JsonDataManager& GetInstance()
	{
		static JsonDataManager instance(
			JsonDataPath<T>::value
		);

		return instance;
	}

private:

	JsonDataManager(const std::string& path)
		:m_datas{}
		, m_path{path}
	{
		RoadData(path);
		EventBus::GetInstance()->Subscribe(Message::EventID::RELOAD, [this](void*) {
            RoadData(m_path); 
            });
	}

    JsonReloadSignal m_reloadCompleted;
    DataMap m_datas;
	std::string m_path;

    // データの読み込み
    void RoadData(const std::string& path)
    {
        // 仮のデータマップ
        std::unordered_map<std::string, std::vector<T>> parsed;
        try
        {
            // path は JsonDataPath<T>::value から渡される。
            // RoadData はコンストラクタと RELOAD の両方から呼ばれるため、
            // 初回も再読み込みも同じファイルを同じ手順で処理する。
            auto j = nlohmann::json::parse(StorageManager::LoadTextFile(path));

            if constexpr (std::is_same_v<T, EnemyData>)
            {
                // EnemyData.json のルートがオブジェクトなら、
                // { "Infantry": "Enemies/Infantry.json" } のようなパス一覧として扱う。
                // 従来の敵データが配列で書かれていれば、その配列を後続処理に渡す。
                if (j.is_object())
                {
                    // 例: Resources/Jsons/EnemyData.json → Resources/Jsons
                    // 個別 JSON の相対パスは、一覧ファイルがある場所を基準にする。
                    const auto directory = std::filesystem::path(path).parent_path();
                    auto enemies = nlohmann::json::array();

                    for (const auto& [name, file] : j.items())
                    {
                        // name は ObjectFactory が検索に使う敵名。
                        // file は一覧に書かれた、個別 JSON への相対パス。
                        const auto relative = std::filesystem::path(file.get<std::string>());
                        if (relative.empty() || relative.has_root_path())
                            throw std::runtime_error("Expected a relative enemy JSON path: " + name);

                        const auto childPath = (directory / relative).string();

                        try
                        {
                            auto enemy = nlohmann::json::parse(
                                StorageManager::LoadTextFile(childPath));

                            // 個別ファイルには、従来の配列から取り出した敵1件を置く。
                            // 後続処理は JSON 内の name を検索キーに使うため、
                            // 一覧のキーと一致することを確認する。
                            // Comment を持つオブジェクトは既存ループで読み飛ばされるので、
                            // 個別ファイルに入っていた場合はここでエラーにする。
                            if (!enemy.is_object() || enemy.contains("Comment") ||
                                !enemy.contains("name") || !enemy["name"].is_string() ||
                                enemy["name"].get<std::string>() != name)
                            {
                                throw std::runtime_error("Expected enemy data with name: " + name);
                            }

                            enemies.push_back(std::move(enemy));
                        }
                        catch (const std::exception& e)
                        {
                            // 外側の catch は一覧のパスを出力する。
                            // ここで個別ファイルのパスも足すと、失敗したファイルが分かる。
                            throw std::runtime_error(childPath + ": " + e.what());
                        }
                    }

                    // 全ファイルが読めたら、既存ローダーが扱える敵データの配列にする。
                    // 型への変換も含めて全件成功した後、既存処理が保存済みデータを上書きする。
                    // 生成済みの Enemy が持っている EnemyData のアドレスはそのまま使える。
                    j = std::move(enemies);
                }
            }

            // 敵のパス一覧はここまでに配列へ変換済み。
            // 武器、ショップ、ボスの攻撃設定なども、従来どおり配列として読み込む。
            if (!j.is_array())
                throw std::runtime_error("JSON root must be an array");

            for (const auto& item : j)
            {
                // オブジェクト以外、またはコメントの場合は次へ
                if (!item.is_object() || item.contains("Comment")) 
                    continue;

                // 名前を含んでいてかつ文字列の場合マップに追加
                if (item.contains("name") && item["name"].is_string())
                    parsed[item["name"].get<std::string>()] = {item.get<T>()};
                else
                    // アイテム分ループ
                    for (const auto& [name, group] : item.items())
                    {
                        // 要素が配列じゃない場合は次へ
                        if (!group.is_array()) 
                            continue;
                        // マップから要素を参照
                        auto& values = parsed[name];
                        // 要素がオブジェクトかつコメントじゃない場合は追加
                        for (const auto& element : group)
                            if (element.is_object() && !element.contains("Comment"))
                                values.push_back(element.get<T>());
                    }
            }
        }
        catch (const std::exception& e)
        {
            const auto message = "JSON reload failed: " + path + "\n" + e.what() + "\n";
            OutputDebugStringA(message.c_str());
            return;
        }

        for (auto& [name, values] : parsed)
        {
            // 既存のマップからデータを参照
            auto& list = m_datas[name];
            // 要素数ループ
            for (std::size_t i = 0; i < values.size(); ++i)
            {
                // リスト内だったら
                if (i < list.size()) 
                    // 要素を移し替える
                    *list[i] = std::move(values[i]);
                else 
                    // 要素を追加する
                    list.push_back(std::make_unique<T>(std::move(values[i])));
            }
            // アクティブカウントに要素を指定
            m_activeCounts[name] = values.size();
        }

        // マップに指定の名前がなかったらアクティブカウントを0に
        for (const auto& [name, list] : m_datas)
            if (!parsed.contains(name)) 
                m_activeCounts[name] = 0;

        m_reloadCompleted.Publish();
    }
    std::unordered_map<std::string, std::size_t> m_activeCounts;
};