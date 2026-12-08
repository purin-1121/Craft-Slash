#include "pch.h"
#include "BossChase.h"
#include "BossAttack.h"
#include "BossBrain.h"
#include "Game/GamePlay/Enemy/Enemy.h"
#include "Game/GamePlay/Actor/Player.h"

BossChase::BossChase(Enemy* owner)
	: BossState(owner, "Chase")
{
}

BossChase::~BossChase()
{
}

void BossChase::Enter()
{
	m_owner->SetAfterID(StateID::Chase);					
	m_owner->PlayAnimation("Run");
}

void BossChase::Update(const GameContext& gameContext, float elapsedTime)
{
	gameContext;

	auto data = m_owner->GetData();
	
	// Y軸（高さ）を無視した水平位置で距離判定
	auto BossPos = m_owner->GetPosition();
	auto playerPos = m_owner->GetPlayerPos();

	// 水平距離を計算するために Y を揃える
	auto flatBossPos = BossPos;  flatBossPos.y = 0.0f;
	auto flatPlayerPos = playerPos; flatPlayerPos.y = 0.0f;

	float distanceSq = (flatPlayerPos - flatBossPos).LengthSquared();

	// 進行方向に向かってスムーズに回転させる
	DirectX::SimpleMath::Vector3 moveDir = m_owner->GetPlayerPos() - m_owner->GetPosition();
	moveDir.y = 0.0f;

	// 速度が十分にある場合のみ回転処理を行う
	constexpr float MIN_MOVE_THRESHOLD_SQ = 0.001f;
	if (moveDir.LengthSquared() > MIN_MOVE_THRESHOLD_SQ)
	{
		moveDir.Normalize();

		// 目標となる回転行列とクォータニオンの作成
		DirectX::SimpleMath::Matrix targetMatrix = DirectX::SimpleMath::Matrix::CreateWorld(
			DirectX::SimpleMath::Vector3::Zero, -moveDir, DirectX::SimpleMath::Vector3::Up
		);
		DirectX::SimpleMath::Quaternion targetRot = DirectX::SimpleMath::Quaternion::CreateFromRotationMatrix(targetMatrix);

		// 旋回スピード（大きいほど素早く向く）
		constexpr float ROTATE_SPEED = 10.0f;
		float t = std::min(ROTATE_SPEED * elapsedTime, 1.0f);

		// 現在の角度から目標角度へ補間
		m_owner->SetQuaternion(DirectX::SimpleMath::Quaternion::Slerp(m_owner->GetQuaternion(), targetRot, t));
	}

	// 攻撃圏外、または現在使える攻撃がない場合は追跡を続ける
	auto* attack = dynamic_cast<BossAttack*>(m_owner->GetStateMachine().GetState<BossAttack>());
	if (distanceSq > data->attackDistance * data->attackDistance
		|| !attack || !attack->HasAvailableAttack())
	{
		// 操舵力を計算
		DirectX::SimpleMath::Vector3 newVel = MathLib::SetStreeringBehavier(
			m_owner->GetVelocity(),
			m_owner->GetPosition(),
			m_owner->GetPlayerPos(),
			data->maxSpeed,
			data->maxForce
		);

		// 垂直方向の力をカット（水平移動のみにする）
		newVel.y = 0.0f;
		m_owner->SetVelocity_X(newVel.x);
		m_owner->SetVelocity_Z(newVel.z);
	}
	// 攻撃範囲内に入ったら攻撃処理へ
	else
	{
		m_owner->SetVelocity(SimpleMath::Vector3::Zero);

		// 敵からプレイヤーへの方向
		auto toPlayer = m_owner->GetPlayerPos() - m_owner->GetPosition();
		toPlayer.y = 0.0f;

		// 敵が今向いている方向
		auto forward = m_owner->GetForward();
		forward.y = 0.0f;

		if (toPlayer.LengthSquared() > 0.000001f &&
			forward.LengthSquared() > 0.000001f)
		{
			toPlayer.Normalize();
			forward.Normalize();

			float dot = forward.Dot(toPlayer);

			// ある程度プレイヤーの方向を向いたら、次の行動を考える
			if (dot >= 0.6f)
			{
				m_owner->GetStateMachine().RequestChangeState<BossBrain>();
			}
		}
	}
}

void BossChase::Render(const GameContext& gameContext, const SimpleMath::Matrix& view)
{
	gameContext;
	view;
	Draw::GetInstance().DrawModel(gameContext, m_owner->GetWorldMatrix(), view, ObjectLib::GetModel(m_owner->GetData()->name));

}

void BossChase::Exit()
{
	m_owner->SetBeforID(StateID::Chase);
}
