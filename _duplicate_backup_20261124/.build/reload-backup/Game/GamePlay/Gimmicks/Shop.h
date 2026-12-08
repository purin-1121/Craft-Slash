#pragma once
#include "Common/UI/Canvas.h"
#include "Game/GamePlay/Actor/Player.h"
#include "Game/GamePlay/Data/ShopData.h"
#include "Game/GamePlay/Gimmicks/IGImmick.h"

class Shop : public GameObject , public IGimmick, public IInputObserver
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
	Player* m_user;		// 購入者
	Canvas m_shopCanvas;// キャンバス
	int m_purducNum;	// 商品数
	bool m_playerIsIn;	// プレイヤーが範囲内にいるか

	bool m_isActive;

	Collider* m_body;
	Collider* m_search;

	const ShopData* m_data;

	static constexpr std::wstring_view THANKS = L"ありがとうな!";
	static constexpr std::wstring_view FAIL = L"金なしに用はないよ...";
	static constexpr std::wstring_view SOLDOUT = L"すまねえ\nもう売り切れちまったよ";
	static constexpr std::string_view OWNER_MODEL_PATH = "ShopOwner";

	static constexpr SimpleMath::Vector3 OWNER_POS = { 1.0f, 0.0f, 0.0f };
	static constexpr SimpleMath::Vector3 CAMERA_POS = { 0.0f, 0.0f, 2.0f };

};

