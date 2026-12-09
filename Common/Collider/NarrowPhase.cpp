#pragma once

#include "pch.h"
#include "NarrowPhase.h"
#include "Game/GamePlay/GameObject/GameObject.h"
#include <tchar.h>
#include <algorithm>
#include <array>
#include <limits>

namespace
{
    CollisionInfo IsCollidingCompound(CompoundCollider& compound, Collider* other, bool compoundFirst)
    {
        auto* provider = compound.GetColliderPartOwner();
        if (!provider)
            return {};

        // 箱との判定が実装済みの形状を、外箱で先に絞り込む
        const Type otherType = other->GetType();
        if (otherType != Type::Line && otherType != Type::Triangle && otherType != Type::Plane &&
            !NarrowPhase::CollsionPairHelper<BoxCollider>(&compound, other).is)
            return {};

        // 元の引数順で部品を判定し、法線と押し戻しの向きを保つ
        const int count = provider->GetColliderPartCount();
        for (int i = 0; i < count; ++i)
        {
            Collider* part = provider->GetColliderPart(i);
            if (!part || !part->GetEnable())
                continue;

            const auto info = compoundFirst
                ? NarrowPhase::IsColliding(part, other)
                : NarrowPhase::IsColliding(other, part);
            if (info.is)
                return info;
        }

        // 外箱だけが重なっていても、部品との接触がなければ衝突なし
        return {};
    }
}

CollisionInfo NarrowPhase::IsColliding(Collider* a, Collider* b)
{
    if (a->GetType() == Type::Compound)
        return IsCollidingCompound(*static_cast<CompoundCollider*>(a), b, true);
    if (b->GetType() == Type::Compound)
        return IsCollidingCompound(*static_cast<CompoundCollider*>(b), a, false);

    Type aT = a->GetType();
    
    switch (aT)
    {
    case Type::Line:
        return CollsionPairHelper<LineCollider>(a, b);
    case Type::Triangle:
        return CollsionPairHelper<TriangleCollider>(a, b);
    case Type::Plane:
        return CollsionPairHelper<PlaneCollider>(a, b);
    case Type::Box:
        return CollsionPairHelper<BoxCollider>(a, b);
    case Type::OBB:
        return CollsionPairHelper<OBBCollider>(a, b);
    case Type::Sphere:
        return CollsionPairHelper<SphereCollider>(a, b);
    case Type::Capsule:
        return CollsionPairHelper<CapsuleCollider>(a, b);
    case Type::Cylinder:
        return CollsionPairHelper<CylinderCollider>(a, b);
    }

    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(const SimpleMath::Vector2& point, const PlaneCollider& plane)
{
    auto planePos = plane.GetPos();
    auto planeSize = plane.GetSize();

    CollisionInfo info{};
    info.is = point.x >= planePos.x &&
        point.x <= planePos.x + planeSize.x &&
        point.y >= planePos.y &&
        point.y <= planePos.y + planeSize.y;

    return  info;
}

CollisionInfo NarrowPhase::IsColliding(PlaneCollider& planeA, PlaneCollider& planeB)
{
    auto aPos = planeA.GetPos();
    auto aOffset = planeA.GetPosOffset();
    auto aSize = planeA.GetSize();
    auto bPos = planeB.GetPos();
    auto bOffset = planeB.GetPosOffset();
    auto bSize = planeB.GetSize();
    
    CollisionInfo info{};
    info.is = aPos.x + aOffset.x + aSize.x >= bPos.x + bOffset.x &&
        aPos.x + aOffset.x <= bPos.x + bSize.x + bOffset.x &&
        aPos.y + aOffset.y + aSize.y >= bPos.y + bOffset.y &&
        aPos.y + aOffset.y <= bPos.y + bSize.y + bOffset.y;

    if (!info.is)return info;

    float overlapX = (planeA.GetSize().x + planeB.GetSize().x) + std::abs(planeB.GetCenter().x - planeA.GetCenter().x);
    float overlapY = (planeA.GetSize().y + planeB.GetSize().y) + std::abs(planeB.GetCenter().y - planeA.GetCenter().y);
    float penetration = std::min(overlapX, overlapY);

    info.normal = planeB.GetCenter() - planeA.GetCenter();
    info.normal.Normalize();
    info.push = info.normal * penetration;

    return info;
}

CollisionInfo NarrowPhase::IsColliding(SimpleMath::Vector3& point, BoxCollider& box)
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
        point.z <= boxPos.z + boxOffset.z + boxSize.z, SimpleMath::Vector3::Zero, SimpleMath::Vector3::Zero };
}

