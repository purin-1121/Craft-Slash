//====================================================//
// ファイル名   : Draw.h
// 作成者       : 高安瑞貴
//
// 概要 : 描画制御用シングルトンクラス
//====================================================//

#pragma once

//====================================================//
// インクルードファイル
//====================================================//
#include <memory>
#include <algorithm>
#include <functional>
#include <utility>
#include "Lib/Easing.h"

#include "Lib/Camera.h"

//====================================================//
// 宣言
//====================================================//

enum class CameraEffect
{
    Zoom,
    SlideIn,
    Shake,
    Reset,
};

class CameraManager
{

public:

    void Update(float elapsedTime, [[maybe_unused]]const GameContext& gameContext);

    // エフェクト開始
    template<CameraEffect effect, class ...Args>
    void StartEffect(Args&&... args);
    // エフェクト更新
    void UpdateEffect(float elapsedTime);
    // エフェクト実行中か
    bool Effecting() { return m_currentEffect != nullptr; }
    // カメラ設定
    void SetTarget(Camera* camera) { m_currentEffect = nullptr; m_targetCamera = camera; }
    // カメラのターゲットを設定
    void SetCameraTargetPos(SimpleMath::Vector3 pos) { m_targetCamera->SetChasePos(pos, Camera::ChasePatern::Object); }

public:
    static CameraManager& GetInstance()
    {
        static CameraManager instance;
        return instance;
    }

    CameraManager(const CameraManager&) = delete;
    CameraManager& operator=(const CameraManager&) = delete;

private:
    CameraManager() = default;
    ~CameraManager() = default;

    // 進行中のエフェクト
    std::function<bool(float)> m_currentEffect = nullptr;
    // 現在進行中のエフェクトの巻き戻し関数
    std::function<bool(float)> m_resetEffect = nullptr;
    // 制御するカメラ
    Camera* m_targetCamera = nullptr;
    // エフェクト直前の位置と回転
    SimpleMath::Vector3 m_oldPosition = SimpleMath::Vector3::Zero;
    SimpleMath::Quaternion m_oldRotation = SimpleMath::Quaternion::Identity;
    // エフェクトの開始位置と開始回転量
    SimpleMath::Vector3 m_startPosition = SimpleMath::Vector3::Zero;
    SimpleMath::Quaternion m_startRotation = SimpleMath::Quaternion::Identity;
    // エフェクト前のカメラのターゲット
    SimpleMath::Vector3* m_oldTarget = nullptr;

private:

    // ---- エフェクトの下準備 ---- //

    void StartZoom(float mult, float time)
    {
        if (m_targetCamera == nullptr || time <= 0.0f)
            return;

        const float startScale = m_targetCamera->GetDistanceScale();
        const float endScale = std::max(0.05f, startScale * (1.0f - mult));

        m_currentEffect =
        [this, startScale, endScale, time, current = 0.0f](float elapsedTime) mutable -> bool
        {
            if (!m_targetCamera)
                return true;
            current = std::min(current + elapsedTime, time);
            Zoom(startScale, endScale, time, current);
            return current >= time;
        };

        m_resetEffect = 
            [this, startScale, endScale, time, current = 0.0f](float elapsedTime) mutable -> bool
        {
            if (!m_targetCamera)
                return true;
            current = std::min(current + elapsedTime, time);
            Zoom(endScale, startScale, time, current);
            return current >= time;
        };
    }

    void StartShake(int count, float dis, float interval)
    {
        if (m_targetCamera == nullptr || count <= 0)
            return;

        m_targetCamera->SetMove(true);

        m_currentEffect =
            [this,count, dis, interval, oldPos = SimpleMath::Vector3::Zero, 
            targetPos = SimpleMath::Vector3::Zero, currentCount = 0, currentTime = interval](float elapsedTime) mutable -> bool
        {
            if (m_targetCamera == nullptr)
                return true;

            currentTime += elapsedTime;
            Shake(oldPos, targetPos, currentCount, dis, interval, currentTime);

            bool finished = count <= currentCount;
            return finished;
        };
    }

