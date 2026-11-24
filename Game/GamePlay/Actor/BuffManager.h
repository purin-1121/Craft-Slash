#pragma once

#include "BuffData.h"

class Actor;

// バフの状態を管理するマネージャ
class BuffManager
{
public:

	BuffManager(Actor* owner) 
		: m_effective{}
		, m_removeEffect{} 
		, m_owner{owner}
	{};
	~BuffManager() = default;
	void Update(float elapsedTime);
	void Add(StatesEffect effect) { m_effective.push_back(effect); };
	int Calculate(int value, StatesEffectType type) const;

private:

	// ---- バフ ---- //
	// 現在あるバフ
	std::vector<StatesEffect> m_effective;
	// 削除予定のバフ
	std::vector<StatesEffect> m_removeEffect;
	// 計算用ヘルパー
	int CalcHelper(const float& value, ModifireType type, int& base) const;

	// ---- 状態異常 ---- //
	// 現在ある状態異常
	std::vector<AilmentEffect> m_ailments;
	// 削除予定の状態異常
	std::vector<AilmentEffect> m_removeAilments;

	// オーナー
	Actor* m_owner;
};

