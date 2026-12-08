#pragma once

#include <iostream>

#include "Tools/nlohmann/json.hpp"

struct AnimationAttackData
{
	std::string name = "Sword";              // 攻撃アニメーションの名前
	float attackStartRate = 0.0f;  // 攻撃開始率
	float attackEndRate = 0.0f;	   // 攻撃終了率
};

// 代入を簡略化するマクロ
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    AnimationAttackData, name, attackStartRate, attackEndRate
)
