#pragma once
#include "Common/Collider/Collider.h"
#include "Common/Model/Animator.h"
#include "InterFace/IColliderPartProvider.h"

class BossHitboxes : public IColliderPartProvider
{
public:

	BossHitboxes();

	void UpdateBossColliderPose(const Animator& animator, float modelScale);
	void UpdateColliders(const SimpleMath::Quaternion& rotation, const SimpleMath::Vector3& position);

	// 指定のコライダーを取得
	Collider* GetColliderPart(int index) override;
	// コライダーの数を取得
	int GetColliderPartCount() override { return m_boneColliders.size(); };
	// ボーンをもとにしたコライダーを取得
	std::vector<BoneColliderBinding>& GetBoneColliders() { return m_boneColliders; };

private:

	// ボーンをもとにしたコライダー
	std::vector<BoneColliderBinding> m_boneColliders;
};