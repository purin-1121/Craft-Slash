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

    // 引数の順番を調整する
    template<typename A, typename B>
    CollisionInfo DispatchPair(A& a, B& b)
    {
        // 通常の引数で関数があるか
        if constexpr (requires{
            static_cast<CollisionInfo(*)(A&, B&)>(&NarrowPhase::IsColliding);
        })
        {
            return NarrowPhase::IsColliding(a, b);
        }
        // 逆側の引数で関数があるか
        else if constexpr (requires{
            static_cast<CollisionInfo(*)(B&, A&)>(&NarrowPhase::IsColliding);
        })
        {
            return NarrowPhase::IsColliding(b, a);
        }
        // 判定が未実装の場合
        else
        {
            return {};
        }  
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
            return DispatchPair(*dynamic_cast<TCollider*>(colA), *boxB);
        }
        case Type::OBB:
        {
            OBBCollider* obbB = static_cast<OBBCollider*>(colB);
            return DispatchPair(*dynamic_cast<TCollider*>(colA), *obbB);
        }
        case Type::Sphere:
        {
            SphereCollider* sphereB = static_cast<SphereCollider*>(colB);
            return DispatchPair(*dynamic_cast<TCollider*>(colA), *sphereB);
        }
        case Type::Capsule:
        {
            CapsuleCollider* capsuleB = static_cast<CapsuleCollider*>(colB);
            return DispatchPair(*dynamic_cast<TCollider*>(colA), *capsuleB);
        }
        case Type::Cylinder:
        {
            CylinderCollider* cylinderB = static_cast<CylinderCollider*>(colB);
            return DispatchPair(*dynamic_cast<TCollider*>(colA), *cylinderB);
        }
    }

    return CollisionInfo{};

}
