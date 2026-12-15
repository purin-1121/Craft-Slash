#pragma once

#include "pch.h"
#include "Common/Collider/Collider.h"
#include "Common/Collider/NarrowPhase.h"
#include "Game/GamePlay/GameObject/GameObject.h"

// ---- LineCollider ---- //
LineCollider::LineCollider()
	: LineCollider(
		SimpleMath::Vector3::Zero,
		SimpleMath::Vector3::One
	)
{
}

LineCollider::LineCollider(SimpleMath::Vector3 pos, SimpleMath::Vector3 size)
	: Collider(
		pos,
		size,
		SimpleMath::Vector3::Zero,
		Type::Line,
        false
	)
	, crossPoint{}
	, distance{size}
	, normalized{XMVector3Normalize(size)}
{
}

void LineCollider::Clear()
{
}

