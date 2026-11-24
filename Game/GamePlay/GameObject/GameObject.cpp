#include "pch.h"
#include "GameObject.h"
#include "Common/Draw/DrawSystem.h"

using namespace DirectX;
using namespace SimpleMath;

GameObject::GameObject(SimpleMath::Vector3 pos, SimpleMath::Vector3 vec, GameState state, float mass, bool kinematic)
	: m_parent{}
	, m_children{}
	, m_groundState{GroundState::Fly}
	, m_position{pos}
	, m_posOffset{}
	, m_scale{}
	, m_velocity{vec}
	, m_quaternion{}
	, m_isKinematic{kinematic}
	, m_colliders{}
	, m_mass{mass}
	, m_moveState{state}
{
	m_worldMatrix =
		SimpleMath::Matrix::CreateFromQuaternion(m_quaternion) *
		SimpleMath::Matrix::CreateTranslation(m_position);
	PhysicsUtility::GetRefarence().RegisterObject(this);
	DrawSystem::GetInstance()->RegisterObject(this);
}

GameObject::~GameObject()
{
	for (auto* c : m_colliders) {
		CollisionManager::GetInstance()->RemoveDestroyedCollider(c); // 登録簿から外す
		delete c;                                            // 実体を解放
	}
	PhysicsUtility::GetRefarence().UnRegisterObject(this);
	DrawSystem::GetRefarence().UnRegisterObject(this);
}

void GameObject::RenderBounding([[maybe_unused]] const GameContext& gameContext, [[maybe_unused]] SimpleMath::Matrix view)
{
	for (const auto& c : m_colliders)
	{
		c->Draw();
	}
}

