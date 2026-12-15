#pragma once

#include "pch.h"
#include "Common/Collider/Collider.h"
#include "Common/Collider/NarrowPhase.h"
#include "Game/GamePlay/GameObject/GameObject.h"

PlaneCollider::PlaneCollider()
 : PlaneCollider(
     SimpleMath::Vector3::Zero, 
     SimpleMath::Vector3{ 1.0f,1.0f, 1.0f },
      SimpleMath::Quaternion()
 )
{
    Clear();
}
PlaneCollider::PlaneCollider(float f)
 : PlaneCollider(
     SimpleMath::Vector3::Zero, 
     SimpleMath::Vector3{ f,f,f },
      SimpleMath::Quaternion()
 )
{

}

PlaneCollider::PlaneCollider(SimpleMath::Vector3 pos, SimpleMath::Vector3 size, SimpleMath::Quaternion rotato, bool isTrigger)
	: Collider(
		pos,
		size,
		SimpleMath::Vector3::Zero,
		Type::Plane,
        isTrigger
	)
{
	SimpleMath::Matrix mat = SimpleMath::Matrix::CreateFromQuaternion(rotato);

	this->vecRight = mat.Right();
	this->vecForward = mat.Forward();
	this->vec = mat.Up();
}

void PlaneCollider::Clear()
{
}

CollisionInfo NarrowPhase::IsColliding(PlaneCollider& plane, SimpleMath::Vector2& point)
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


