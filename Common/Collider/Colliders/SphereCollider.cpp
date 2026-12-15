#pragma once

#include "pch.h"
#include "Common/Collider/Collider.h"
#include "Common/Collider/NarrowPhase.h"
#include "Game/GamePlay/GameObject/GameObject.h"

SphereCollider::SphereCollider()
    : SphereCollider(
        1, {0,0,0},{1,1,1}
    )
{
}

SphereCollider::SphereCollider(float f)
    : SphereCollider(
        f, {0,0,0}, {f,f,f}
    )
{
}

SphereCollider::SphereCollider(float r, SimpleMath::Vector3 pos,  SimpleMath::Vector3 vec, bool isTrigger)
    : Collider(
        pos, 
        {r,r,r}, 
        vec, 
        Type::Sphere,
        isTrigger
    )
    , r{ r }
{
}

void SphereCollider::Clear()
{
}

void SphereCollider::Draw([[maybe_unused]] XMVECTORF32 color)
{
    SimpleMath::Vector3 center = GetPos(); // 球の中心座標を取得
    float radius = r;                      // 半径を取得
    
    const int segments = 16; // 円を何分割して線分で表すか
    Draw::GetInstance().DrawSphere(segments, radius, center, Colors::White, 3);
};

bool SphereCollider::IsPointInside(const SimpleMath::Vector3& point) const
{
    return (point - GetCenter()).LengthSquared() <= (r * r);
}

CollisionInfo NarrowPhase::IsColliding(SphereCollider& a, SphereCollider& b)
{
    // 各球の中心点
    SimpleMath::Vector3 centerA = a.GetCenter() + a.GetPosOffset();
    SimpleMath::Vector3 centerB = b.GetCenter() + b.GetPosOffset();

    // 球の距離ベクトルと距離、半径の合計
    SimpleMath::Vector3 dir = centerA - centerB;
    float dist = dir.Length();
    float rSum = a.GetRadius() + b.GetRadius();

    //衝突していなかったら押し戻しをしない
    CollisionInfo info{};
    info.is = dist <= rSum;
    if (!info.is) return info;

    // 内包されていなかったら法線を計算する
    if (dist > 0.0001f)
    {
        info.normal = dir / dist;
    }
    // 内包されていたら法線を強制で割り当てる
    else
    {
        info.normal = SimpleMath::Vector3::UnitY;
    }

    // 法線 x (半径の合計と中心間の距離)
    info.push = info.normal * (rSum - dist);
    return info;
}

