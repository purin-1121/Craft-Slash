#pragma once

#include "pch.h"
#include "Common/Collider/Collider.h"
#include "Common/Collider/NarrowPhase.h"
#include "Game/GamePlay/GameObject/GameObject.h"

CylinderCollider::CylinderCollider()
    : CylinderCollider(1.0f, 1.0f, SimpleMath::Vector3::Zero, SimpleMath::Vector3::Up)
{
}

CylinderCollider::CylinderCollider(float f)
    : CylinderCollider(f, f, SimpleMath::Vector3::Zero, SimpleMath::Vector3::Up)
{
}

CylinderCollider::CylinderCollider(float r, float height, SimpleMath::Vector3 pos, SimpleMath::Vector3 vec, bool isTrigger)
    : Collider(pos, SimpleMath::Vector3{ r, height, r }, vec, Type::Cylinder, isTrigger)
    , r{ r }
    , height{ height }
    , halfHeight{ height * 0.5f }
{
    // ゼロベクトル対策(カプセルの時と同じガード)
    if (vec.LengthSquared() < 0.0001f)
    {
        axis = SimpleMath::Vector3::Up;
    }
    else
    {
        vec.Normalize();
        axis = vec;
    }
}

void CylinderCollider::Clear()
{
}

void CylinderCollider::Draw([[maybe_unused]] XMVECTORF32 color)
{
    // コライダー更新時に位置オフセットを適用済みなので、判定と同じ端点を描画する。
    SimpleMath::Vector3 bottom = GetBottom();
    SimpleMath::Vector3 top = GetTop();

    const int segments = 16;
    Draw::GetInstance().DrawCylinder(segments, r, bottom, top, Colors::White);
}

bool CylinderCollider::IsPointInside(const SimpleMath::Vector3& point) const
{
    SimpleMath::Vector3 w = point - GetBottom();

    // 軸方向にどれだけ進んだ位置か（0~heightの範囲外なら蓋の外）
    float axialDist = w.Dot(axis);
    if (axialDist < 0.0f || axialDist > height)
    {
        return false;
    }

    // 軸に対する垂直成分（中心軸からの水平距離）
    SimpleMath::Vector3 perp = w - axis * axialDist;
    float perpDistSq = perp.LengthSquared();

    return perpDistSq <= (r * r);
}

void CylinderCollider::SetDimensions(float radius, float length, SimpleMath::Vector3 direction)
{
    r = radius;
    height = length;
    halfHeight = length * 0.5f;
    axis = direction.LengthSquared() > 0.0001f ? direction : SimpleMath::Vector3::Up;
    axis.Normalize();
    SetSize(SimpleMath::Vector3(radius, length, radius));
    m_isDirty = true;
}

CollisionInfo NarrowPhase::IsColliding(CylinderCollider& cylinder, BoxCollider& box)
{
	// シリンダーのY軸の端点と軸ベクトル、半径を取得
    SimpleMath::Vector3 bottom = cylinder.GetBottom();
    SimpleMath::Vector3 top = cylinder.GetTop();
    SimpleMath::Vector3 axis = cylinder.GetAxis();
    float radius = cylinder.GetRadius();

	// ボックスの最小座標と最大座標を取得
    SimpleMath::Vector3 boxMin = box.GetPos();
    SimpleMath::Vector3 boxMax = boxMin + box.GetSize();
    // シリンダーのY軸方向の最大座標と最小座標を取得
    float cylinderMinY = std::min(bottom.y, top.y);
    float cylinderMaxY = std::max(bottom.y, top.y);

	// Y軸方向の重なりがない場合は衝突していない
    if (cylinderMinY > boxMax.y || boxMin.y > cylinderMaxY)
        return CollisionInfo();

	// シリンダーの軸ベクトルと長さの二乗を計算
    SimpleMath::Vector3 d = top - bottom;
    float lenSq = d.Dot(d);
    static constexpr float EPS = 0.0001f;

    SimpleMath::Vector3 p = bottom; // 軸側の暫定最近接点

    // 「ボックス側にクランプ」→「軸側にクランプし直す」を繰り返して収束させる
    for (int i = 0; i < 4; ++i)
    {
        // pからボックスに一番近い位置を求める
        SimpleMath::Vector3 q
        {
            MathLib::Clamp(p.x, boxMin.x, boxMax.x),
            MathLib::Clamp(p.y, boxMin.y, boxMax.y),
            MathLib::Clamp(p.z, boxMin.z, boxMax.z)
        };

        float t = 0.0f;
        if (lenSq > EPS)
        {
            // qから最も近い円柱の芯上の位置を求める
            t = (q - bottom).Dot(d) / lenSq;
            t = MathLib::Clamp(t, 0.0f, 1.0f); // 円柱は端点クランプでOK(蓋が平らなので)
        }

        // 暫定的な最近接点を計算
        p = bottom + t * d;
    }

    // 計算したｐから一番近い矩形の位置を求める
    SimpleMath::Vector3 closestOnBox
    {
        MathLib::Clamp(p.x, boxMin.x, boxMax.x),
        MathLib::Clamp(p.y, boxMin.y, boxMax.y),
        MathLib::Clamp(p.z, boxMin.z, boxMax.z)
    };

    // 最近接点と矩形の位置との距離
    float distance = (p - closestOnBox).Length();

    CollisionInfo info;
    info.is = distance <= radius;

    return info;
}


