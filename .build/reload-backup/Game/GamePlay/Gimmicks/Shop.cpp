#include "pch.h"
#include "Shop.h"
#include "Lib/CameraManager.h"



void Shop::Initialize(const GameContext& gameContext)
{	
}

void Shop::Update(float elapsedTime, const GameContext& gameContext, Camera& camera)
{
	if (!m_isActive)
		return;

}

void Shop::Render(const GameContext& gameContext, SimpleMath::Matrix view)
{		
	auto& draw = Draw::GetInstance();

	// 店主描画
	auto world = SimpleMath::Matrix::CreateTranslation(GetPosition() + OWNER_POS);
	//draw.DrawModel(gameContext, world, view, ObjectLib::m_models[OWNER_MODEL_PATH.data()].get());

	// 店描画
	world = SimpleMath::Matrix::CreateTranslation(GetPosition());
	auto context = gameContext.deviceResources.GetD3DDeviceContext();
	draw.DrawModel(gameContext, world, view, ObjectLib::m_models[m_data->modelPath].get(), [&]() {
		context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);
		context->RSSetState(gameContext.commonStates.CullClockwise());
		});
}

void Shop::RenderText()
{
	if (!m_isActive)
		return;

	m_shopCanvas.RenderText();
}

void Shop::Finalize()
{
}

void Shop::Open()
{
}

void Shop::Close()
{
	m_isActive = false;
}

bool Shop::Interact()
{
	if (!CanInteract())
		return false;

	const auto cameraPosition = GetPosition() + CAMERA_POS;
	const auto targetPosition = GetPosition();
	const auto cameraWorld = SimpleMath::Matrix::CreateLookAt(
		cameraPosition, targetPosition, SimpleMath::Vector3::Up).Invert();
	const auto cameraRotation = SimpleMath::Quaternion::CreateFromRotationMatrix(cameraWorld);
	CameraManager::GetInstance().StartEffect<CameraEffect::SlideIn>(cameraPosition, cameraRotation, 0.5f);
	m_isActive = true;

	return true;
}

// プレイヤーが範囲内かつプレイヤーを所持している
bool Shop::CanInteract() const
{
	return m_playerIsIn && m_user != nullptr;
}

bool Shop::OnInputAccept(Message::InputEvent input)
{
	switch (input)
	{
	case Message::InputEvent::OPEN:
		if(!m_isActive)
			Interact();
		break;
	default:
		break;
	}
	return false;
}

void Shop::OnTriggerEnter(Collider* mine, Collider* other, GameObject* otherObj, const CollisionInfo& info)
{
	if (mine == m_search && other->GetTag() == ColliderTag::Player)
	{
		m_playerIsIn = true;
		m_user = dynamic_cast<Player*>(otherObj);
	}
}

void Shop::OnTriggerExit(Collider* mine, Collider* other, GameObject* otherObj)
{
	if (mine == m_search && other->GetTag() == ColliderTag::Player)
	{
		m_playerIsIn = false;
		m_user = nullptr;
	}
}

Shop::Shop(const SimpleMath::Vector3& pos, const ShopData& data)
	: GameObject(pos, SimpleMath::Vector3::Zero, 10000)
	, IInputObserver(InputManager::GetInstance())
	, m_data{&data}
	, m_isActive{}
	, m_playerIsIn{}
{
	m_body = AddCollider<BoxCollider>(m_data->body.position, m_data->body.size, true);
	m_search = AddCollider<SphereCollider>(m_data->search.size.x, m_data->search.position, SimpleMath::Vector3::Zero, true);
}
