#include "pch.h"
#include "BossHitboxes.h"

BossHitboxes::BossHitboxes()
	: m_boneColliders{}
{
}

void BossHitboxes::UpdateBossColliderPose(const Animator& animator)
{
	for (auto& binding : m_boneColliders)
	{
		const float modelScale = 0.0075f;

		// 親と子のボーンマトリクス
		aiMatrix4x4 parent{};
		aiMatrix4x4 child{};

		// ボーンからのマトリクス変換に失敗したら最後に取れた位置を使う
		if (!animator.GetModelSpaceTransform(binding.parentBone, parent) ||
			!animator.GetModelSpaceTransform(binding.childBone, child) )
			continue;

		// 始点と終点を更新
		binding.localStart = SimpleMath::Vector3{ parent.a4, parent.b4, parent.c4 } * modelScale;
		binding.localEnd = SimpleMath::Vector3{ child.a4, child.b4, child.c4 } * modelScale;
	}
}

void BossHitboxes::UpdateColliders(const SimpleMath::Quaternion& rotation)
{
	for (const auto& binding : m_boneColliders)
	{
		auto& capsule = *binding.collider;
		const auto start = SimpleMath::Vector3::Transform(binding.localStart, rotation);
		const auto end = SimpleMath::Vector3::Transform(binding.localEnd, rotation);
		const auto line = end - start;
		const float length = line.Length();
		const auto axis = (length > 0.00001f ? line / length : capsule.GetAxis());

		// 回転済みの中点だけを渡す
		capsule.SetPosOffset((start + end) * 0.5f);

		// 同じフレーム内で呼ばれても寸法が変わらないなら更新しない
		if (capsule.GetHeight() != length ||
			(capsule.GetAxis() - axis).LengthSquared() > 0.00001f)
		{
			capsule.SetDimensions(capsule.GetRadius(), length, axis);
		}

		const auto segment = capsule.GetAxis() * capsule.GetHeight();
		const float diametor = capsule.GetRadius() * 2.0f;

		capsule.SetSize({
			std::abs(segment.x) * diametor,
			std::abs(segment.y) + diametor,
			std::abs(segment.z) + diametor
		});
	}
}


