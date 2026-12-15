#pragma once

#include "pch.h"
#include "Common/Collider/Collider.h"
#include "Common/Collider/NarrowPhase.h"
#include "Game/GamePlay/GameObject/GameObject.h"

const BoxCollider BoxCollider::Zero(SimpleMath::Vector3{ 0.0f, 0.0f, 0.0f }, SimpleMath::Vector3{ 0.0f, 0.0f, 0.0f }, SimpleMath::Vector3::Zero);
const BoxCollider BoxCollider::One(SimpleMath::Vector3{ 0.0f, 0.0f, 0.0f }, SimpleMath::Vector3{ 1.0f, 1.0f, 1.0f }, SimpleMath::Vector3::Zero);

// ---- BoxCollider ---- //
BoxCollider::BoxCollider()
    : BoxCollider(
        {0,0,0}, 
        {1,1,1}, 
        {0,0,0}
    )
{
    Clear();
}

BoxCollider::BoxCollider(float f)
    : BoxCollider(
        { 0,0,0 }, 
        {f,f,f}, 
         SimpleMath::Vector3::Zero
    )
{
}

BoxCollider::BoxCollider(float f, bool center)
 : BoxCollider(
     { center ? SimpleMath::Vector3(- (f / 2), 0, -(f / 2)) : SimpleMath::Vector3::Zero },
     {f,f,f},
      SimpleMath::Vector3::Zero
 )
{
}

BoxCollider::BoxCollider(SimpleMath::Vector3 pos, SimpleMath::Vector3 size, bool center, [[maybe_unused]] bool isTrigger)
        :BoxCollider(
            pos  ,
            size,
            SimpleMath::Vector3::Zero,
            center,
            isTrigger
        )
{
    m_offset = SimpleMath::Vector3{
                center ?
                    SimpleMath::Vector3(-size.x / 2, 0, -size.z / 2) :
                    SimpleMath::Vector3::Zero };
}

BoxCollider::BoxCollider(SimpleMath::Vector3 pos, SimpleMath::Vector3 size,  SimpleMath::Vector3 vec, bool center , bool isTrigger)
    : Collider(
        pos, 
        size, 
        vec,
        Type::Box,
        isTrigger
    )
{
        m_offset = SimpleMath::Vector3{
                center ?
                    SimpleMath::Vector3(-size.x / 2, 0, -size.z / 2) :
                    SimpleMath::Vector3::Zero };
}

void BoxCollider::Clear()
{
}

bool BoxCollider::IsPointInside(const SimpleMath::Vector3& point) const
{
    SimpleMath::Vector3 minP = position;
    SimpleMath::Vector3 maxP = position + size;

    return point.x >= minP.x && point.x <= maxP.x
        && point.y >= minP.y && point.y <= maxP.y
        && point.z >= minP.z && point.z <= maxP.z;
}

float* BoxCollider::GetAxisFromSize(SimpleMath::Vector3 v)
{
	float f = (v.x * GetSize().x / 2 +
	v.y * GetSize().y / 2 +
	v.z * GetSize().z / 2);
	return &f;
}

CollisionInfo NarrowPhase::IsColliding(BoxCollider& box, SimpleMath::Vector3& point)
{
    auto boxPos = box.GetPos(); 
    auto boxOffset = box.GetPosOffset();
    auto boxSize = box.GetSize();

    return CollisionInfo{
        point.x >= boxPos.x + boxOffset.x &&
        point.x <= boxPos.x + boxOffset.x + boxSize.x &&
        point.y >= boxPos.y + boxOffset.y &&
        point.y <= boxPos.y + boxOffset.y + boxSize.y &&
        point.z >= boxPos.z + boxOffset.z &&
        point.z <= boxPos.z + boxOffset.z + boxSize.z, 
        SimpleMath::Vector3::Zero, 
        SimpleMath::Vector3::Zero 
    };
}

