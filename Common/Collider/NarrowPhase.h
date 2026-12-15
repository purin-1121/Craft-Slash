#pragma once
#include "Collider.h"

namespace NarrowPhase
{
	// どのコライダーがぶつかっているのか判定する関数
	// 複合コライダーは外箱で絞り込んでから部品を判定する
	CollisionInfo IsColliding(Collider* a, Collider* b);

	// ---- 平面主体 ---- //
	CollisionInfo IsColliding(PlaneCollider& b, SimpleMath::Vector2& a);
	CollisionInfo IsColliding(PlaneCollider& a, PlaneCollider& b); // 平面

	// ---- 矩形主体 ---- //
	CollisionInfo IsColliding(BoxCollider& a, BoxCollider& b); // 矩形
	CollisionInfo IsColliding(BoxCollider& a, SphereCollider& b); // 球
	CollisionInfo IsColliding(BoxCollider& b, SimpleMath::Vector3& a);

	// ---- 回転体主体 ---- //
	CollisionInfo IsColliding(OBBCollider& a, BoxCollider& b); // 矩形
	CollisionInfo IsColliding(OBBCollider& a, OBBCollider& b); // 回転体
	CollisionInfo IsColliding(OBBCollider& a, SphereCollider& b); // 球
	CollisionInfo IsColliding(OBBCollider& obb, CylinderCollider& cylinder);

	// ---- 球主体 ---- //
	CollisionInfo IsColliding(SphereCollider& a, SphereCollider& b); // 球
	
	// ---- カプセル主体 ---- //
	CollisionInfo IsColliding(CapsuleCollider& a, BoxCollider& b); // 矩形
	CollisionInfo IsColliding(CapsuleCollider& a, SphereCollider& b); // 球
	CollisionInfo IsColliding(CapsuleCollider& a, CapsuleCollider& b); // カプセル
	
	// ---- 円柱主体 ---- //
	CollisionInfo IsColliding(CylinderCollider& a, BoxCollider& b); // 矩形
	
	// 衝突情報の符号を逆にする
	CollisionInfo ReverseCollisionInfo(CollisionInfo info);

	// ---- 衝突ペアをキャストするときのヘルパー関数 ---- //
	template<typename TCollider>
	CollisionInfo CollsionPairHelper(Collider* box, Collider* col);


}
