#include "pch.h"
#include "ChargeAttack.h"
#include "Game/GamePlay/State/Boss/BossAttack.h"
#include "Game/GamePlay/Enemy/Enemy.h"
#include "Game/GamePlay/Actor/Player.h"
#include "Message/AnnouncementManager.h"

ChargeAttack::ChargeAttack(Enemy* owner)
	: BossAttackBase(owner)
{
}

ChargeAttack::~ChargeAttack()
{
}

void ChargeAttack::Enter()
{
	m_owner->SetVelocity(DirectX::SimpleMath::Vector3::Zero);
	m_owner->InvisibleOn(10000.0f);
	m_owner->PlayAnimation("Scream", false);
	ResetFinished();
}

void ChargeAttack::Update([[maybe_unused]] const GameContext& gameContext, float elapsedTime)
{
	m_owner->GetStateMachine().AddTimer(elapsedTime);
	if (m_owner->GetAnimator().IsEnd())
	{
		Finish();
		// 攻撃と防御のバフ
		auto& buff = m_owner->GetBuffManager();
		buff.Add({ StatesEffectType::Power, 2.0f, 0, ModifireType::Multiply, true });
		buff.Add({ StatesEffectType::Defence, 1.3f, 0, ModifireType::Multiply, true });
		AnnouncementManager::GetInstance()->Announce(
			{
				AnnouncementManager::AnnouncementType::BossAttack,
				L"ボスの攻撃力と防御力が上がった!",
				2.0f
			}
		);
	}
}

void ChargeAttack::Render(const GameContext& gameContext, const SimpleMath::Matrix& view)
{
	gameContext;
	view;
}

void ChargeAttack::RenderText([[maybe_unused]] const GameContext& gameContext, [[maybe_unused]] const SimpleMath::Matrix& view)
{
}

void ChargeAttack::Exit()
{
	m_owner->GetStateMachine().ResetTimer();
	m_owner->InvisibleOn(0.0f);
}
