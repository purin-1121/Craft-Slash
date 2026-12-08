#include "pch.h"
#include "CoolState.h"
#include "Game/GamePlay/Actor/Actor.h"

Cool::Cool(Actor* owner)
	: State(owner, "Cool")
	, m_CoolTime{}
{
}

Cool::~Cool()
{
}

void Cool::Enter()
{
}

void Cool::Update([[maybe_unused]] const GameContext& gameContext, float elapsedTime)
{
	// 現在のスタン時間が最大秒数を超えていたら
	if ((m_CoolTime += elapsedTime) > Cool_TIME)
	{
		// 待機状態へ
		m_owner->GetStateMachine().RequestChangeState(m_owner->GetIdleState());
	}
}

void Cool::Render(const GameContext& gameContext, const SimpleMath::Matrix& view)
{
	gameContext;
	view;
}

void Cool::Exit()
{
	m_CoolTime = 0;
}
