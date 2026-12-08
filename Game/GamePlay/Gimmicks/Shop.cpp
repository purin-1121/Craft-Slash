#include "pch.h"
#include "Shop.h"
#include "Common/Manager/Resources/JsonDataManager.h"
#include "Common/Collider/ColliderDataApply.h"
#include "Common/UI/List/List.h"
#include "Common/UI/Button/FunctionButton.h"
#include "Lib/CameraManager.h"
#include "Tools/TextConverter.h"



void Shop::Initialize(const GameContext& gameContext)
{
	// 文字表示の背景
	m_shopCanvas.CreateUI(
		"MessageBack",
		new Image({ 50, 50 }, { 0.2f, 0.2f, 0.2f, 0.7f }, { 400, 200 })
	);

	// 店主の文字
	m_shopCanvas.CreateUI(
		"OwnerMessage",
		new Text(GREETING.data(), { 100, 100 })
	);

	// プレイヤーの所持金
	m_shopCanvas.CreateUI(
		"PlayerMoney",
		new Text(L"所持金:", { 1000, 100 })
	);

	std::vector<ProductList> row;

	int count = 0;
	for (auto& name : m_data->products)
	{
		auto product = JsonDataManager<ProductData>::GetInstance().GetData(name);

		if (product == nullptr)
			continue;

		auto imagePath = ToWString("none");

		row.emplace_back(
			std::make_unique<Text>
				(ToWString(product->name),SimpleMath::Vector2{COLUMN_WIDTH[0], 360 + ROW_HEIGHT * count}),
			std::make_unique<Text>
				(std::to_wstring(product->premium), SimpleMath::Vector2{COLUMN_WIDTH[1], 360 + ROW_HEIGHT * count}),
			std::make_unique<Text>
				(std::to_wstring(product->price), SimpleMath::Vector2{COLUMN_WIDTH[2], 360 + ROW_HEIGHT * count}),
			std::make_unique<Image>
				(SimpleMath::Vector2{ COLUMN_WIDTH[3], 360 + ROW_HEIGHT * count }, SimpleMath::Color{ Colors::White }, SimpleMath::Vector2{ 1, 1 }, imagePath),
			std::make_unique<FunctionButton>
				([&, pro = product]() mutable {Publish(*pro);}, SimpleMath::Vector3{COLUMN_WIDTH[4], 360 + ROW_HEIGHT * count, 0.0f}, this)
		);

		count++;
	}

	// 商品リストを作成
	m_shopCanvas.CreateUI(
		"ProductList",
		new List<Text, Text, Text, Image, FunctionButton>(
			SimpleMath::Vector2{0, 360}, 
			std::array<std::wstring, COLUMN_COUNT>{L"商品名", L"希少度", L"価格", L"画像", L""},
			1200, 80, SimpleMath::Vector3{1280, 360, 0},
			COLUMN_WIDTH, ROW_HEIGHT, std::array<float, COLUMN_COUNT>{200, 200, 200, 200, 200},
			std::move(row)
		)
	);

	auto list = m_shopCanvas.SammonUI<List<Text, Text, Text, Image, FunctionButton>>("ProductList");
	// ボタンの並び替えを設定
	list->SetSortButton<0>([](const Text& a, const Text& b){return a.GetText() < b.GetText();});
	list->SetSortButton<1>([](const Text& a, const Text& b){return std::stoi(a.GetText()) < std::stoi(b.GetText());});
	list->SetSortButton<2>([](const Text& a, const Text& b){return std::stoi(a.GetText()) < std::stoi(b.GetText());});

	// ---- 店主のテキスト ---- //
	m_ownerMessage = m_shopCanvas.SammonUI<Text>("OwnerMessage");
	m_ownerMessage->SetDisplayType(Text::DisPlayType::Step);
	m_ownerMessage->SetDisplayTime(0.5f);

	m_playerMoney = m_shopCanvas.SammonUI<Text>("PlayerMoney");

	// ---- 商品一覧の作成 ---- //

	// キャンバスの初期化
	m_shopCanvas.Initialize(gameContext);

}

void Shop::Update(float elapsedTime, const GameContext& gameContext, [[maybe_unused]]Camera& camera)
{
	// カメラのエフェクトがなかったら
	if (!CameraManager::GetInstance().Effecting())
	{
		// キャンバスの更新
		m_shopCanvas.Update(gameContext, elapsedTime);

		// テキスト表示完了かつ店が稼働している
		if(m_ownerMessage->ComplateDisplay() && m_isActive && m_isClosed)
		{
			m_isActive = false;
			// カメラのリセット処理
			CameraManager::GetInstance().StartEffect<CameraEffect::Reset>();
		}
		// すべて完了したら場合(カメラの動き、テキストの動き、店締め)
		else if(m_isClosed && !m_isActive)
		{
			// ゲームを通常に戻す
			GameState state = GameState::Normal;
			EventBus::GetInstance()->Publish(Message::EventID::CHANGE_GAME_STATE, &state);
		}
	}
}

