#include "pch.h"
#include "Game/GamePlay/Enemy/Enemy.h"
#include "Game/GamePlay/Actor/Player.h"
#include "BossMove.h"
#include "BossBrain.h"

BossMove::BossMove(Enemy* owner)
	: BossState(owner, "Move")
	, m_currentMove{}
{
}

BossMove::~BossMove()
{
}

void BossMove::Enter()
{
	m_currentMove = m_owner->GetPendingMove();
	m_owner->TrashMoveRequest();
	m_owner->GetStateMachine().ResetTimer();
	m_owner->SetVelocity(SimpleMath::Vector3::Zero);

	if (m_currentMove && m_currentMove->duration > 0.0f)
		m_owner->StartMoveCooldown(m_currentMove->cooldownSeconds);
}

void BossMove::Update(const GameContext&, float elapsedTime)
{
	auto& state = m_owner->GetStateMachine();

	if (!m_currentMove || m_currentMove->duration <= 0.0f)
	{
	    state.RequestChangeState<BossBrain>();
	    return;
	}

	const float prevTime = std::min(state.GetTimer(), m_currentMove->duration);
	state.AddTimer(elapsedTime);
	const float nowTime = std::min(state.GetTimer(), m_currentMove->duration);

	const float prev = Easing::Out::Quad(prevTime, m_currentMove->duration);
	const float now  = Easing::Out::Quad(nowTime, m_currentMove->duration);

	m_owner->AddPosition(m_currentMove->direction * m_currentMove->distance * (now - prev));

	if (nowTime >= m_currentMove->duration)
		state.RequestChangeState<BossBrain>();
}

void BossMove::Render(const GameContext& gameContext, const SimpleMath::Matrix& view)
{
	gameContext;
	view;
	Draw::GetInstance().DrawModel(gameContext, m_owner->GetWorldMatrix(), view, ObjectLib::GetModel(m_owner->GetData()->name));

}

void BossMove::Exit()
{
	m_currentMove.reset();
	m_owner->SetBeforID(StateID::Move);
}