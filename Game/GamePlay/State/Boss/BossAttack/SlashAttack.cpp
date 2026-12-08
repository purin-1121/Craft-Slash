#include "pch.h"
#include "SlashAttack.h"
#include "Game/GamePlay/Enemy/Enemy.h"
#include "Game/GamePlay/Actor/Player.h"

#include "Common/Manager/Resources/JsonDataManager.h"
#include "Game/GamePlay/Data/AnimationAttackData.h"

SlashAttack::SlashAttack(Enemy* owner)
	: BossAttackBase(owner)
{
}

SlashAttack::~SlashAttack()
{
}

void SlashAttack::Enter()
{
	auto& manager = m_owner->GetWeaponManager();
	GameContext* g = nullptr;
	manager.ChangeWeapon("Slash", *g);
	// 武器取得
	auto& weapon = m_owner->GetWeapon();

	// 武器が攻撃状態に移行できなかったら待機状態へ
	if(!weapon.CanAttack())
		m_owner->GetStateMachine().RequestChangeState<PlayerIdle>();

	// ---- 武器の設定 ---- //
	weapon.AttackOn(ColliderTag::EnemyAttack);				// タグを敵に
	weapon.SetOffsetOfState("Attack");						// オフセットを変更
	m_owner->SetBoneName("mixamorig6:RightHand");			// 武器の追従ボーンを変更
	std::string attackName = weapon.GetName().data();		// 武器の名前取得

	// 武器に応じてアニメーション設定
	m_owner->PlayAnimation(attackName + "Attack", false);	

	m_owner->SetAfterID(StateID::Chase);					
	m_owner->SetVelocity(DirectX::SimpleMath::Vector3::Zero);
	ResetFinished();
}

void SlashAttack::Update([[maybe_unused]] const GameContext& gameContext, float elapsedTime)
{


	AddTime(elapsedTime);

	if (GetTime() >= 1.5f)
	{
		Finish();
	}
	else if(GetTime() >= 0.5f)
	{
		m_owner->GetWeapon().AttackOff();
	}
}

void SlashAttack::Render(const GameContext& gameContext, const SimpleMath::Matrix& view)
{
	gameContext;
	view;
}

void SlashAttack::Exit()
{
	m_owner->AttackOff();
	ResetTime();
}
