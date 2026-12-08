#include "pch.h"
#include "PlayerAttack.h"
#include "Game/GamePlay/Actor/Player.h"

PlayerAttack::PlayerAttack (Player* owner)
	: PlayerState(owner, "Attack")
{
}

PlayerAttack::~PlayerAttack ()
{
}

void PlayerAttack::Enter()
{
	auto& weapon = m_owner->GetWeapon();

	// 武器が攻撃状態に移行できなかったら待機状態へ
	if(!weapon.CanAttack())
		m_owner->GetStateMachine().RequestChangeState<PlayerIdle>();

	// ---- 武器の設定 ---- //
	weapon.AttackOn(ColliderTag::PlayerAttack);			// タグをプレイヤーに
	weapon.SetOffsetOfState("Attack");					// オフセットを適応
	m_owner->SetBoneName("mixamorig6:RightHand");		// 武器の追従ボーンを設定
	std::string attackName = weapon.GetName().data();	// 武器の名前を取得


	m_owner->PlayAnimation(attackName + "Attack", false);
	m_owner->SetHold(true);
	m_owner->GetAnimator().SetMultiplyer(2.0f);
}

void PlayerAttack::Update(const GameContext&, float)
{
	if (m_owner->GetAnimator().IsEnd())
	{
		m_owner->GetStateMachine().RequestChangeState<PlayerIdle>();
	}
}

void PlayerAttack::Render(const GameContext& gameContext, const SimpleMath::Matrix& view)
{
	//モデルの描画
	Draw::GetInstance().DrawModel(gameContext, m_owner->GetWorldMatrix(), view, m_owner->GetModel<PlayerAttack>());

}

void PlayerAttack::Exit()
{
	m_owner->GetWeapon().AttackOff();
	m_owner->GetStateMachine().ResetTimer();
	m_owner->GetAnimator().SetMultiplyer(1.0f);
}

bool PlayerAttack::CanChanged()
{
	return m_owner->GetAnimator().IsEnd();
}
