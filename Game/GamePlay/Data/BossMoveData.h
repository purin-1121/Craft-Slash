#pragma once
#include <string>
#include "Tools/nlohmann/json.hpp"

// 移動プロファイルのデータ
struct BossMoveProfile
{
    float distance = 0.0f;
    float speed = 0.0f;
    float durationSeconds = 0.0f;
    float cooldownSeconds = 0.0f;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    BossMoveProfile, distance, speed, durationSeconds, cooldownSeconds
)

// ボスの移動データ
struct BossMoveData
{
    std::string name;
    BossMoveProfile retreat;    // 後退
	BossMoveProfile strafe;     // 横移動

	// プロファイルを取得する
    const BossMoveProfile* FindProfile(const std::string& profile) const
    {
        if (profile == "retreat")
            return &retreat;
        if (profile == "strafe")
            return &strafe;
        return nullptr;
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    BossMoveData, name, retreat, strafe
)
