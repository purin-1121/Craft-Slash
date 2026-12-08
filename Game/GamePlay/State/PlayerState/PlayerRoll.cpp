#include "pch.h"
#include "PlayerRoll.h"
#include "Game/GamePlay/Actor/Player.h"
#include <algorithm>

PlayerRoll::PlayerRoll (Player* owner)
	: PlayerState(owner,  "Roll")
	, m_body{}	
	, m_roll{m_owner->AddCollider<SphereCollider>(0.5f, SimpleMath::Vector3{ 0, 0.5f, 0 }, SimpleMath::Vector3::Zero)}
	, m_vec{}
	, m_start{}
{
	m_roll->SetEnable(false);
	m_roll->SetTag(ColliderTag::Player);
	m_roll->SetLayer(ColliderLayer::Player);
}

PlayerRoll::~PlayerRoll ()
{
	m_body = nullptr;
	delete m_body;
	m_roll = nullptr;
	delete m_roll;
}

void PlayerRoll::Enter()
{
	// プレイヤーのボディコライダーを入れかえ
	m_body = m_owner->GetBody();
	m_body->SetEnable(false);
	m_roll->SetEnable(true);
	m_owner->SetBody(m_roll);
	m_owner->InvisibleOn(ROLL_TIME);

	// プレイヤーの前方向を取得
	m_vec = m_owner->GetForward();
	// 開始地点を保存
	m_start = m_owner->GetPosition();
}

void PlayerRoll::Update(const GameContext& gameContext, float elapsedTime)
{
	gameContext;
	auto& state = m_owner->GetStateMachine();

	const float prevTime = std::min(state.GetTimer(), ROLL_TIME);
	state.AddTimer(elapsedTime);
	const float nowTime = std::min(state.GetTimer(), ROLL_TIME);

	const float prev = Easing::Out::Quad(prevTime, ROLL_TIME);
	const float now  = Easing::Out::Quad(nowTime, ROLL_TIME);

	m_owner->AddPosition(m_vec * ROLL_DIS * (now - prev));

	if (state.GetTimer() > ROLL_TIME)
		state.RequestChangeState(m_owner->GetAfterID());
}

void PlayerRoll::Render(const GameContext& gameContext, const SimpleMath::Matrix& view)
{
	gameContext;
	view;
}

void PlayerRoll::Exit()
{
	// プレイヤーのボディコライダーを元に戻す
	m_roll = m_owner->GetBody();
	m_roll->SetEnable(false);
	m_body->SetEnable(true);
	m_owner->SetBody(m_body);
	m_body = nullptr;
	m_owner->InvisibleOn(0.0f);
}

bool PlayerRoll::OnInputAccept([[maybe_unused]] Message::InputEvent input)
{
	switch (input)
	{
	case Message::InputEvent::MOVEUP:
	case Message::InputEvent::MOVEDOWN:
	case Message::InputEvent::MOVELEFT:
	case Message::InputEvent::MOVERIGHT:
		m_owner->SetAfterID(StateID::Run);
		break;
	default:
		break;
	}
	return false;
}

bool PlayerRoll::CanChanged()
{
	return m_owner->GetStateMachine().GetTimer() >= ROLL_TIME; 
}
