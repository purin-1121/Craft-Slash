#pragma once

#include "pch.h"
#include "Common/Collider/Collider.h"
#include "Common/Collider/NarrowPhase.h"
#include "Game/GamePlay/GameObject/GameObject.h"

CompoundCollider::CompoundCollider(IColliderPartProvider* owner, SimpleMath::Vector3 pos, SimpleMath::Vector3 size, bool isTrigger = false)
	: BoxCollider(pos, size, true, isTrigger)
	, m_colliderPartOwner{owner}
{
	m_type = Type::Compound;
}

void CompoundCollider::Draw(XMVECTORF32 color)
{
    BoxCollider::Draw(color);

    for (int i = 0; i < m_colliderPartOwner->GetColliderPartCount(); i++)
    {
        m_colliderPartOwner->GetColliderPart(i)->Draw();
    }
}

