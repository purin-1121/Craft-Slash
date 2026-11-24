#pragma once
#include "Tools/GameContext.h"
#include "Common/Collider/CollisionManager.h"
#include "Item.h"
#include "InventryData.h"

class Canvas;
class Camera;
namespace DirectX { inline namespace DX11 { class ModelMeshPart; } }

// アイテムの基本情報
struct ItemSetting {
	int value = 0;
	ItemMask type = ItemFlag::WOOD;
	std::string name = "wood"; // アイテムの名前
	std::string modelName = "Meat";	// モデル参照用の名前
};

// お金(Itemとは別)
struct Coin : public GameObject
{

};

class ItemManager
{

public:

	ItemManager(const int& itemCount);
	~ItemManager() = default;

	void Initialize(Canvas&, const GameContext& gameContext);
	void Update(float elapsedTime, SimpleMath::Vector3 pos, const GameContext& gameContext, Camera& camera, const GameState& currentMask)  ;
	void Render(const GameContext& gameContext, SimpleMath::Matrix view)  ;
	void RenderText()  ;
	void RenderBounding(const GameContext& gameContext, SimpleMath::Matrix view)  ;
	void Finalize()  ;

	// ------ Get ------ //
	std::vector<std::unique_ptr<Item>>& GetItems() { return m_items; }
	ItemMask GetItemType(int index) { return m_items[index]->GetType(); }
	int MaxItems() { return static_cast<int>(m_items.size()); }

	// ------ Set ------ //
	void ClearItem(bool flag, int index) { m_items[index]->SetActive(flag); }
	
	// ------ Add ------ //

	// ------ Other ------ //
	// void CreateItem(Item item) { item = item; }
	// アイテム初期化
	void InitItem(SimpleMath::Vector3 pos, ItemMask type, SimpleMath::Vector3 vec = SimpleMath::Vector3::Zero, int index = -1);
	void PostUpdate();
	// アイテム削除
	void DisposeItem(Item* item);


	// ---- メンバ変数 ---- //
private:

	// ---- 定数 ---- //
	// 最大速度
	static constexpr float MAX_SPEED = 15.0f;
	// 最大操舵力
	static constexpr float MAX_FORCE = 0.88f;

	// ---- 基本のパラメータ ---- //
	// アイテム
	std::vector<std::unique_ptr<Item>> m_items;	// アイテムの数
	// アイテムの種類と対応するオブジェクト
	std::unordered_map<ItemMask, std::vector<Item*>> m_itemMap;
	// アイテムの情報プール
	std::unordered_map<ItemMask, ItemSetting> m_itemPool;
	// アイテムの数
	int m_itemCount;

	// ---- インスタンス描画関連 ---- //
    // パーツごとの頂点構成に、インスタンス行列の入力を追加したレイアウト。
	std::unordered_map<const DirectX::ModelMeshPart*, Microsoft::WRL::ComPtr<ID3D11InputLayout>> m_instanceLayouts;
    // 全アイテム共通のビュー・射影行列をGPUへ渡す定数バッファ。
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_viewProjectionBuffer;
    // 毎フレーム再利用する作業用配列。アイテムと行列の添字を対応させる。
    std::vector<Item*> m_visibleItems;
    std::vector<SimpleMath::Matrix> m_instanceWorlds;
    // 距離による描画対象の判定に使うプレイヤー位置。
    SimpleMath::Vector3 m_renderOrigin;
	// 最大アイテム数分のワールド行列を保持する、スロット1用の頂点バッファ。
	Microsoft::WRL::ComPtr<ID3D11Buffer> m_instanceBuffer;
	Microsoft::WRL::ComPtr<ID3D11VertexShader> m_instanceVertexShader;
	Microsoft::WRL::ComPtr<ID3D11PixelShader> m_instancePixelShader;


	// ---- デバッグ用 ---- //
	// 今activeなアイテムの数
	int m_num;

	// ---- メンバ関数 ---- //
private:

	void LoadItemData();

};

