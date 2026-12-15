#pragma once

#include "pch.h"
#include "Common/Collider/Collider.h"
#include "Common/Collider/NarrowPhase.h"
#include "Game/GamePlay/GameObject/GameObject.h"

CapsuleCollider::CapsuleCollider()
    : CapsuleCollider(1, 1, SimpleMath::Vector3::Zero, SimpleMath::Vector3::Zero, false)
{
}

CapsuleCollider::CapsuleCollider(float f)
    : CapsuleCollider(f, f, SimpleMath::Vector3::Zero, SimpleMath::Vector3::Zero, false)
{
}

CapsuleCollider::CapsuleCollider(float r, float height, SimpleMath::Vector3 pos, SimpleMath::Vector3 vec, bool isTrigger)
    : Collider(pos, SimpleMath::Vector3{ r, height, r }, vec, Type::Capsule, isTrigger)
    , r{ r }
    , height{ height }
    , halfHeight{ height * 0.5f }
    , axis{ vec }  
{
    axis.Normalize();
    this;
}

void CapsuleCollider::Clear()
{
}

void CapsuleCollider::Draw([[maybe_unused]] XMVECTORF32 color)
{
    SimpleMath::Vector3 start = GetSegmentStart();
    SimpleMath::Vector3 end = GetSegmentEnd();

    const int segments = 16;
    Draw::GetInstance().DrawCapsule(segments, r, start, end, Colors::White);
};

bool CapsuleCollider::IsPointInside(const SimpleMath::Vector3& point) const
{
    SimpleMath::Vector3 start = GetSegmentStart();
    SimpleMath::Vector3 end = GetSegmentEnd();
    SimpleMath::Vector3 d = end - start;
    float lenSq = d.Dot(d);

    float t = 0.0f;
    if (lenSq > 0.0001f)
    {
        t = (point - start).Dot(d) / lenSq;
        t = MathLib::Clamp(t, 0.0f, 1.0f);
    }

    SimpleMath::Vector3 closest = start + t * d;
    return (point - closest).LengthSquared() <= (r * r);
}

void CapsuleCollider::SetDimensions(float radius, float length, SimpleMath::Vector3 direction)
{
    r = radius;
    height = length;
    halfHeight = length * 0.5f;
    axis = direction.LengthSquared() > 0.0001f ? direction : SimpleMath::Vector3::Up;
    axis.Normalize();
    SetSize(SimpleMath::Vector3(radius, length, radius));
    m_isDirty = true;
}

CollisionInfo NarrowPhase::IsColliding(CapsuleCollider& capsuleA, CapsuleCollider& capsuleB)
{
    // それぞれの始点と終点との差ベクトル
    SimpleMath::Vector3 a_d = capsuleA.GetSegmentEnd() - capsuleA.GetSegmentStart();
    SimpleMath::Vector3 b_d = capsuleB.GetSegmentEnd() - capsuleB.GetSegmentStart();
    // Bの始点からAの始点へのベクトル
    SimpleMath::Vector3 r = capsuleA.GetSegmentStart() - capsuleB.GetSegmentStart();

    // それぞれの距離の二乗
    float lengthSqA = a_d.Dot(a_d);
    float lengthSqB = b_d.Dot(b_d);
    // Aの始点をBの線分方向に射影する
    float f = b_d.Dot(r);

    // 誤差対策用の定数
    static constexpr float EPS = 0.001f;

    float s = 0;
    float t = 0;

    // 両方とも距離が誤差対策以下だったら球扱い
    if (lengthSqA <= EPS && lengthSqB <= EPS)
    {
        s = 0;
        t = 0;
    }
    // 対象だけ誤差以下だったら
    else if (lengthSqA <= EPS)
    {
        s = 0;
        t = MathLib::Clamp(f / lengthSqB, 0.0f, 1.0f);
    }
    else
    {
        // Bの始点をAの線分方向に射影する
        float c = a_d.Dot(r);
        if (lengthSqB <= EPS)
        {
            t = 0;
            // ベクトルの向きを変えるため-を掛ける
            s = MathLib::Clamp(-c / lengthSqA, 0.0f, 1.0f);
        }
        else
        {
            // カプセル同士の始点→終点ベクトルの内積を計算
            float d = a_d.Dot(b_d);
            // 最接近点の連立方程式を解くための分母(カプセルが平行だったら0に)
            float denom = lengthSqA * lengthSqB - d * d;
            // 各ベクトルが平行じゃない場合,一時的にSを計算
            if (denom != 0)
            {
                // Aの最近接点の割合を求めクランプする
                // A_D, B_D = 始点から終点までの距離ベクトル
                // B_A = 始点間ベクトル
                // (A・B x B_D・B_A - A_D・B_A * lengthSqB) / (lengthSqA * lengthSqB - Sq(A_D・B_D))
                s = MathLib::Clamp((d * f - c * lengthSqB) / denom, 0.0f, 1.0f);
            }
            else
            {
                s = 0;  // 平行な場合
            }

            // Bの最近接点の割合を求めクランプする
            t = (d * s + f) / lengthSqB;

            // ｔが線分の延長線上だったらｓをもう一度計算
            if (t < 0)
            {
                t = 0;
                s = MathLib::Clamp(-c / lengthSqA, 0.0f, 1.0f);
            }
            else if (t > 1)
            {
                t = 1;
                s = MathLib::Clamp((d - c) / lengthSqA, 0.0f, 1.0f);
            }

        }
    }

    // カプセルの最近接点を計算
    SimpleMath::Vector3 closestA = capsuleA.GetSegmentStart() + s * a_d;
    SimpleMath::Vector3 closestB = capsuleB.GetSegmentStart() + t * b_d;
    // 最近接点同士の距離を計算
    float distance = (closestA - closestB).Length();

    CollisionInfo info{};
    // 最近接点同士の距離が半径の合計以下なら衝突
    info.is = distance <= (capsuleA.GetRadius() + capsuleB.GetRadius());

    if (!info.is) return info;

    // 半径の合計
    float r_sum = capsuleA.GetRadius() + capsuleB.GetRadius();

    // 半径の合計と最近接点の距離
    float penetration = r_sum - distance;
    info.normal = (closestA - closestB);
    info.normal.Normalize();

    info.push = info.normal * penetration;

    return info;
}

