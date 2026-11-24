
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
            // JSONの読み込み
            const auto j = nlohmann::json::parse(StorageManager::LoadTextFile(path));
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