CollisionInfo NarrowPhase::IsColliding(BoxCollider& boxA, BoxCollider& boxB)
{
    // 各ボックスの最小地点と最大地点を取得
    const auto aMin = boxA.GetPos();
    const auto aMax = aMin + boxA.GetSize();
    const auto bMin = boxB.GetPos();
    const auto bMax = bMin + boxB.GetSize();

    CollisionInfo info{};
    // 接触していなかったら押し戻し処理をしない
    info.is =
        aMin.x <= bMax.x && aMax.x >= bMin.x &&
        aMin.y <= bMax.y && aMax.y >= bMin.y &&
        aMin.z <= bMax.z && aMax.z >= bMin.z;
    if (!info.is) return info;

    // めり込み量
    float penetration = std::numeric_limits<float>::max();
    // 入れ替え処理
    auto consider = [&](float distance, SimpleMath::Vector3 normal)
    {
        if (distance < penetration)
        {
            penetration = distance;
            info.normal = normal;
        }
    };

    // 各方向の距離を比較
    consider(bMax.y - aMin.y, SimpleMath::Vector3(0, 1, 0));
    consider(aMax.y - bMin.y, SimpleMath::Vector3(0, -1, 0));
    consider(bMax.x - aMin.x, SimpleMath::Vector3(1, 0, 0));
    consider(aMax.x - bMin.x, SimpleMath::Vector3(-1, 0, 0));
    consider(bMax.z - aMin.z, SimpleMath::Vector3(0, 0, 1));
    consider(aMax.z - bMin.z, SimpleMath::Vector3(0, 0, -1));

    // 押し戻し割合と誤差対策
    constexpr float percent = 0.8f;
    constexpr float slop = 0.005f;
    // 押し戻し距離を計算
    info.push = std::max(penetration - slop, 0.0f) * percent * info.normal;
    return info;
}

CollisionInfo NarrowPhase::IsColliding(BoxCollider& box, SphereCollider& sphere)
{
    // ボックスの最小最大地点と球の中心、半径
    const auto boxMin = box.GetPos();
    const auto boxMax = boxMin + box.GetSize();
    const auto center = sphere.GetCenter();
    const float radius = sphere.GetRadius();
    // 各軸で球の中心をボックスの中にクランプ
    const SimpleMath::Vector3 closest{
        std::clamp(center.x, boxMin.x, boxMax.x),
        std::clamp(center.y, boxMin.y, boxMax.y),
        std::clamp(center.z, boxMin.z, boxMax.z)
    };
    
    // クランプ後の座標と球の中心との距離ベクトルと距離
    const auto delta = closest - center; // Sphere -> Box (first argument).
    const float distance = delta.Length();
    CollisionInfo info{};
    // 接触していなかったら押し戻し処理をしない
    info.is = distance <= radius;
    if (!info.is) return info;

    // 押し戻し距離
    float penetration;
    // 球の中に内包されていなかったら
    if (distance > 0.0f)
    {
        info.normal = delta / distance;
        penetration = radius - distance;
    }
    // 内包されていた場合各軸を比較して一番距離が短いものから法線と押し戻し量を保存
    else
    {
        penetration = std::numeric_limits<float>::max();
        auto consider = [&](float amount, SimpleMath::Vector3 normal)
        {
            if (amount < penetration)
            {
                penetration = amount;
                info.normal = normal;
            }
        };
        consider(center.y - boxMin.y + radius, SimpleMath::Vector3(0, 1, 0));
        consider(boxMax.y - center.y + radius, SimpleMath::Vector3(0, -1, 0));
        consider(center.x - boxMin.x + radius, SimpleMath::Vector3(1, 0, 0));
        consider(boxMax.x - center.x + radius, SimpleMath::Vector3(-1, 0, 0));
        consider(center.z - boxMin.z + radius, SimpleMath::Vector3(0, 0, 1));
        consider(boxMax.z - center.z + radius, SimpleMath::Vector3(0, 0, -1));
    }
    info.push = info.normal * penetration;
    return info;
}


