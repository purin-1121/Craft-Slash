#pragma once
#include "Common/Collider/Collider.h"
#include "Common/Model/Animator.h"

class BossHitboxes
{
public:

	BossHitboxes();

	void UpdateBossColliderPose(const Animator& animator);
	void UpdateColliders(const SimpleMath::Quaternion& rotation);

	std::vector<BoneColliderBinding>& GetBoneColliders() { return m_boneColliders; };

private:

	// ボーンをもとにしたコライダー
	std::vector<BoneColliderBinding> m_boneColliders;
};