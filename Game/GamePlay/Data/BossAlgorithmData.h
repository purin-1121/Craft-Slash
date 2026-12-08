#pragma once

#include <iostream>
#include "Game/GamePlay/Actor/ActorData.h"

#include "Tools/nlohmann/json.hpp"

// 思考に用いる項目
enum class Consideration
{
    // 空腹度
    Hungry,
    // 疲労度
    Fatigue,
    // 脅威
    Threat,
    // プレイヤーとの距離
    Distance,
    // プレイヤーとの角度
    Angle,
    // プレイヤーが攻撃中か
    PlayerIsAttack,
    All,
};

// 行動のルール
struct ActionRule
{
    // 対象の項目
    std::vector<Consideration> targetConsideration;
    // 行動する数値
    int actionScore;
    // 行動ID
    StateID actionID;
};

// 移動する際のルール
struct MoveRule
{
    std::string moveID;
    std::string moveProfile;
    std::string direction;
    float minDistance = 0.0f;
    float maxDistance = 0.0f;
    bool requiresPlayerAttack = false;
    int priority = 0;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    MoveRule, moveID, moveProfile, direction,
    minDistance, maxDistance, requiresPlayerAttack, priority
)

struct BossAlgorithmData
{
    using enum Consideration;

    // ボスの名前
    std::string name = "BossA";  
    // 各項目の評価方法
    std::array<std::string, (int)All> responceCurve;  
    // 各項目の最大最小
    std::array<std::pair<float, float>, (int)All> minMax;
    // 行動マップ
    std::vector<ActionRule> actionMap;  
    // 移動マップ
    std::vector<MoveRule> moveRules;
};

// 代入を簡略化するマクロ
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    BossAlgorithmData, name, responceCurve, minMax, actionMap, moveRules
)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    ActionRule, targetConsideration,actionScore, actionID
)

/// <summary>
/// 項目の数による不公平をなくすための補正値を計算
/// </summary>
/// <param name="size">要素数の数</param>
/// <param name="score">対象のスコア</param>
/// <returns>計算結果</returns>
inline float CompensationFactor(int size, float& score)
{
    if (score <= 0)
        return score;

    // 要素に応じて補正を掛ける割合を計算
    float modFactor = 1.0f - (1.0f / size);
    // 補填値を計算
    float makeUpValue = (1 - score) * modFactor;
    // スコアに補正値を足す
    score += makeUpValue;

    return score;
}

/// <summary>
/// 応答曲線
/// </summary>
/// <param name="pattern">計算パターン</param>
/// <param name="score">対象のスコア</param>
/// <returns></returns>
inline float ResponceCurve(std::string pattern, float& score)
{
    // 線形
    if (pattern == "Linear") return score;
    // 二次曲線
    if (pattern == "Quadratic") return score = MathLib::Pow(score, 2);
    // ロジスティック
    if (pattern == "Logistic") return score = MathLib::Logistic(score);
}

/// <summary>
/// 行動のスコアを計算する関数
/// </summary>
/// <param name="consideration">計算する項目</param>
/// <param name="responceCurve">計算方法</param>
/// <param name="considerations">項目</param>
/// <param name="clamp">項目の最小最大</param>
/// <returns></returns>
inline float CalcActionScore(
    std::vector<Consideration> consideration, 
    std::array<std::string, (int)Consideration::All> responceCurve,
    std::array<float, (int)Consideration::All> considerations,
    std::array<std::pair<float, float>, (int)Consideration::All> clamp
    )
{
    using enum Consideration;

    // 初期スコア
    float score = 1.000000f;

    for (auto& c : consideration)
    {
        // クランプする範囲
        auto minMax = clamp[int(c)];
        // 現在の項目
        auto currentConsideration = considerations[(int)c];
        // 正規化
        float n = (currentConsideration - minMax.first) / (minMax.second - minMax.first);
        n = MathLib::Clamp(n, 0.0f, 1.0f);
        // 応答関数を用いて効用値を計算
        ResponceCurve(responceCurve[(int)c], n);

        // 一項目でも0なら結果は0
        if (n <= 0.0f)
            return 0.0f;

        // 数による不公平を補正
        CompensationFactor(static_cast<int>(consideration.size()), n);
        // スコアに集約
        score *= n;
    }

    return score;
}



