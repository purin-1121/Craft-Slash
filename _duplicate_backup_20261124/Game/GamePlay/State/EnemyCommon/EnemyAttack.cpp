#include "pch.h"
#include "EnemyAttack.h"
#include "Game/GamePlay/Enemy/Enemy.h"
#include "Game/GamePlay/Actor/Player.h"
#include "EnemyChase.h"

EnemyAttack::EnemyAttack(Enemy* owner)
	: EnemyState(owner, "Attack")
{
}

EnemyAttack::~EnemyAttack()
{
}

void EnemyAttack::Enter()
{
	// 攻撃処理開始
	m_owner->AttackOn();
	// 速度をゼロに
	m_owner->SetVelocity(DirectX::SimpleMath::Vector3::Zero);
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
	// 攻撃後のステート設定
	m_owner->SetAfterID(StateID::Chase);					
}

void EnemyAttack::Update(const GameContext& gameContext, [[maybe_unused]] float elapsedTime)
{
	gameContext;
	// 攻撃持続時間以上だったら
	if (m_owner->GetAnimator().IsEnd())
	{
		// プレイヤーが範囲内だったら追跡状態
		if(m_owner->IsPlayerInSearchArea())
			m_owner->GetStateMachine().RequestChangeState<EnemyChase>();
		// 違ったら待機状態
		else
			m_owner->GetStateMachine().RequestChangeState<EnemyIdle>();
	}
}

void EnemyAttack::Render(const GameContext& gameContext, const SimpleMath::Matrix& view)
{
	gameContext;
	view;
	Draw::GetInstance().DrawModel(gameContext, m_owner->GetWorldMatrix(), view, ObjectLib::GetModel(m_owner->GetData()->name));
}

void EnemyAttack::Exit()
{
	m_owner->AttackOff();
}
