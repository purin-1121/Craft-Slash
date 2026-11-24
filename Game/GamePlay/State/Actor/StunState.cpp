#include "pch.h"
#include "StunState.h"
#include "Game/GamePlay/Actor/Actor.h"
#include "Game/GamePlay/Actor/Player.h"

Stun::Stun(Actor* owner)
	: State(owner, "Stun")
	, m_stunTime{}
{
}

Stun::~Stun()
{
}

void Stun::Enter()
{
	m_owner->PlayAnimation("Stun", false);

	// 無敵付与
	m_owner->InvisibleOn(1.5f);
}

void Stun::Update(const GameContext& gameContext, float elapsedTime)
{
	auto& stateMachine = m_owner->GetStateMachine();
	stateMachine.AddTimer(elapsedTime);
	// 現在のスタン時間が最大秒数を超えていたら
	if (stateMachine.GetTimer() > STUN_TIME)
	{
		// 待機状態へ
		m_owner->GetStateMachine().RequestChangeState(m_owner->GetAfterID());
	}
	gameContext;
	elapsedTime;
}

void Stun::Render(const GameContext& gameContext, const SimpleMath::Matrix& view)
{
	gameContext;
	view;
}

void Stun::Exit()
{
	m_owner->GetStateMachine().ResetTimer();
}