    void StartSlideIn(const SimpleMath::Vector3& pos, const SimpleMath::Quaternion& qua, float time)
    {
        // カメラがないか時間がマイナス域だったら
        if (m_targetCamera == nullptr || time <= 0.0f)
            return;

        // エフェクトの設定
        // mutableで変数をメモリに保存
        m_currentEffect =
        [this, time, targetPos = pos, targetRot = qua,current = 0.0f](float elapsedTime) mutable -> bool
        {
            if (!m_targetCamera)
                return true;
            current = std::min(current + elapsedTime, time);
            SlideIn(targetPos, targetRot, time, current);

            return current >= time;
        };

        // 演出開始前の位置・回転を保存
        const auto originalPos = m_targetCamera->GetEye(); // 位置取得の関数名は実装に合わせる
        const auto originalRot = m_targetCamera->GetRotation();

        m_resetEffect =
            [this, time,
             targetPos = originalPos,
             targetRot = originalRot,
             current = 0.0f](float elapsedTime) mutable -> bool
            {
                if (!m_targetCamera)
                    return true;

                current = std::min(current + elapsedTime, time);
                SlideIn(targetPos, targetRot, time, current);
                bool end = current >= time;

                if(end)
                    m_targetCamera->SetMove(true);

                return end;
            };
    }

    void StartReset()
    {
        if (!m_resetEffect)
            return;

        m_currentEffect = std::move(m_resetEffect);
        m_resetEffect = nullptr;
    }

    // ---- エフェクトの実行 ---- //
    void Zoom(float startScale, float endScale, float time, float current)
    {
        const float t = Easing::Out::Quad(current, time);
        m_targetCamera->SetDistanceScale(startScale + (endScale - startScale) * t);
    }

    void SlideIn(SimpleMath::Vector3 pos,SimpleMath::Quaternion qua,float time, float current)
    {
        // 時間の割合
        float t = Easing::Out::Quad(current, time);

        // 位置とクオータニオンを補間
        auto position = SimpleMath::Vector3::Lerp(m_oldPosition, pos, t);
        auto rotation = SimpleMath::Quaternion::Slerp(m_oldRotation, qua, t);

        // エフェクト用の関数で位置とクオータニオンを適応
        m_targetCamera->SetEffectPose(position, rotation);
    }

    void Shake(SimpleMath::Vector3& pos, SimpleMath::Vector3& target, int& count, float dis, float interval, float& current)
    {
        // 揺れのオフセットを保持する
        auto offset = SimpleMath::Vector3::Lerp(
            pos, target, std::clamp(current / interval, 0.0f, 1.0f));

        // 通常更新で求めた、そのフレームの位置・回転に加える
        const auto basePos = m_targetCamera->GetEye();
        const auto baseRot = m_targetCamera->GetRotation();

        m_targetCamera->SetEffectPose(basePos + offset, baseRot);

        // 一定間隔経過
        if(interval < current)
        {
            // 各方向に動かす角度
            float randSin = Random::Value();
            float randCos = 1 - randSin;
            // カメラの水平角度
            float angle = m_targetCamera->GetAngleY();
            // 動かす距離を計算
            SimpleMath::Vector3 vec{ dis * sin(randSin) * sin(angle), dis * cos(randCos), dis * sin(randSin) * cos(angle) };
            // 適応
            auto w = target;
            target = vec;
            pos = w;
            // 回数加算
            count++;
            // インターバルリセット
            current = 0.0f;
        }
    }
};

template<CameraEffect Effect, class ...Args>
inline void CameraManager::StartEffect(Args && ...args)
{
    if (!m_targetCamera)
        return;

    m_targetCamera->SetMove(false);
    m_oldPosition = m_targetCamera->GetEye();
    m_oldRotation = m_targetCamera->GetRotation();

    if constexpr (Effect == CameraEffect::Zoom)
    {
        StartZoom(std::forward<Args>(args)...);
    }
    else if constexpr (Effect == CameraEffect::SlideIn)
    {
        StartSlideIn(std::forward<Args>(args)...);
    }
    else if constexpr (Effect == CameraEffect::Shake)
    {
        StartShake(std::forward<Args>(args)...);
    }
    else if constexpr (Effect == CameraEffect::Reset)
    {
        StartReset(std::forward<Args>(args)...);
    }

}