CollisionInfo NarrowPhase::IsColliding(CapsuleCollider& capsule, SphereCollider& sphere)
{
    // カプセルの始点終点と球の中心
    SimpleMath::Vector3 segStart = capsule.GetSegmentStart();
    SimpleMath::Vector3 segEnd = capsule.GetSegmentEnd();
    SimpleMath::Vector3 sphereCenter = sphere.GetCenter();

    // カプセルの始点終点の距離ベクトルとその大きさの二乗
    SimpleMath::Vector3 d = segEnd - segStart;
    float lenSq = d.Dot(d);

    static constexpr float EPS = 0.0001f;
    float t = 0.0f;

    // 芯の長さがほぼ0(球扱い)でなければ、射影パラメータtを計算
    if (lenSq > EPS)
    {
        // 球の中心からカプセルの内積を求めて距離の大きさの二乗で割る
        t = (sphereCenter - segStart).Dot(d) / lenSq;
        // 範囲内にクランプ
        t = MathLib::Clamp(t, 0.0f, 1.0f);
    }

    // 球の中心に一番近い、カプセルの芯上の点
    SimpleMath::Vector3 closestPoint = segStart + t * d;
    // 最近接点と球の中心の距離
    float distance = (closestPoint - sphereCenter).Length();

    CollisionInfo info{};
    // カプセルと球の半径の合計よりも距離が小さいか
    info.is = distance <= (capsule.GetRadius() + sphere.GetRadius());

    if (!info.is) return info;

    // 半径の合計からめり込み量を引く
    float r_sum = capsule.GetRadius() + sphere.GetRadius();
    float penetration = r_sum - distance;

    // 球の中心からカプセルの最近接点への単位ベクトル
    info.normal = (closestPoint - sphereCenter) / distance;
    info.push = info.normal * penetration;

    return info;
}

