#include "pch.h"
#include "BuffManager.h"
#include "Actor.h"

void BuffManager::Update(float elapsedTime)
{
	// ---- バフ ---- //

	for (auto& e : m_effective)
	{
		e.duration -= elapsedTime;
		// バフの時間が無くなったら削除候補に入れておく
		if (e.duration < 0 && !e.infinitable)
		{
			m_removeEffect.push_back(e);
		}
	}

	// 削除用データがあったら
	if (!m_removeEffect.empty())
	{
		for (auto& e : m_removeEffect)
		{
			std::remove(m_effective.begin(), m_effective.end(), e);
		}
	}

	// ---- 状態異常 ---- //
	for (auto& e : m_ailments)
	{
		e.duration -= elapsedTime;
		e.currentInterval += elapsedTime;
		// 一定間隔立ったら効果発動
		if (e.interval < e.currentInterval)
		{
			e.currentInterval = 0.0f;
			m_owner->TakeDamage(static_cast<int>(e.value));
		}

		// バフの時間が無くなったら削除候補に入れておく
		if (e.duration < 0 && !e.infinitable)
		{
			m_removeAilments.push_back(e);
		}
	}

	// 削除用データがあったら
	if (!m_removeAilments.empty())
	{
		for (auto& e : m_removeAilments)
		{
			std::remove(m_ailments.begin(), m_ailments.end(), e);
		}
	}
}

int BuffManager::Calculate(int base, StatesEffectType type) const
{
	int value = base;

	if (m_effective.empty())
		value;

	// 加算減算
	for (auto& m : m_effective)
	{
		if (type != m.type)
			continue;

		if (m.modifireType == ModifireType::Add || m.modifireType == ModifireType::Subtract)
			CalcHelper(m.value, m.modifireType, value);
	}

	// 乗算除算
	for (auto& m : m_effective)
	{
		if (type != m.type)
			continue;

		if (m.modifireType == ModifireType::Multiply || m.modifireType == ModifireType::Divide)
			CalcHelper(m.value, m.modifireType, value);
	}

	return value;
}

int BuffManager::CalcHelper(const float& value, ModifireType type, int& base) const
{
	switch (type)
	{
	case ModifireType::Add:
		base = static_cast<int>(static_cast<float>(base) + value);
		break;
	case ModifireType::Subtract:
		base = static_cast<int>(static_cast<float>(base) - value);
		break;
	case ModifireType::Multiply:
		base = static_cast<int>(static_cast<float>(base) * value);
		break;
	case ModifireType::Divide:
		base = static_cast<int>(static_cast<float>(base) / value);
		break;
	default:
		break;
	}

	return static_cast<int>(value);
}
