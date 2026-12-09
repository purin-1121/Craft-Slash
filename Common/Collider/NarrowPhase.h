#pragma once
#include "Collider.h"

namespace NarrowPhase
{
	// どのコライダーがぶつかっているのか判定する関数
	// 複合コライダーは外箱で絞り込んでから部品を判定する
	CollisionInfo IsColliding(Collider* a, Collider* b);

	// ---- 点主体 ---- //
	// 2D衝突判定の検知（点と平面）
	CollisionInfo IsColliding(const  SimpleMath::Vector2& a, const PlaneCollider& b);
	// 3D衝突判定の検知（点と矩形）
	CollisionInfo IsColliding(SimpleMath::Vector3& a, BoxCollider& b);

	// 以下は宣言一覧。未実装の組み合わせは .cpp 側で定義が必要。
	// ---- 線主体 ---- //
	CollisionInfo IsColliding(LineCollider& a, LineCollider& b); // 線分
	CollisionInfo IsColliding(LineCollider& a, TriangleCollider& b); // 三角形
	CollisionInfo IsColliding(LineCollider& a, PlaneCollider& b); // 平面
	CollisionInfo IsColliding(LineCollider& a, BoxCollider& b); // 矩形
	CollisionInfo IsColliding(LineCollider& a, OBBCollider& b); // 回転体
	CollisionInfo IsColliding(LineCollider& a, SphereCollider& b); // 球
	CollisionInfo IsColliding(LineCollider& a, CapsuleCollider& b); // カプセル
	CollisionInfo IsColliding(LineCollider& a, CylinderCollider& b); // 円柱
	CollisionInfo IsColliding(LineCollider& a, CompoundCollider& b);

	// ---- 三角形主体 ---- //
	CollisionInfo IsColliding(TriangleCollider& a, LineCollider& b); // 線分
	CollisionInfo IsColliding(TriangleCollider& a, TriangleCollider& b); // 三角形
	CollisionInfo IsColliding(TriangleCollider& a, PlaneCollider& b); // 平面
	CollisionInfo IsColliding(TriangleCollider& a, BoxCollider& b); // 矩形
	CollisionInfo IsColliding(TriangleCollider& a, OBBCollider& b); // 回転体
	CollisionInfo IsColliding(TriangleCollider& a, SphereCollider& b); // 球
	CollisionInfo IsColliding(TriangleCollider& a, CapsuleCollider& b); // カプセル
	CollisionInfo IsColliding(TriangleCollider& a, CylinderCollider& b); // 円柱
	CollisionInfo IsColliding(TriangleCollider& a, CompoundCollider& b);

	// ---- 平面主体 ---- //
	CollisionInfo IsColliding(PlaneCollider& a, LineCollider& b); // 線分
	CollisionInfo IsColliding(PlaneCollider& a, TriangleCollider& b); // 三角形
	CollisionInfo IsColliding(PlaneCollider& a, PlaneCollider& b); // 平面
	CollisionInfo IsColliding(PlaneCollider& a, BoxCollider& b); // 矩形
	CollisionInfo IsColliding(PlaneCollider& a, OBBCollider& b); // 回転体
	CollisionInfo IsColliding(PlaneCollider& a, SphereCollider& b); // 球
	CollisionInfo IsColliding(PlaneCollider& a, CapsuleCollider& b); // カプセル
	CollisionInfo IsColliding(PlaneCollider& a, CylinderCollider& b); // 円柱
	CollisionInfo IsColliding(PlaneCollider& a, CompoundCollider& b);

	// ---- 矩形主体 ---- //
	CollisionInfo IsColliding(BoxCollider& a, LineCollider& b); // 線分
	CollisionInfo IsColliding(BoxCollider& a, TriangleCollider& b); // 三角形
	CollisionInfo IsColliding(BoxCollider& a, PlaneCollider& b); // 平面
	CollisionInfo IsColliding(BoxCollider& a, BoxCollider& b); // 矩形
	CollisionInfo IsColliding(BoxCollider& a, OBBCollider& b); // 回転体
	CollisionInfo IsColliding(BoxCollider& a, SphereCollider& b); // 球
	CollisionInfo IsColliding(BoxCollider& a, CapsuleCollider& b); // カプセル
	CollisionInfo IsColliding(BoxCollider& a, CylinderCollider& b); // 円柱
	CollisionInfo IsColliding(BoxCollider& a, CompoundCollider& b);


