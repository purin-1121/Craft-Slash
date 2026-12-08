#pragma once
#include <string>
#include <vector>

#include "Tools/nlohmann/json.hpp"


struct BulletData
{
	// 識別用名前
	std::string name = "none";
	// ID
	int id = 0;
	// モデルのパス
	std::string modelPath = "none";
	// 爆破半径
	float bombRadius = 0.0f;
	// 爆破威力
	float power = 0.0f;
	// 砲弾の半径
	float bulletRadius = 0.0f;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
	BulletData, name, id, modelPath, bombRadius, power, bulletRadius
)