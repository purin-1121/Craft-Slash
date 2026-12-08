
#include "pch.h"
#include "DashAttack.h"
#include "Game/GamePlay/Enemy/Enemy.h"
#include "Game/GamePlay/Actor/Player.h"
#include <Game/GamePlay/State/Boss/BossNotice.h>

DashAttack::DashAttack(Enemy* owner)
	: BossAttackBase(owner)
{
}

DashAttack::~DashAttack()
{
}

void DashAttack::Enter()
{
	// 位置を止め
	m_owner->SetVelocity(DirectX::SimpleMath::Vector3::Zero);
	ResetFinished();
	ResetTime();
	m_isCharging = true;
	// 攻撃の向きをプレイヤーの方向に設定
	m_targetVec = SimpleMath::Vector3::Zero;
	m_distance = SimpleMath::Vector3::Zero;
	// アニメーションを再生
	m_owner->PlayAnimation("Charge", false);
	GameContext* g = nullptr;
	m_owner->GetWeaponManager().ChangeWeapon("Dash", *g);
	m_owner->SetBoneName("mixamorig:Spine");
	m_isStopping = false;
}

void DashAttack::Update([[maybe_unused]] const GameContext& gameContext, float elapsedTime)
{
	// チャージアニメーションからダッシュアニメーションに切り替え
	if (m_isCharging)
	{
		// アニメーション終了まで待つ
		if (!m_owner->GetAnimator().IsEnd())
			return;
		else
		{
			m_isCharging = false;
			m_owner->PlayAnimation("DashAttack", true);
			m_targetVec = m_owner->GetPlayerPos() - m_owner->GetPosition();
			m_targetVec.y = 0.0f;
			if (m_targetVec.LengthSquared() <= 0.000001f)
			{
				Finish();
				return;
			}
			m_distance = m_targetVec;
			m_targetVec.Normalize();
		}
	}

	float time = GetTime();

	AddTime(elapsedTime);
	// 少し停止してから終了
	if (time >= 3.0f)
	{
		m_owner->SetVelocity(SimpleMath::Vector3::Zero);
		Finish();
	}
	else if (time >= 2.0f)
	{
		m_owner->GetWeapon().AttackOff();
		m_owner->SetVelocity(SimpleMath::Vector3::Zero);
		if (!m_isStopping)
		{
			m_isStopping = true;
			m_owner->PlayAnimation("BossIdle", true);
		}
	}
	// 停止位置まで減速
	else if(time >= 1.7f && time < 2.0f)
	{
		float t = time - 1.7f;
		t = MathLib::Clamp(t, 0.0f, 0.3f);

		// 1.7秒から2.0秒までの0.3秒間で減速
		float speed = DASH_SPEED + -DASH_SPEED * Easing::In::Quad(t, 0.3f);

		m_owner->SetVelocity(m_targetVec * speed);
	}
	// 目的地めがけて突進
	else if(time >= 0.5f)
	{
		m_owner->GetWeapon().AttackOn(ColliderTag::EnemyAttack);
		m_owner->SetVelocity(m_targetVec * DASH_SPEED);
	}
	// 目的地のほうへ回転
	else
	{
		// まだ向きがズレているので、Slerpで補間して振り向きを
		SimpleMath::Vector3 targetDir = { m_distance.x, 0.0f, m_distance.z };
		SimpleMath::Matrix targetMatrix = SimpleMath::Matrix::CreateWorld(SimpleMath::Vector3::Zero, -targetDir, SimpleMath::Vector3::Up);
		SimpleMath::Quaternion targetRotation = SimpleMath::Quaternion::CreateFromRotationMatrix(targetMatrix);

		float rotateSpeed = 3.0f; // 振り向くスピード
		float t = std::min(rotateSpeed * elapsedTime, 1.0f);

		m_owner->SetQuaternion(SimpleMath::Quaternion::Slerp(m_owner->GetQuaternion(), targetRotation, t));
	}
}

void DashAttack::Render(const GameContext& gameContext, const SimpleMath::Matrix& view)
{
	gameContext;
	view;
}

void DashAttack::Exit()
{
	m_owner->AttackOff();
	m_owner->SetVelocity(SimpleMath::Vector3::Zero);
	ResetTime();
}
