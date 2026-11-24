#include "pch.h"
#include "Item.h"
#include "ItemManager.h"

using namespace DirectX;

Item::Item(ItemManager* manager)
	: GameObject(SimpleMath::Vector3::Zero, SimpleMath::Vector3::Zero, GameState::Normal, true)
	, m_index{-1}
	, m_active{false}
	, m_setting{nullptr}
	, m_state{ItemState::Drop}
	, m_aliveTime{}
	, body{}
	, m_manager{ manager }
{
}

Item::Item(
	int index,
	SimpleMath::Vector3 pos,
	SimpleMath::Vector3 vec,
	ItemSetting* setting,
	ItemManager* manager
)
	: GameObject(
		pos,
		vec, 
		GameState::Normal, 
		true)
	, m_index{index}
	, m_active{false}
	, m_setting{setting}
	, m_aliveTime{}
	, m_state{ItemState::Drop}
	, body{}
	, m_manager{ manager }
{
}

Item::~Item()
{
}

void Item::Initialize([[maybe_unused]] const GameContext& gameContext)
{
	m_active = false;
	body = AddCollider<SphereCollider>(0.3f, GetPosition(), SimpleMath::Vector3::Zero, true);
	body->SetTag(ColliderTag::Item);
	body->SetEnable(false);
}

void Item::Update(float elapsedTime, [[maybe_unused]] const GameContext& gameContext, [[maybe_unused]] Camera& camera)
{
	switch (m_state)
	{
	case ItemState::Drop:
		m_aliveTime += elapsedTime;
		break;
	case ItemState::Idle:
		m_aliveTime += elapsedTime;
		break;
	case ItemState::Action:
		SetVelocity(GetVelocity() * 0.95f);
		break;
	default:
		break;
	}
	
	// 生存時間の計測
	m_aliveTime += elapsedTime;

}

void Item::Render([[maybe_unused]] const GameContext& gameContext, [[maybe_unused]] SimpleMath::Matrix view)
{
    // ItemManagerが一括描画する。
}

const std::string& Item::GetModelName() const
{
    return m_setting->modelName;
}

void Item::RenderText()
{
}

void Item::RenderBounding([[maybe_unused]] const GameContext& gameContext,  [[maybe_unused]] SimpleMath::Matrix view)
{
}

void Item::Finalize()
{
	CollisionManager::GetInstance()->RemoveCollider(body);
}

ItemMask Item::GetType()
{ 
	return m_setting != nullptr ? m_setting->type : 0; 
}

void Item::Create(SimpleMath::Vector3 pos, ItemSetting* pool, SimpleMath::Vector3 vec)
{
	m_active = true;
	m_setting = pool;
	body->SetPos(pos);
	SetPosition(pos);
	SetVelocity(vec);
	m_aliveTime = 0;
	m_state = ItemState::Drop;
	body->SetEnable(true);
}

void Item::OnTriggerEnter([[maybe_unused]] Collider* mine, Collider* other, [[maybe_unused]] GameObject* otherObj, [[maybe_unused]] const CollisionInfo& info) 
{
	if (other->GetTag() == ColliderTag::Player)
	{
		SetActive(false);
		body->SetEnable(false);
		m_manager->DisposeItem(this);
	}
}