void Shop::Render(const GameContext& gameContext, SimpleMath::Matrix view)
{		
	auto& draw = Draw::GetInstance();

	// 店主描画
	auto world = SimpleMath::Matrix::CreateTranslation(GetPosition() + OWNER_POS);
	//draw.DrawModel(gameContext, world, view, ObjectLib::GetModel(OWNER_MODEL_PATH.data()));

	// 店描画
	world = SimpleMath::Matrix::CreateTranslation(GetPosition());
	auto context = gameContext.deviceResources.GetD3DDeviceContext();
	draw.DrawModel(gameContext, world, view, ObjectLib::GetModel(m_data->modelPath), [&]() {
		context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);
		context->RSSetState(gameContext.commonStates.CullClockwise());
		});

	if (!m_isActive || CameraManager::GetInstance().Effecting())
		return;

}

void Shop::RenderText()
{
	if (!m_isActive || CameraManager::GetInstance().Effecting())
		return;

	m_shopCanvas.RenderText();
}

void Shop::Finalize()
{
	// キャンバスの終了処理
	m_shopCanvas.Finalize();
}

void Shop::Open()
{
}

void Shop::Close()
{
	m_isClosed = true;
	m_ownerMessage->SetText(LEAVE.data());
    Mouse::Get().SetMode(Mouse::MODE_RELATIVE);
	ShowCursor(false);
}

bool Shop::Interact()
{
	if (!CanInteract())
		return false;

	// カメラの位置
	const auto cameraPosition = GetPosition() + CAMERA_POS;
	// ショップの位置
	const auto targetPosition = GetPosition();
	// カメラのビュー行列作成
	const auto cameraWorld = SimpleMath::Matrix::CreateLookAt(
		cameraPosition, targetPosition, SimpleMath::Vector3::Up).Invert();
	// クオータニオンを抽出
	const auto cameraRotation = SimpleMath::Quaternion::CreateFromRotationMatrix(cameraWorld);
	// スライドエフェクトの作成
	CameraManager::GetInstance().StartEffect<CameraEffect::SlideIn>(cameraPosition, cameraRotation, 0.5f);
	m_isActive = true;
	// テキストの初期化
	m_ownerMessage->SetText(GREETING.data());
	// ゲームの状態をショップ状態に
	GameState state = GameState::Shop;
	EventBus::GetInstance()->Publish(Message::EventID::CHANGE_GAME_STATE, &state);

	m_playerMoney->SetText(L"所持金" + std::to_wstring(m_user->GetWallet().GetBalance()));
	ShowCursor(true);
	Mouse::Get().SetMode(Mouse::MODE_ABSOLUTE);
	m_isClosed = false;

	return true;
}

// プレイヤーが範囲内かつプレイヤーを所持している
bool Shop::CanInteract() const
{
	return m_playerIsIn && m_user != nullptr && !CameraManager::GetInstance().Effecting();
}

bool Shop::OnInputAccept(Message::InputEvent input)
{
	switch (input)
	{
	case Message::InputEvent::OPEN:
		if (!m_isActive)
			Interact();
		else
			Close();
		break;
	case Message::InputEvent::BUTTONINVOKE:
		InputGroup::OnInputAccept(input);
		break;
	default:
		break;
	}
	return false;
}

void Shop::OnTriggerEnter(Collider* mine, Collider* other, GameObject* otherObj, [[maybe_unused]]const CollisionInfo& info)
{
	if (mine == m_search && other->GetTag() == ColliderTag::Player)
	{
		m_playerIsIn = true;
		m_user = dynamic_cast<Player*>(otherObj);
	}
}

void Shop::OnTriggerExit(Collider* mine, Collider* other,[[maybe_unused]] GameObject* otherObj)
{
	if (mine == m_search && other->GetTag() == ColliderTag::Player)
	{
		m_playerIsIn = false;
		m_user = nullptr;
	}
}

Shop::Shop(const SimpleMath::Vector3& pos, const ShopData& data)
	: GameObject(pos, SimpleMath::Vector3::Zero, GameState::Normal | GameState::Shop, 10000)
	, InputGroup(InputManager::GetInstance())
	, m_data{&data}
	, m_isActive{false}
	, m_playerIsIn{}
	, m_isClosed{}
{
    ApplyData();
	// データが更新されたときにコライダーも更新する
    m_reloadSubscription = JsonDataManager<ShopData>::GetInstance().SubscribeReload([this] { ApplyData(); });
	SetKinematic(false);
}

void Shop::ApplyData()
{
	// 新しいデータをもとに更新
    m_body = ColliderDataApply::Apply(*this, m_body, m_data->body);
    auto search = m_data->search;
    search.type = "Sphere";
    m_search = ColliderDataApply::Apply(*this, m_search, search, true);
    UpdateCollider();
}

void Shop::Publish(const ProductData& data)
{
	auto& wallet = m_user->GetWallet();

	// 所持金が足らなかった場合
	if (!wallet.TrySpend(data.price))
		m_ownerMessage->SetText(FAIL.data());
	// プレイヤーのスロットに空きがなかった場合
	else if (m_user->NoneEmptySlot(data.itemID))
		m_ownerMessage->SetText(FULL.data());
	// 購入
	else
	{
		// 所持金から引く
		wallet.Substruct(data.price);
		// アイテム追加
		m_user->CollectItem(data.itemID);
		m_ownerMessage->SetText(THANKS.data());
	}

	// 所持金テキストを更新
	m_playerMoney->SetText(L"所持金 : " + std::to_wstring(m_user->GetWallet().GetBalance()));


}
