#pragma once

#include "pch.h"
#include "Collider.h"
#include "Game/GamePlay/GameObject/GameObject.h"

const SphereCollider SphereCollider::Zero(0.0f, SimpleMath::Vector3{ 0.0f, 0.0f,0.0f }, SimpleMath::Vector3::Zero);
const SphereCollider SphereCollider::One(1.0f, SimpleMath::Vector3{ 0.0f, 0.0f, 0.0f }, SimpleMath::Vector3::Zero);

const PlaneCollider PlaneCollider::Zero(SimpleMath::Vector3{ 0.0f,0.0f, 0.0f }, SimpleMath::Vector3{ 0.0f, 0.0f, 0.0f }, SimpleMath::Quaternion());
const PlaneCollider PlaneCollider::One(SimpleMath::Vector3{ 0.0f,0.0f, 0.0f }, SimpleMath::Vector3{ 1.0f, 1.0f, 1.0f }, SimpleMath::Quaternion());

const CylinderCollider CylinderCollider::Zero(0.0f, 0.0f, SimpleMath::Vector3::Zero, SimpleMath::Vector3::Up);
const CylinderCollider CylinderCollider::One(1.0f, 1.0f, SimpleMath::Vector3::Zero, SimpleMath::Vector3::Up);


// ---- Collider ---- //

Collider::Collider(const SimpleMath::Vector3& pos, const SimpleMath::Vector3& size, const SimpleMath::Vector3& vec, const Type& type, bool isTrigger)
		: position{pos}
		, size{size}
		, vec{vec}
		, m_type{type}
		, m_isTrigger{isTrigger}
		, m_offset{}
		, m_isDirty{true}
		, m_octreeIndex{100000000}
		, isStatic{}
	{}
void Collider::AddPos(SimpleMath::Vector3 pos)
{ 
    if (pos != SimpleMath::Vector3::Zero)
    {
    	position += pos;
    	m_isDirty = true;
    }
}

void Collider::SetPos(SimpleMath::Vector3 pos)
{ 
    if (position != pos)
    {
        position = pos;
        m_isDirty = true;
    }
}

void Collider::SetSize(SimpleMath::Vector3 s)
{
    if (size != s)
	{
		size = s;
		m_isDirty = true;
	}
}

void Collider::SetRotatetion(SimpleMath::Vector3 v)
{ 
	if (vec != v)
	{
		vec = v; 
		m_isDirty = true;	
	}
}

void Collider::Draw(XMVECTORF32 color)
{
	Draw::GetInstance().DrawBox(
		position,
		position + size,
		color
	);
};