	// ---- 複合コライダー ---- //
	CollisionInfo IsColliding(CompoundCollider& a, LineCollider& b);
	CollisionInfo IsColliding(CompoundCollider& a, TriangleCollider& b);
	CollisionInfo IsColliding(CompoundCollider& a, PlaneCollider& b);
	CollisionInfo IsColliding(CompoundCollider& a, BoxCollider& b);
	CollisionInfo IsColliding(CompoundCollider& a, OBBCollider& b);
	CollisionInfo IsColliding(CompoundCollider& a, SphereCollider& b);
	CollisionInfo IsColliding(CompoundCollider& a, CapsuleCollider& b);
	CollisionInfo IsColliding(CompoundCollider& a, CylinderCollider& b);
	CollisionInfo IsColliding(CompoundCollider& a, CompoundCollider& b);

	// ---- 回転体主体 ---- //
	CollisionInfo IsColliding(OBBCollider& a, LineCollider& b); // 線分
	CollisionInfo IsColliding(OBBCollider& a, TriangleCollider& b); // 三角形
	CollisionInfo IsColliding(OBBCollider& a, PlaneCollider& b); // 平面
	CollisionInfo IsColliding(OBBCollider& a, BoxCollider& b); // 矩形
	CollisionInfo IsColliding(OBBCollider& a, OBBCollider& b); // 回転体
	CollisionInfo IsColliding(OBBCollider& a, SphereCollider& b); // 球
	CollisionInfo IsColliding(OBBCollider& a, CapsuleCollider& b); // カプセル
	CollisionInfo IsColliding(OBBCollider& a, CylinderCollider& b); // 円柱
	CollisionInfo IsColliding(OBBCollider& a, CompoundCollider& b);


	// ---- 球主体 ---- //
	CollisionInfo IsColliding(SphereCollider& a, LineCollider& b); // 線分
	CollisionInfo IsColliding(SphereCollider& a, TriangleCollider& b); // 三角形
	CollisionInfo IsColliding(SphereCollider& a, PlaneCollider& b); // 平面
	CollisionInfo IsColliding(SphereCollider& a, BoxCollider& b); // 矩形
	CollisionInfo IsColliding(SphereCollider& a, OBBCollider& b); // 回転体
	CollisionInfo IsColliding(SphereCollider& a, SphereCollider& b); // 球
	CollisionInfo IsColliding(SphereCollider& a, CapsuleCollider& b); // カプセル
	CollisionInfo IsColliding(SphereCollider& a, CylinderCollider& b); // 円柱
	CollisionInfo IsColliding(SphereCollider& a, CompoundCollider& b);

	// ---- カプセル主体 ---- //
	CollisionInfo IsColliding(CapsuleCollider& a, LineCollider& b); // 線分
	CollisionInfo IsColliding(CapsuleCollider& a, TriangleCollider& b); // 三角形
	CollisionInfo IsColliding(CapsuleCollider& a, PlaneCollider& b); // 平面
	CollisionInfo IsColliding(CapsuleCollider& a, BoxCollider& b); // 矩形
	CollisionInfo IsColliding(CapsuleCollider& a, OBBCollider& b); // 回転体
	CollisionInfo IsColliding(CapsuleCollider& a, SphereCollider& b); // 球
	CollisionInfo IsColliding(CapsuleCollider& a, CapsuleCollider& b); // カプセル
	CollisionInfo IsColliding(CapsuleCollider& a, CylinderCollider& b); // 円柱
	CollisionInfo IsColliding(CapsuleCollider& a, CompoundCollider& b);

	// ---- 円柱主体 ---- //
	CollisionInfo IsColliding(CylinderCollider& a, LineCollider& b); // 線分
	CollisionInfo IsColliding(CylinderCollider& a, TriangleCollider& b); // 三角形
	CollisionInfo IsColliding(CylinderCollider& a, PlaneCollider& b); // 平面
	CollisionInfo IsColliding(CylinderCollider& a, BoxCollider& b); // 矩形
	CollisionInfo IsColliding(CylinderCollider& a, OBBCollider& b); // 回転体
	CollisionInfo IsColliding(CylinderCollider& a, SphereCollider& b); // 球
	CollisionInfo IsColliding(CylinderCollider& a, CapsuleCollider& b); // カプセル
	CollisionInfo IsColliding(CylinderCollider& a, CylinderCollider& b); // 円柱
	CollisionInfo IsColliding(CylinderCollider& a, CompoundCollider& b);

	// 衝突情報の符号を逆にする
	CollisionInfo ReverseCollisionInfo(CollisionInfo info);

	// ---- 衝突ペアをキャストするときのヘルパー関数 ---- //
	template<typename TCollider>
	CollisionInfo CollsionPairHelper(Collider* box, Collider* col);
}
