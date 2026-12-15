#pragma once

#include "pch.h"
#include "Common/Collider/Collider.h"
#include "Common/Collider/NarrowPhase.h"
#include "Game/GamePlay/GameObject/GameObject.h"

// ---- TriangleCollider ---- //
TriangleCollider::TriangleCollider(SimpleMath::Vector3 p0, SimpleMath::Vector3 p1, SimpleMath::Vector3 p2, bool isTrigger)
    : Collider(
        p0, 
        SimpleMath::Vector3::Zero, 
        SimpleMath::Vector3::Zero, 
        Type::Triangle, 
        isTrigger
    )
    , v0(p0), v1(p1), v2(p2)
{
    // 作成された瞬間に「法線」を計算して記憶しておく！
    SimpleMath::Vector3 edge1 = v1 - v0;
    SimpleMath::Vector3 edge2 = v2 - v0;
    
    normal = edge1.Cross(edge2);
    normal.Normalize();
}

SimpleMath::Vector3 TriangleCollider::GetCenter() const
{
        return (v0 + v1 + v2) / 3.0f;
}


