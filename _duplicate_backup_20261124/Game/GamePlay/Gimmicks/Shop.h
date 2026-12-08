#pragma once
#include "Common/Manager/Resources/JsonReloadSignal.h"
#include "Common/UI/Canvas.h"
#include "Common/UI/Button/FunctionButton.h"
#include "Common/UI/Image.h"
#include "Game/GamePlay/Actor/Player.h"
#include "Game/GamePlay/Data/ShopData.h"
#include "Game/GamePlay/Data/ProductData.h"
#include "Game/GamePlay/Gimmicks/IGImmick.h"
#include "Message/InputGroup.h"

class Shop : public GameObject , public IGimmick, public InputGroup
{
public:

	void Initialize(const GameContext& gameContext) override;
	void Update(float elapsedTime, const GameContext& gameContext, Camera& camera)  override;
	void Render(const GameContext& gameContext, SimpleMath::Matrix view)  override;
	void RenderText()  override;
	void Finalize()  override;
	void Open();
	void Close();

	bool Interact() override;
	bool CanInteract() const override;

	bool IsActive() override { return true; }

	bool OnInputAccept([[maybe_unused]] Message::InputEvent input) override;

	void OnTriggerEnter([[maybe_unused]] Collider* mine, [[maybe_unused]] Collider* other, [[maybe_unused]] GameObject* otherObj, [[maybe_unused]] const CollisionInfo& info) override;
	void OnTriggerExit([[maybe_unused]] Collider* mine, [[maybe_unused]] Collider* other, [[maybe_unused]] GameObject* otherObj) override;

	Shop(const SimpleMath::Vector3& pos, const ShopData& data);

private:

	std::string m_name;	// 店名
	Player* m_user = nullptr;		// 購入者
	Canvas m_shopCanvas;// キャンバス
	int m_purducNum;	// 商品数
	bool m_playerIsIn;	// プレイヤーが範囲内にいるか
	Text* m_ownerMessage;// オーナーのメッセージ
	Text* m_playerMoney;// 所持金テキスト

	bool m_isClosed;	// 閉店中か
	bool m_isActive;	// 動作できるか

	Collider* m_body = nullptr;	// ボディ
	Collider* m_search = nullptr;	// search

	const ShopData* m_data;		// この店のデータ

	// ---- 店主のメッセージ ---- //
	static constexpr std::wstring_view GREETING = L"いらっしゃい";
	static constexpr std::wstring_view THANKS = L"ありがとうな!";
	static constexpr std::wstring_view FAIL = L"金なしに用はないよ...";
	static constexpr std::wstring_view FULL = L"鞄の空きがないみたいだね...";
	static constexpr std::wstring_view SOLDOUT = L"すまねえ\nもう売り切れちまったよ";
	static constexpr std::wstring_view LEAVE = L"また来てな";
	static constexpr std::string_view OWNER_MODEL_PATH = "ShopOwner";

	static constexpr SimpleMath::Vector3 OWNER_POS = { 1.0f, 0.0f, 0.0f };	// 店主の位置
	static constexpr SimpleMath::Vector3 CAMERA_POS = { 0.0f, 0.0f, 3.0f };	// 開店時のカメラの目標地点

	using ProductList = std::tuple<std::unique_ptr<Text>, std::unique_ptr<Text>,std::unique_ptr<Text>, std::unique_ptr<Image>, std::unique_ptr<FunctionButton>>;

	static constexpr int COLUMN_COUNT = std::tuple_size_v<ProductList>;
	static constexpr float ROW_HEIGHT = 100.0f;	// 列の縦幅
	static constexpr std::array<float, COLUMN_COUNT> COLUMN_WIDTH = {
		0, 240, 480, 720, 960
	};

private:

	// データの適応
    void ApplyData();
    JsonReloadSubscription m_reloadSubscription;

	// 商品購入
	void Publish(const ProductData& data);
};