CollisionInfo NarrowPhase::IsColliding(BoxCollider& boxA, BoxCollider& boxB)
{
    // UpdateCollider() has already applied each collider's position offset.
    const auto aMin = boxA.GetPos();
    const auto aMax = aMin + boxA.GetSize();
    const auto bMin = boxB.GetPos();
    const auto bMax = bMin + boxB.GetSize();

    CollisionInfo info{};
    info.is =
        aMin.x <= bMax.x && aMax.x >= bMin.x &&
        aMin.y <= bMax.y && aMax.y >= bMin.y &&
        aMin.z <= bMax.z && aMax.z >= bMin.z;
    if (!info.is) return info;

    // Escape distances also handle one box being contained in the other.
    float penetration = std::numeric_limits<float>::max();
    auto consider = [&](float distance, SimpleMath::Vector3 normal)
    {
        if (distance < penetration)
        {
            penetration = distance;
            info.normal = normal;
        }
    };
    consider(bMax.y - aMin.y, SimpleMath::Vector3(0, 1, 0));
    consider(aMax.y - bMin.y, SimpleMath::Vector3(0, -1, 0));
    consider(bMax.x - aMin.x, SimpleMath::Vector3(1, 0, 0));
    consider(aMax.x - bMin.x, SimpleMath::Vector3(-1, 0, 0));
    consider(bMax.z - aMin.z, SimpleMath::Vector3(0, 0, 1));
    consider(aMax.z - bMin.z, SimpleMath::Vector3(0, 0, -1));

    constexpr float percent = 0.8f;
    constexpr float slop = 0.005f;
    info.push = std::max(penetration - slop, 0.0f) * percent * info.normal;
    return info;
}
CollisionInfo NarrowPhase::IsColliding(BoxCollider& box, SphereCollider& sphere)
{
    // Positions already include offsets applied by UpdateCollider().
    const auto boxMin = box.GetPos();
    const auto boxMax = boxMin + box.GetSize();
    const auto center = sphere.GetCenter();
    const float radius = sphere.GetRadius();
    const SimpleMath::Vector3 closest{
        std::clamp(center.x, boxMin.x, boxMax.x),
        std::clamp(center.y, boxMin.y, boxMax.y),
        std::clamp(center.z, boxMin.z, boxMax.z)
    };
    const auto delta = closest - center; // Sphere -> Box (first argument).
    const float distance = delta.Length();
    CollisionInfo info{};
    info.is = distance <= radius;
    if (!info.is) return info;

    float penetration;
    if (distance > 0.0f)
    {
        info.normal = delta / distance;
        penetration = radius - distance;
    }
    else
    {
        // The center is inside: move the box until a face clears the sphere.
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
CollisionInfo NarrowPhase::IsColliding(SphereCollider& a, SphereCollider& b)
{
    SimpleMath::Vector3 centerA = a.GetCenter() + a.GetPosOffset();
    SimpleMath::Vector3 centerB = b.GetCenter() + b.GetPosOffset();

    SimpleMath::Vector3 dir = centerA - centerB;
    float dist = dir.Length();
    float rSum = a.GetRadius() + b.GetRadius();

    CollisionInfo info{};
    info.is = dist <= rSum;
    if (!info.is) return info;

    if (dist > 0.0001f)
    {
        info.normal = dir / dist;
    }
    else
    {
        info.normal = SimpleMath::Vector3::UnitY;
    }

    info.push = info.normal * (rSum - dist);
    return info;
}

CollisionInfo NarrowPhase::IsColliding(CapsuleCollider& capsuleA, CapsuleCollider& capsuleB)
{
    // それぞれの始点と終点との差ベクトル
    SimpleMath::Vector3 a_d = capsuleA.GetSegmentEnd() - capsuleA.GetSegmentStart();
    SimpleMath::Vector3 b_d = capsuleB.GetSegmentEnd() - capsuleB.GetSegmentStart();
    // 二つのカプセルの半径の長さ
    SimpleMath::Vector3 r = capsuleA.GetSegmentStart() - capsuleB.GetSegmentStart();

    // それぞれの距離の二乗
    float a_to_b = a_d.Dot(a_d);
    float b_to_a = b_d.Dot(b_d);
    // (何これ？)
    float f = b_d.Dot(r);

    // 誤差対策用の定数
    static constexpr float EPS = 0.001f;

    float s = 0;
    float t = 0;

    // 両方とも距離が誤差対策以下だったら球扱い
    if (a_to_b <= EPS && b_to_a <= EPS)
    {
        s = 0;
        t = 0;
    }
    // 対象だけ誤差以下だったら
    else if (a_to_b <= EPS)
    {
        s = 0;
        t = MathLib::Clamp(f / b_to_a, 0.0f, 1.0f);
    }
    else
    {
        // (これは何？)
        float c = a_d.Dot(r);
        if (b_to_a <= EPS)
        {
            t = 0;
            // (なんで-c?)
            s = MathLib::Clamp(-c / a_to_b, 0.0f, 1.0f);
        }
        else
        {
            float d = a_d.Dot(b_d);
            float denom = a_to_b * b_to_a - d * d;
            if (denom != 0)
            {
                s = MathLib::Clamp((d * f - c * b_to_a) / denom, 0.0f, 1.0f);
            }
            else
            {
                s = 0;  // 平行な場合
            }
            t = (d * s + f) / b_to_a;  // ← ifの外に出す(両方のケースで必要)

            if (t < 0)
            {
                t = 0;
                s = MathLib::Clamp(-c / a_to_b, 0.0f, 1.0f);
            }
            else if (t > 1)
            {
                t = 1;
                s = MathLib::Clamp((d - c) / a_to_b, 0.0f, 1.0f);
            }

        }
    }

    SimpleMath::Vector3 closestA = capsuleA.GetSegmentStart() + s * a_d;
    SimpleMath::Vector3 closestB = capsuleB.GetSegmentStart() + t * b_d;
    float distance = (closestA - closestB).Length();

    CollisionInfo info{};
    info.is = distance <= (capsuleA.GetRadius() + capsuleB.GetRadius());

    if (!info.is) return info;

    float r_sum = capsuleA.GetRadius() + capsuleB.GetRadius();

    float penetration = r_sum - distance;
    info.normal = (closestA - closestB);
    info.normal.Normalize();

    info.push = info.normal * penetration;

    return info;
}

CollisionInfo NarrowPhase::IsColliding(CapsuleCollider& capsule, SphereCollider& sphere)
{
    SimpleMath::Vector3 segStart = capsule.GetSegmentStart();
    SimpleMath::Vector3 segEnd = capsule.GetSegmentEnd();
    SimpleMath::Vector3 sphereCenter = sphere.GetCenter();

    SimpleMath::Vector3 d = segEnd - segStart;
    float lenSq = d.Dot(d);

    static constexpr float EPS = 0.0001f;
    float t = 0.0f;

    // 芯の長さがほぼ0(球扱い)でなければ、射影パラメータtを計算
    if (lenSq > EPS)
    {
        t = (sphereCenter - segStart).Dot(d) / lenSq;
        t = MathLib::Clamp(t, 0.0f, 1.0f);
    }

    // 球の中心に一番近い、カプセルの芯上の点
    SimpleMath::Vector3 closestPoint = segStart + t * d;

    float distance = (closestPoint - sphereCenter).Length();

    CollisionInfo info{};
    info.is = distance <= (capsule.GetRadius() + sphere.GetRadius());

    if (!info.is) return info;

    float r_sum = capsule.GetRadius() + sphere.GetRadius();
    float penetration = r_sum - distance;

    info.normal = d / distance;
    info.push = info.normal * penetration;

    return info;
}

CollisionInfo NarrowPhase::IsColliding(CapsuleCollider& capsule, BoxCollider& box)
{
    // UpdateCollider() already includes the position offset in the collider position.
    SimpleMath::Vector3 segStart = capsule.GetSegmentStart();
    SimpleMath::Vector3 segEnd = capsule.GetSegmentEnd();

    // ボックスの範囲(最小座標・最大座標)
    SimpleMath::Vector3 boxMin = box.GetPos();               // 角(コーナー)
    SimpleMath::Vector3 boxMax = boxMin + box.GetSize();     // 角 + サイズ

    SimpleMath::Vector3 d = segEnd - segStart;
    static constexpr float EPS = 0.0001f;

    // Between crossings of the six box planes, squared distance is quadratic in t.
    const std::array<float, 3> start{ segStart.x, segStart.y, segStart.z };
    const std::array<float, 3> direction{ d.x, d.y, d.z };
    const std::array<float, 3> minimum{ boxMin.x, boxMin.y, boxMin.z };
    const std::array<float, 3> maximum{ boxMax.x, boxMax.y, boxMax.z };
    std::array<double, 8> cuts{ 0.0, 1.0 };
    int cutCount = 2;
    for (int axis = 0; axis < 3; ++axis)
    {
        if (direction[axis] == 0.0f) continue;
        for (float plane : { minimum[axis], maximum[axis] })
        {
            const double t = (static_cast<double>(plane) - start[axis]) / direction[axis];
            if (t > 0.0 && t < 1.0) cuts[cutCount++] = t;
        }
    }
    std::sort(cuts.begin(), cuts.begin() + cutCount);

    double bestDistanceSq = std::numeric_limits<double>::max();
    double bestT = 0.0;
    auto consider = [&](double t)
    {
        double distanceSq = 0.0;
        for (int axis = 0; axis < 3; ++axis)
        {
            const double value = start[axis] + t * direction[axis];
            const double closest = std::clamp(value,
                static_cast<double>(minimum[axis]), static_cast<double>(maximum[axis]));
            const double diff = value - closest;
            distanceSq += diff * diff;
        }
        if (distanceSq < bestDistanceSq)
        {
            bestDistanceSq = distanceSq;
            bestT = t;
        }
    };

    for (int i = 0; i + 1 < cutCount; ++i)
    {
        const double lo = cuts[i];
        const double hi = cuts[i + 1];
        const double mid = (lo + hi) * 0.5;
        double quadratic = 0.0;
        double linear = 0.0;
        for (int axis = 0; axis < 3; ++axis)
        {
            const double value = start[axis] + mid * direction[axis];
            if (value >= minimum[axis] && value <= maximum[axis]) continue;
            const double plane = value < minimum[axis] ? minimum[axis] : maximum[axis];
            quadratic += static_cast<double>(direction[axis]) * direction[axis];
            linear += direction[axis] * (static_cast<double>(start[axis]) - plane);
        }
        consider(lo);
        consider(hi);
        if (quadratic > 0.0) consider(std::clamp(-linear / quadratic, lo, hi));
    }
    const SimpleMath::Vector3 p = segStart + static_cast<float>(bestT) * d;

    // 最終的なpに対するボックス側の最近接点をもう一度求める
    SimpleMath::Vector3 closestOnBox
    {
        MathLib::Clamp(p.x, boxMin.x, boxMax.x),
        MathLib::Clamp(p.y, boxMin.y, boxMax.y),
        MathLib::Clamp(p.z, boxMin.z, boxMax.z)
    };


    SimpleMath::Vector3 delta = p - closestOnBox;
    float distance = delta.Length();

    CollisionInfo info{};
    info.is = distance <= capsule.GetRadius();
    if (!info.is) return info;

    // 最近接点が離れていれば、その差から押し戻し方向を求める
    if (distance > EPS)
    {
        float penetration = capsule.GetRadius() - distance;
        info.normal = delta / distance;
        info.push = info.normal * penetration;
    }
    // 芯が内部にあるなど、距離がほぼゼロなら六方向の脱出量を比較する
    else
    {
        // 押し戻し量
        float push = std::numeric_limits<float>::max();
        // 半径
        float radius = capsule.GetRadius();

        // 正の移動量を比較し、最も小さい方向を選ぶ
        auto calcPush = [&](float amount, SimpleMath::Vector3 normal)
        {
            if (amount < push)
            {
                push = amount;
                info.normal = normal;
            }
        };

        // +Y：カプセル最下部をボックス上面まで上げる
        calcPush(
            boxMax.y - (std::min(segStart.y, segEnd.y) - radius),
            SimpleMath::Vector3::Up
        );

        // -Y：カプセル最上部をボックス下面まで下げる
        calcPush(
            (std::max(segStart.y, segEnd.y) + radius) - boxMin.y,
            SimpleMath::Vector3::Down
        );

        // +X
        calcPush(
            boxMax.x - (std::min(segStart.x, segEnd.x) - radius),
            SimpleMath::Vector3::Right
        );

        // -X
        calcPush(
            (std::max(segStart.x, segEnd.x) + radius) - boxMin.x,
            SimpleMath::Vector3::Left
        );

        // +Z
        calcPush(
            boxMax.z - (std::min(segStart.z, segEnd.z) - radius),
            SimpleMath::Vector3(0.0f, 0.0f, 1.0f)
        );

        // -Z
        calcPush(
            (std::max(segStart.z, segEnd.z) + radius) - boxMin.z,
            SimpleMath::Vector3(0.0f, 0.0f, -1.0f)
        );

        info.push = info.normal * push;

    }

    return info;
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
        SimpleMath::Vector3 q
        {
            MathLib::Clamp(p.x, boxMin.x, boxMax.x),
            MathLib::Clamp(p.y, boxMin.y, boxMax.y),
            MathLib::Clamp(p.z, boxMin.z, boxMax.z)
        };

        float t = 0.0f;
        if (lenSq > EPS)
        {
            t = (q - bottom).Dot(d) / lenSq;
            t = MathLib::Clamp(t, 0.0f, 1.0f); // 円柱は端点クランプでOK(蓋が平らなので)
        }
        p = bottom + t * d;
    }

    SimpleMath::Vector3 closestOnBox
    {
        MathLib::Clamp(p.x, boxMin.x, boxMax.x),
        MathLib::Clamp(p.y, boxMin.y, boxMax.y),
        MathLib::Clamp(p.z, boxMin.z, boxMax.z)
    };

    float distance = (p - closestOnBox).Length();

    CollisionInfo info;
    info.is = distance <= radius;

    return info;
}

CollisionInfo NarrowPhase::IsColliding(OBBCollider& obbA, OBBCollider& obbB)
{
    // OBBの中心間ベクトル
    SimpleMath::Vector3 interval = obbA.GetPos() - obbB.GetPos();

    // 回転行列
    SimpleMath::Matrix rotA = obbA.CreateRotMatrix();
    SimpleMath::Matrix rotB = obbB.CreateRotMatrix();

    // OBBの各ローカル軸をワールド空間へ変換
    SimpleMath::Vector3 NAx = SimpleMath::Vector3::Transform(obbA.GetAxisX(), rotA);
    SimpleMath::Vector3 NAy = SimpleMath::Vector3::Transform(obbA.GetAxisY(), rotA);
    SimpleMath::Vector3 NAz = SimpleMath::Vector3::Transform(obbA.GetAxisZ(), rotA);
    SimpleMath::Vector3 NBx = SimpleMath::Vector3::Transform(obbB.GetAxisX(), rotB);
    SimpleMath::Vector3 NBy = SimpleMath::Vector3::Transform(obbB.GetAxisY(), rotB);
    SimpleMath::Vector3 NBz = SimpleMath::Vector3::Transform(obbB.GetAxisZ(), rotB);

    // 各軸方向の半径ベクトル
    SimpleMath::Vector3 Ax = NAx * obbA.GetHalfExtents().x;
    SimpleMath::Vector3 Ay = NAy * obbA.GetHalfExtents().y;
    SimpleMath::Vector3 Az = NAz * obbA.GetHalfExtents().z;
    SimpleMath::Vector3 Bx = NBx * obbB.GetHalfExtents().x;
    SimpleMath::Vector3 By = NBy * obbB.GetHalfExtents().y;
    SimpleMath::Vector3 Bz = NBz * obbB.GetHalfExtents().z;

    // 最小めり込み量と、そのときの軸
    SimpleMath::Vector3 bestAxis{};
    float minPenetration = FLT_MAX;

    // めり込み量を更新するラムダ
    auto judge =
        [&minPenetration, &bestAxis]
        (float penetration, SimpleMath::Vector3 axis)
        {
            if (penetration < minPenetration)
            {
                minPenetration = penetration;
                bestAxis = axis;
            }
        };

    CollisionInfo info{};
    info.is = false;

    // 通常のSAT軸を判定
    auto judgeAxis =
        [&](SimpleMath::Vector3 axis,
            float rA,
            float rB)
        {
            float distance =  std::abs(interval.Dot(axis));

            // 分離している
            if (distance > rA + rB)
                return false;

            // めり込み量
            judge(rA + rB - distance,axis);

            return true;
        };

    // ======================================
    // Cross軸用の判定
    // ======================================
    constexpr float EPSILON = 1e-6f;

    auto judgeCrossAxis =
        [&](SimpleMath::Vector3 axis,
            SimpleMath::Vector3 a0,
            SimpleMath::Vector3 a1,
            SimpleMath::Vector3 b0,
            SimpleMath::Vector3 b1)
        {
            // Cross軸がほぼゼロなら無視
            float lengthSq = axis.LengthSquared();

            if (lengthSq < EPSILON)
            {
                return true;
            }

            // Cross軸を正規化
            axis /= std::sqrt(lengthSq);

            // A側の射影半径
            float rA = MathLib::LenSegOnSeparateAxis(&axis,&a0,&a1);

            // B側の射影半径
            float rB = MathLib::LenSegOnSeparateAxis(&axis,&b0,&b1);

            // 中心間距離を軸へ射影
            float distance = std::abs(interval.Dot(axis));

            // 分離していたら衝突していない
            if (distance > rA + rB)
                return false;

            // めり込み量を保存
            judge(rA + rB - distance,axis);

            return true;
        };

    // AのX軸
    if (!judgeAxis(NAx,obbA.GetHalfExtents().x,MathLib::LenSegOnSeparateAxis(&NAx,&Bx,&By,&Bz)))
        return info;

    // AのY軸
    if (!judgeAxis(NAy,obbA.GetHalfExtents().y,MathLib::LenSegOnSeparateAxis(&NAy,&Bx,&By,&Bz)))
        return info;
    
    // AのZ軸
    if (!judgeAxis(NAz,obbA.GetHalfExtents().z,MathLib::LenSegOnSeparateAxis(&NAz,&Bx,&By,&Bz)))
        return info;

    // BのX軸
    if (!judgeAxis(NBx,MathLib::LenSegOnSeparateAxis(&NBx,&Ax,&Ay,&Az),obbB.GetHalfExtents().x))
        return info;

    // BのY軸
    if (!judgeAxis(NBy,MathLib::LenSegOnSeparateAxis(&NBy, &Ax, &Ay, &Az), obbB.GetHalfExtents().y))
        return info;

    // BのZ軸
    if (!judgeAxis(NBz,MathLib::LenSegOnSeparateAxis(&NBz,&Ax,&Ay,&Az),obbB.GetHalfExtents().z))
        return info;

    // Ax × Bx
    SimpleMath::Vector3 cross{};
    cross.Cross(NAx, NBx);
    if (!judgeCrossAxis(cross,Ay, Az,By, Bz))
        return info;

    // Ax × By
    cross.Cross(NAx, NBy);
    if (!judgeCrossAxis(cross,Ay, Az,Bx, Bz))
        return info;

    // Ax × Bz
    cross.Cross(NAx, NBz);
    if (!judgeCrossAxis(cross,Ay, Az,Bx, By))
        return info;

    // Ay × Bx
    cross.Cross(NAy, NBx);
    if (!judgeCrossAxis(cross,Ax, Az,By, Bz))
        return info;

    // Ay × By
    cross.Cross(NAy, NBy);
    if (!judgeCrossAxis(cross,Ax, Az,Bx, Bz))
        return info;

    // Ay × Bz
    cross.Cross(NAy, NBz);
    if (!judgeCrossAxis(cross,Ax, Az,Bx, By))
        return info;

    // Az × Bx
    cross.Cross(NAz, NBx);
    if (!judgeCrossAxis(cross,Ax, Ay,By, Bz))
        return info;
    
    // Az × By
    cross.Cross(NAz, NBy);
    if (!judgeCrossAxis(cross,Ax, Ay,Bx, Bz))
        return info;

    // ⑮ Az × Bz
    cross.Cross(NAz, NBz);
    if (!judgeCrossAxis(cross,Ax, Ay,Bx, By))
        return info;

    info.is = true;

    // 法線の向きを B → A に統一
    info.normal = bestAxis;
    if (info.normal.Dot(interval) < 0.0f)
        info.normal = -info.normal;

    // 押し戻し量
    info.push = info.normal * minPenetration;

    return info;
}

CollisionInfo NarrowPhase::IsColliding(OBBCollider& obb, BoxCollider& box)
{
    // 中心間ベクトル
    // B(AABB) → A(OBB)
    SimpleMath::Vector3 interval = obb.GetPos() - box.GetCenter();

    // OBBの回転行列
    SimpleMath::Matrix rot = obb.CreateRotMatrix();

    // OBBのワールド軸
    SimpleMath::Vector3 NAx = SimpleMath::Vector3::Transform(obb.GetAxisX(), rot);
    SimpleMath::Vector3 NAy = SimpleMath::Vector3::Transform(obb.GetAxisY(), rot);
    SimpleMath::Vector3 NAz = SimpleMath::Vector3::Transform(obb.GetAxisZ(), rot);

    // OBBの半径ベクトル
    SimpleMath::Vector3 Ax = NAx * obb.GetHalfExtents().x;
    SimpleMath::Vector3 Ay = NAy * obb.GetHalfExtents().y;
    SimpleMath::Vector3 Az = NAz * obb.GetHalfExtents().z;

    // AABBの半サイズ
    SimpleMath::Vector3 boxHalf = box.GetSize() / 2.0f;

    // AABBの半径ベクトル
    SimpleMath::Vector3 Bx(1.0f, 0.0f, 0.0f);
    SimpleMath::Vector3 By(0.0f, 1.0f, 0.0f);
    SimpleMath::Vector3 Bz(0.0f, 0.0f, 1.0f);

    // AABBの正規化された軸
    SimpleMath::Vector3 NBx(1.0f, 0.0f, 0.0f);
    SimpleMath::Vector3 NBy(0.0f, 1.0f, 0.0f);
    SimpleMath::Vector3 NBz(0.0f, 0.0f, 1.0f);

    // 最小めり込み量
    float minPenetration = FLT_MAX;
    SimpleMath::Vector3 bestAxis{};

    // めり込み量と押し出し方向を更新
    auto judge = [&](float penetration, SimpleMath::Vector3 axis)
        {
            if (penetration < minPenetration)
            {
                minPenetration = penetration;
                bestAxis = axis;
            }
        };

    CollisionInfo info{};
    info.is = false;

    // 通常のSAT軸
    auto judgeAxis = [&](SimpleMath::Vector3 axis, float rA, float rB)
        {
            float centerDistance = interval.Dot(axis);
            float distance = std::abs(centerDistance);

            // 分離している
            if (distance > rA + rB)
                return false;

            // この軸方向で分離するために必要な最小移動量
            float penetration = rA + rB - distance;

            // AをBから離す方向にする
            //
            // centerDistance > 0
            // → Aはaxis方向にある
            //
            // centerDistance < 0
            // → Aは-axis方向にある
            //
            // centerDistance == 0
            // → 中心が完全一致しているため、
            //    この軸の向きをそのまま使用する
            if (centerDistance < 0.0f)
                axis = -axis;

            judge(penetration, axis);
            return true;
        };

    // Cross軸
    constexpr float EPSILON = 1e-6f;

    auto judgeCrossAxis = [&](SimpleMath::Vector3 axis, SimpleMath::Vector3 a0, SimpleMath::Vector3 a1, SimpleMath::Vector3 b0, SimpleMath::Vector3 b1)
        {
            // Cross軸がほぼゼロなら、この軸は不要
            float lengthSq = axis.LengthSquared();

            if (lengthSq < EPSILON)
                return true;

            // Cross軸を正規化
            axis /= std::sqrt(lengthSq);

            // OBB側の射影半径
            float rA = MathLib::LenSegOnSeparateAxis(&axis, &a0, &a1);

            // AABB側の射影半径
            float rB = MathLib::LenSegOnSeparateAxis(&axis, &b0, &b1);

            float centerDistance = interval.Dot(axis);
            float distance = std::abs(centerDistance);

            // 分離している
            if (distance > rA + rB)
                return false;

            // この軸方向で分離するために必要な最小移動量
            float penetration = rA + rB - distance;

            // AをBから離す方向にする
            if (centerDistance < 0.0f)
                axis = -axis;

            judge(penetration, axis);
            return true;
        };

    // OBB X軸
    if (!judgeAxis(NAx, obb.GetHalfExtents().x, MathLib::LenSegOnSeparateAxis(&NAx, &Bx, &By, &Bz)))
        return info;

    // OBB Y軸
    if (!judgeAxis(NAy, obb.GetHalfExtents().y, MathLib::LenSegOnSeparateAxis(&NAy, &Bx, &By, &Bz)))
        return info;

    // OBB Z軸
    if (!judgeAxis(NAz, obb.GetHalfExtents().z, MathLib::LenSegOnSeparateAxis(&NAz, &Bx, &By, &Bz)))
        return info;

    // AABB X軸
    if (!judgeAxis(NBx, MathLib::LenSegOnSeparateAxis(&NBx, &Ax, &Ay, &Az), boxHalf.x))
        return info;

    // AABB Y軸
    if (!judgeAxis(NBy, MathLib::LenSegOnSeparateAxis(&NBy, &Ax, &Ay, &Az), boxHalf.y))
        return info;

    // AABB Z軸
    if (!judgeAxis(NBz, MathLib::LenSegOnSeparateAxis(&NBz, &Ax, &Ay, &Az), boxHalf.z))
        return info;

    SimpleMath::Vector3 cross{};

    // Ax × Bx
    cross.Cross(NAx, NBx);
    if (!judgeCrossAxis(cross, Ay, Az, By, Bz))
        return info;

    // Ax × By
    cross.Cross(NAx, NBy);
    if (!judgeCrossAxis(cross, Ay, Az, Bx, Bz))
        return info;

    // Ax × Bz
    cross.Cross(NAx, NBz);
    if (!judgeCrossAxis(cross, Ay, Az, Bx, By))
        return info;

    // Ay × Bx
    cross.Cross(NAy, NBx);
    if (!judgeCrossAxis(cross, Ax, Az, By, Bz))
        return info;

    // Ay × By
    cross.Cross(NAy, NBy);
    if (!judgeCrossAxis(cross, Ax, Az, Bx, Bz))
        return info;

    // Ay × Bz
    cross.Cross(NAy, NBz);
    if (!judgeCrossAxis(cross, Ax, Az, Bx, By))
        return info;

    // Az × Bx
    cross.Cross(NAz, NBx);
    if (!judgeCrossAxis(cross, Ax, Ay, By, Bz))
        return info;

    // Az × By
    cross.Cross(NAz, NBy);
    if (!judgeCrossAxis(cross, Ax, Ay, Bx, Bz))
        return info;

    // Az × Bz
    cross.Cross(NAz, NBz);
    if (!judgeCrossAxis(cross, Ax, Ay, Bx, By))
        return info;

    // 15軸すべてで分離しなかった
    info.is = true;

    // SATで求めた最小押し出し方向
    info.normal = bestAxis;

    // 押し戻し量
    info.push = info.normal * minPenetration;

    OutputDebugStringA(
        ("interval = " +
            std::to_string(interval.x) + ", " +
            std::to_string(interval.y) + ", " +
            std::to_string(interval.z) + "\n" +
            "normal = " +
            std::to_string(info.normal.x) + ", " +
            std::to_string(info.normal.y) + ", " +
            std::to_string(info.normal.z) + "\n" +
            "penetration = " +
            std::to_string(minPenetration) + "\n").c_str()
    );

    return info;
}

CollisionInfo NarrowPhase::IsColliding(OBBCollider& obb, SphereCollider& sphere)
{
    using namespace DirectX::SimpleMath;

    // ボックスと球の中心
    Vector3 centerBox = obb.GetCenter() + obb.GetPosOffset();
    Vector3 centerSphere = sphere.GetCenter() + sphere.GetPosOffset();
    // ボックスと円の半径
    Vector3 half = obb.GetSize() / 2;
    float   radius = sphere.GetRadius();

    // OBB のローカル軸(列ベクトル。行/列の並びは環境に合わせる)
    auto euler = obb.GetRotation();
    Matrix rot = Matrix::CreateFromYawPitchRoll(euler.y, euler.x, euler.z);
    Vector3 axis[3] = { rot.Right(), rot.Up(), rot.Forward() };

    // 球の中心をボックスのローカル空間へ
    Vector3 d = centerSphere - centerBox;
    Vector3 local = { d.Dot(axis[0]), d.Dot(axis[1]), d.Dot(axis[2]) };

    // ローカル空間で最近接点
    Vector3 nearLocal =
    {
        MathLib::Clamp(local.x, -half.x, half.x),
        MathLib::Clamp(local.y, -half.y, half.y),
        MathLib::Clamp(local.z, -half.z, half.z)
    };

    Vector3 diffLocal = local - nearLocal;
    float distSq = diffLocal.LengthSquared();

    CollisionInfo info{};
    info.is = distSq <= radius * radius;
    if (!info.is) return info;

    Vector3 normalLocal;
    float penetration;

    if (distSq > 0.0001f * 0.0001f)
    {
        // 球の中心がボックスの外側
        float dist = std::sqrt(distSq);
        normalLocal = diffLocal / dist;
        penetration = radius - dist;
    }
    else
    {
        // 球の中心がボックスの内側:最も浅い面から押し出す
        float dx = half.x - std::abs(local.x);
        float dy = half.y - std::abs(local.y);
        float dz = half.z - std::abs(local.z);

        if (dx <= dy && dx <= dz)
        {
            normalLocal = { local.x >= 0 ? 1.0f : -1.0f, 0, 0 };
            penetration = dx + radius;
        }
        else if (dy <= dz)
        {
            normalLocal = { 0, local.y >= 0 ? 1.0f : -1.0f, 0 };
            penetration = dy + radius;
        }
        else
        {
            normalLocal = { 0, 0, local.z >= 0 ? 1.0f : -1.0f };
            penetration = dz + radius;
        }
    }

    // ワールドへ戻す(ボックス→球の向き)
    Vector3 normal = axis[0] * normalLocal.x
        + axis[1] * normalLocal.y
        + axis[2] * normalLocal.z;

    info.normal = normal;
    info.push = normal * penetration;   // 球を押し出すベクトル
    return info;
}

CollisionInfo NarrowPhase::IsColliding(OBBCollider& obb, CylinderCollider& cylinder)
{
    using namespace DirectX::SimpleMath;
    static constexpr float EPS = 0.0001f;

    // ---------- 円柱 ----------
    Vector3 bottom = cylinder.GetBottom();
    Vector3 top = cylinder.GetTop();
    Vector3 cylCenter = (bottom + top) * 0.5f;
    Vector3 cylAxis = top - bottom;
    float height = cylAxis.Length();
    if (height > EPS) cylAxis /= height; else cylAxis = Vector3::UnitY;
    float halfH = height * 0.5f;
    float R = cylinder.GetRadius();

    // ---------- OBB ----------
    Vector3 boxCenter = obb.GetCenter() + obb.GetPosOffset();
    Vector3 half = obb.GetSize() * 0.5f;

    Vector3 euler = obb.GetRotation();   // ラジアン前提(度ならここで変換)
    Matrix rot = Matrix::CreateFromYawPitchRoll(euler.y, euler.x, euler.z);
    Vector3 boxAxis[3] =
    {
        Vector3::TransformNormal(Vector3::UnitX, rot),
        Vector3::TransformNormal(Vector3::UnitY, rot),
        Vector3::TransformNormal(Vector3::UnitZ, rot),
    };

    auto toLocal = [&](const Vector3& w)
        {
            Vector3 v = w - boxCenter;
            return Vector3(v.Dot(boxAxis[0]), v.Dot(boxAxis[1]), v.Dot(boxAxis[2]));
        };
    auto clampBox = [&](const Vector3& v)
        {
            return Vector3(MathLib::Clamp(v.x, -half.x, half.x),
                MathLib::Clamp(v.y, -half.y, half.y),
                MathLib::Clamp(v.z, -half.z, half.z));
        };

    // ---------- 縁用の軸:軸線分とOBBの最近接点(ボックスのローカル空間で反復) ----------
    Vector3 bL = toLocal(bottom);
    Vector3 tL = toLocal(top);
    Vector3 dL = tL - bL;
    float lenSq = dL.Dot(dL);

    Vector3 pL = bL;
    for (int i = 0; i < 8; ++i)
    {
        Vector3 qL = clampBox(pL);
        float t = (lenSq > EPS) ? MathLib::Clamp((qL - bL).Dot(dL) / lenSq, 0.0f, 1.0f) : 0.0f;
        pL = bL + t * dL;
    }
    Vector3 qL = clampBox(pL);
    Vector3 rl = qL - pL;
    // ローカル → ワールドの向きへ
    Vector3 rimAxis = boxAxis[0] * rl.x + boxAxis[1] * rl.y + boxAxis[2] * rl.z;

    // ---------- 候補軸 ----------
    Vector3 axes[8];
    int count = 0;
    for (int i = 0; i < 3; ++i) axes[count++] = boxAxis[i];
    axes[count++] = cylAxis;
    for (int i = 0; i < 3; ++i) axes[count++] = cylAxis.Cross(boxAxis[i]);
    if (rimAxis.LengthSquared() > EPS * EPS) axes[count++] = rimAxis;

    // ---------- SAT ----------
    CollisionInfo info{};
    float minOverlap = FLT_MAX;
    Vector3 minAxis = Vector3::UnitY;

    for (int i = 0; i < count; ++i)
    {
        float l2 = axes[i].LengthSquared();
        if (l2 < 1e-6f) continue;                  // 平行で潰れた軸は飛ばす
        Vector3 n = axes[i] / std::sqrt(l2);

        // 円柱を n に射影した半径
        float ca = cylAxis.Dot(n);
        float rCyl = halfH * std::abs(ca) + R * std::sqrt(std::max(0.0f, 1.0f - ca * ca));

        // OBB を n に射影した半径
        float rBox = half.x * std::abs(boxAxis[0].Dot(n))
            + half.y * std::abs(boxAxis[1].Dot(n))
            + half.z * std::abs(boxAxis[2].Dot(n));

        float dist = (cylCenter - boxCenter).Dot(n);
        float overlap = rCyl + rBox - std::abs(dist);

        if (overlap < 0.0f) return info;           // 分離軸あり → 非衝突

        if (overlap < minOverlap)
        {
            minOverlap = overlap;
            minAxis = (dist >= 0.0f) ? n : -n;     // ボックス→円柱の向き
        }
    }

    info.is = true;
    info.normal = minAxis;
    info.push = minAxis * minOverlap;              // 円柱を押し出す量
    return info;
}

// 逆順のペアは既存の判定を使い、法線と押し戻しの向きを反転する。
CollisionInfo NarrowPhase::IsColliding(BoxCollider& box, OBBCollider& obb)
{
    return ReverseCollisionInfo(IsColliding(obb, box));
}

CollisionInfo NarrowPhase::IsColliding(BoxCollider& box, CapsuleCollider& capsule)
{
    return ReverseCollisionInfo(IsColliding(capsule, box));
}

CollisionInfo NarrowPhase::IsColliding(BoxCollider& box, CylinderCollider& cylinder)
{
    return ReverseCollisionInfo(IsColliding(cylinder, box));
}

CollisionInfo NarrowPhase::IsColliding(SphereCollider& sphere, BoxCollider& box)
{
    return ReverseCollisionInfo(IsColliding(box, sphere));
}

CollisionInfo NarrowPhase::IsColliding(SphereCollider& sphere, OBBCollider& obb)
{
    return ReverseCollisionInfo(IsColliding(obb, sphere));
}

CollisionInfo NarrowPhase::IsColliding(SphereCollider& sphere, CapsuleCollider& capsule)
{
    return ReverseCollisionInfo(IsColliding(capsule, sphere));
}

CollisionInfo NarrowPhase::IsColliding(CylinderCollider& cylinder, OBBCollider& obb)
{
    return ReverseCollisionInfo(IsColliding(obb, cylinder));
}

// ---- 未実装の衝突ペア（仮実装） ---- //
// TODO: 各ペアの衝突計算を実装する。それまでは非衝突を返す。
// TODO: LineCollider と LineCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] LineCollider& a, [[maybe_unused]] LineCollider& b)
{
    return CollisionInfo{};
}

// TODO: LineCollider と TriangleCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] LineCollider& a, [[maybe_unused]] TriangleCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(TriangleCollider& a, LineCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: LineCollider と PlaneCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] LineCollider& a, [[maybe_unused]] PlaneCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(PlaneCollider& a, LineCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: LineCollider と BoxCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] LineCollider& a, [[maybe_unused]] BoxCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(BoxCollider& a, LineCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: LineCollider と OBBCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] LineCollider& a, [[maybe_unused]] OBBCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(OBBCollider& a, LineCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: LineCollider と SphereCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] LineCollider& a, [[maybe_unused]] SphereCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(SphereCollider& a, LineCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: LineCollider と CapsuleCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] LineCollider& a, [[maybe_unused]] CapsuleCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(CapsuleCollider& a, LineCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: LineCollider と CylinderCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] LineCollider& a, [[maybe_unused]] CylinderCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(CylinderCollider& a, LineCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: TriangleCollider と TriangleCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] TriangleCollider& a, [[maybe_unused]] TriangleCollider& b)
{
    return CollisionInfo{};
}

// TODO: TriangleCollider と PlaneCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] TriangleCollider& a, [[maybe_unused]] PlaneCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(PlaneCollider& a, TriangleCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: TriangleCollider と BoxCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] TriangleCollider& a, [[maybe_unused]] BoxCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(BoxCollider& a, TriangleCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: TriangleCollider と OBBCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] TriangleCollider& a, [[maybe_unused]] OBBCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(OBBCollider& a, TriangleCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: TriangleCollider と SphereCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] TriangleCollider& a, [[maybe_unused]] SphereCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(SphereCollider& a, TriangleCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: TriangleCollider と CapsuleCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] TriangleCollider& a, [[maybe_unused]] CapsuleCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(CapsuleCollider& a, TriangleCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: TriangleCollider と CylinderCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] TriangleCollider& a, [[maybe_unused]] CylinderCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(CylinderCollider& a, TriangleCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: PlaneCollider と BoxCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] PlaneCollider& a, [[maybe_unused]] BoxCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(BoxCollider& a, PlaneCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: PlaneCollider と OBBCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] PlaneCollider& a, [[maybe_unused]] OBBCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(OBBCollider& a, PlaneCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: PlaneCollider と SphereCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] PlaneCollider& a, [[maybe_unused]] SphereCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(SphereCollider& a, PlaneCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: PlaneCollider と CapsuleCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] PlaneCollider& a, [[maybe_unused]] CapsuleCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(CapsuleCollider& a, PlaneCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: PlaneCollider と CylinderCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] PlaneCollider& a, [[maybe_unused]] CylinderCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(CylinderCollider& a, PlaneCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: OBBCollider と CapsuleCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] OBBCollider& a, [[maybe_unused]] CapsuleCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(CapsuleCollider& a, OBBCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: SphereCollider と CylinderCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] SphereCollider& a, [[maybe_unused]] CylinderCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(CylinderCollider& a, SphereCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: CapsuleCollider と CylinderCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] CapsuleCollider& a, [[maybe_unused]] CylinderCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::IsColliding(CylinderCollider& a, CapsuleCollider& b)
{
    return ReverseCollisionInfo(IsColliding(b, a));
}

// TODO: CylinderCollider と CylinderCollider の衝突判定
CollisionInfo NarrowPhase::IsColliding([[maybe_unused]] CylinderCollider& a, [[maybe_unused]] CylinderCollider& b)
{
    return CollisionInfo{};
}

CollisionInfo NarrowPhase::ReverseCollisionInfo(CollisionInfo info)
{
    info.normal = -info.normal;
    info.push = -info.push;
    return info;
}

template<typename TCollider>
CollisionInfo NarrowPhase::CollsionPairHelper(Collider* colA, Collider* colB)
{
    // もう一つの型を取得
    auto type = colB->GetType();
    // 型によって判定処理を呼び出し
    switch (type)
    {
        case Type::Box:
        case Type::Compound:
        {
            BoxCollider* boxB = static_cast<BoxCollider*>(colB);
            return IsColliding(*dynamic_cast<TCollider*>(colA), *boxB);
        }
        case Type::OBB:
        {
            OBBCollider* obbB = static_cast<OBBCollider*>(colB);
            return IsColliding(*dynamic_cast<TCollider*>(colA), *obbB);
        }
        case Type::Sphere:
        {
            SphereCollider* sphereB = static_cast<SphereCollider*>(colB);
            return IsColliding(*dynamic_cast<TCollider*>(colA), *sphereB);
        }
        case Type::Capsule:
        {
            CapsuleCollider* capsuleB = static_cast<CapsuleCollider*>(colB);
            return IsColliding(*dynamic_cast<TCollider*>(colA), *capsuleB);
        }
        case Type::Cylinder:
        {
            CylinderCollider* cylinderB = static_cast<CylinderCollider*>(colB);
            return IsColliding(*dynamic_cast<TCollider*>(colA), *cylinderB);
        }
    }

    return CollisionInfo{};

}

// 複合コライダーの型別オーバーロードも、共通の判定に合流する
CollisionInfo NarrowPhase::IsColliding(CompoundCollider& a, LineCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(CompoundCollider& a, TriangleCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(CompoundCollider& a, PlaneCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(CompoundCollider& a, BoxCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(CompoundCollider& a, OBBCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(CompoundCollider& a, SphereCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(CompoundCollider& a, CapsuleCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(CompoundCollider& a, CylinderCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(CompoundCollider& a, CompoundCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(LineCollider& a, CompoundCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(TriangleCollider& a, CompoundCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(PlaneCollider& a, CompoundCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(BoxCollider& a, CompoundCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(OBBCollider& a, CompoundCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(SphereCollider& a, CompoundCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(CapsuleCollider& a, CompoundCollider& b)
{
    return IsColliding(&a, &b);
}

CollisionInfo NarrowPhase::IsColliding(CylinderCollider& a, CompoundCollider& b)
{
    return IsColliding(&a, &b);
}