CollisionInfo NarrowPhase::IsColliding(CapsuleCollider& capsule, BoxCollider& box)
{
    // カプセルの始点と終点
    SimpleMath::Vector3 segStart = capsule.GetSegmentStart();
    SimpleMath::Vector3 segEnd = capsule.GetSegmentEnd();

    // ボックスの範囲(最小座標・最大座標)
    SimpleMath::Vector3 boxMin = box.GetPos();               // 角(コーナー)
    SimpleMath::Vector3 boxMax = boxMin + box.GetSize();     // 角 + サイズ

    // カプセルの始点終点ベクトル
    SimpleMath::Vector3 d = segEnd - segStart;
    static constexpr float EPS = 0.0001f;

    // 各要素を分解して配列にする
    const std::array<float, 3> start{ segStart.x, segStart.y, segStart.z };
    const std::array<float, 3> direction{ d.x, d.y, d.z };
    const std::array<float, 3> minimum{ boxMin.x, boxMin.y, boxMin.z };
    const std::array<float, 3> maximum{ boxMax.x, boxMax.y, boxMax.z };

    // 線分と矩形の面が交差している割合
    std::array<double, 8> cuts{ 0.0, 1.0 };
    int cutCount = 2;
    // 各軸でループ
    for (int axis = 0; axis < 3; ++axis)
    {
        // 調べたい軸のカプセルの始点終点距離が０ならつぎへ
        if (direction[axis] == 0.0f) continue;
        // 各軸の最小頂点と最大頂点でループ
        for (float plane : { minimum[axis], maximum[axis] })
        {
            // 矩形の最小地点とカプセルの始点との距離がカプセルの始点終点距離の中にいるか
            const double t = (static_cast<double>(plane) - start[axis]) / direction[axis];
            // あったらカットに交差地点を保存
            if (t > 0.0 && t < 1.0) cuts[cutCount++] = t;
        }
    }
    // 交差地点の割合を小さい順で並びかえ
    std::sort(cuts.begin(), cuts.begin() + cutCount);

    // 最小距離
    double bestDistanceSq = std::numeric_limits<double>::max();
    // 最小割合
    double bestT = 0.0;
    // 与えられた値から最小の距離になるか判別
    auto consider = [&](double t)
    {
        // 距離
        double distanceSq = 0.0;
        // 各軸で調べる
        for (int axis = 0; axis < 3; ++axis)
        {
            // 各軸で矩形と衝突した位置
            const double value = start[axis] + t * direction[axis];
            // 衝突箇所を矩形の最大最小に収める
            const double closest = std::clamp(value,
                static_cast<double>(minimum[axis]), static_cast<double>(maximum[axis]));
            // 衝突地点とクランプしたものの差
            const double diff = value - closest;
            // 距離の二乗
            distanceSq += diff * diff;
        }
        // 小さいほうを記録 
        if (distanceSq < bestDistanceSq)
        {
            bestDistanceSq = distanceSq;
            bestT = t;
        }
    };

    // 区間の数調べる
    for (int i = 0; i + 1 < cutCount; ++i)
    {
        // 現区間の位置、次の位置、間の位置
        // 区間が矩形のどの位置にいるか確認するため中心を計算
        const double lo = cuts[i];
        const double hi = cuts[i + 1];
        const double mid = (lo + hi) * 0.5;

        double quadratic = 0.0;
        double linear = 0.0;
        // 各軸で調べる
        for (int axis = 0; axis < 3; ++axis)
        {
            // 区間の中心の位置
            const double value = start[axis] + mid * direction[axis];
            // 中心がボックス内ならスキップ
            if (value >= minimum[axis] && value <= maximum[axis]) continue;
            // 平面の位置を矩形の端に設定
            const double plane = value < minimum[axis] ? minimum[axis] : maximum[axis];
            // 距離の二乗におけるt^2を加算
            quadratic += static_cast<double>(direction[axis]) * direction[axis];
            // 距離の二乗の式におけるtの係数の半分を加算
            linear += direction[axis] * (static_cast<double>(start[axis]) - plane);
        }
        consider(lo);
        consider(hi);
        // どれかの頂点で矩形外にあったら
        if (quadratic > 0.0) consider(std::clamp(-linear / quadratic, lo, hi));
    }

    // 最小の割合で頂点の位置を計算
    const SimpleMath::Vector3 p = segStart + static_cast<float>(bestT) * d;

    // 最終的なpに対するボックス側の最近接点をもう一度求める
    SimpleMath::Vector3 closestOnBox
    {
        MathLib::Clamp(p.x, boxMin.x, boxMax.x),
        MathLib::Clamp(p.y, boxMin.y, boxMax.y),
        MathLib::Clamp(p.z, boxMin.z, boxMax.z)
    };

    // 頂点の位置と矩形にクランプした後の値との距離とそのベクトル
    SimpleMath::Vector3 delta = p - closestOnBox;
    float distance = delta.Length();

    CollisionInfo info{};
    // 距離が半径以下だったら衝突
    info.is = distance <= capsule.GetRadius();
    if (!info.is) return info;

    // 最近接点が離れていれば、その差から押し戻し方向を求める
    if (distance > EPS)
    {
        float penetration = capsule.GetRadius() - distance;
        info.normal = delta / distance;
        info.push = info.normal * penetration;
    }
    // 芯が内部にあるなど、距離がほぼゼロなら六方向の脱出量を比較する
    else
    {
        // 押し戻し量
        float push = std::numeric_limits<float>::max();
        // 半径
        float radius = capsule.GetRadius();

        // 正の移動量を比較し、最も小さい方向を選ぶ
        auto calcPush = [&](float amount, SimpleMath::Vector3 normal)
        {
            if (amount < push)
            {
                push = amount;
                info.normal = normal;
            }
        };

        // +Y：カプセル最下部をボックス上面まで上げる
        calcPush(boxMax.y - (std::min(segStart.y, segEnd.y) - radius),
            SimpleMath::Vector3::Up);

        // -Y：カプセル最上部をボックス下面まで下げる
        calcPush((std::max(segStart.y, segEnd.y) + radius) - boxMin.y,
            SimpleMath::Vector3::Down);

        // +X
        calcPush(boxMax.x - (std::min(segStart.x, segEnd.x) - radius),
            SimpleMath::Vector3::Right);

        // -X
        calcPush(
            (std::max(segStart.x, segEnd.x) + radius) - boxMin.x,
            SimpleMath::Vector3::Left
        );

        // +Z
        calcPush(boxMax.z - (std::min(segStart.z, segEnd.z) - radius),
            SimpleMath::Vector3(0.0f, 0.0f, 1.0f));

        // -Z
        calcPush((std::max(segStart.z, segEnd.z) + radius) - boxMin.z,
            SimpleMath::Vector3(0.0f, 0.0f, -1.0f));

        info.push = info.normal * push;

    }

    return info;
}




