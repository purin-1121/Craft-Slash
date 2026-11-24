#include "pch.h"
#include "BossDefeated.h"
#include "Game/GamePlay/Enemy/Enemy.h"
#include "Game/GamePlay/Actor/Player.h"
#include "Message/AnnouncementManager.h"
#include "Lib/CameraManager.h"

BossDefeated::BossDefeated(Enemy* owner)
	: BossState(owner, "Defeated")
{
}

BossDefeated::~BossDefeated()
{
}

void BossDefeated::Enter()
{
	m_owner->PlayAnimation("Defeated", false);

	CameraManager::GetInstance().StartEffect<CameraEffect::Zoom>(0.7f, 1.0f);

	// 判定をすべて無効
	for (auto& b : m_owner->GetBounding())
	{
		b->SetEnable(false);
	}
	
	AnnouncementManager::GetInstance()->Announce(
		{ AnnouncementManager::AnnouncementType::QuestComplete,
		L"ボスを撃破!    クエスト完了!!",
		10000000.0f
		}
	);
}

void BossDefeated::Update(const GameContext&, float)
{
	if(m_owner->GetAnimator().IsEnd())
	{
		// ボス撃破イベントを実行
		EventBus::GetInstance()->Publish(Message::EventID::BOSSDEFEATED, this);
	}
}

void BossDefeated::Render(const GameContext&, const SimpleMath::Matrix&)
{
}

void BossDefeated::Exit()
{
}
