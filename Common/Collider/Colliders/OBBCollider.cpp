#pragma once

#include "pch.h"
#include "Common/Collider/Collider.h"
#include "Common/Collider/NarrowPhase.h"
#include "Game/GamePlay/GameObject/GameObject.h"

OBBCollider::OBBCollider(SimpleMath::Vector3 pos, SimpleMath::Vector3 size, SimpleMath::Vector3 rotation, bool isTrigger = false)
	: BoxCollider(pos, size, rotation, isTrigger)
{
	m_type = Type::OBB;
}

void OBBCollider::Draw([[maybe_unused]] XMVECTORF32 color)
{
    SimpleMath::Matrix rot = CreateRotMatrix();

    SimpleMath::Vector3 Ax =
        SimpleMath::Vector3::Transform(GetAxisX(), rot) * GetHalfExtents().x;

    SimpleMath::Vector3 Ay =
        SimpleMath::Vector3::Transform(GetAxisY(), rot) * GetHalfExtents().y;

    SimpleMath::Vector3 Az =
        SimpleMath::Vector3::Transform(GetAxisZ(), rot) * GetHalfExtents().z;

    Draw::GetInstance().DrawOBB(
        GetPos(),
        Ax,
        Ay,
        Az,
        Colors::Red
    );

}

CollisionInfo NarrowPhase::IsColliding(OBBCollider& obbA, OBBCollider& obbB)
{
    // OBBの中心間ベクトル
    SimpleMath::Vector3 interval = obbA.GetPos() - obbB.GetPos();

    // 回転行列
    SimpleMath::Matrix rotA = obbA.CreateRotMatrix();
    SimpleMath::Matrix rotB = obbB.CreateRotMatrix();

    // OBBの各ローカル軸をワールド空間へ変換
    SimpleMath::Vector3 NAx = SimpleMath::Vector3::Transform(obbA.GetAxisX(), rotA);
    SimpleMath::Vector3 NAy = SimpleMath::Vector3::Transform(obbA.GetAxisY(), rotA);
    SimpleMath::Vector3 NAz = SimpleMath::Vector3::Transform(obbA.GetAxisZ(), rotA);
    SimpleMath::Vector3 NBx = SimpleMath::Vector3::Transform(obbB.GetAxisX(), rotB);
    SimpleMath::Vector3 NBy = SimpleMath::Vector3::Transform(obbB.GetAxisY(), rotB);
    SimpleMath::Vector3 NBz = SimpleMath::Vector3::Transform(obbB.GetAxisZ(), rotB);

    // 各軸方向の半径ベクトル
    SimpleMath::Vector3 Ax = NAx * obbA.GetHalfExtents().x;
    SimpleMath::Vector3 Ay = NAy * obbA.GetHalfExtents().y;
    SimpleMath::Vector3 Az = NAz * obbA.GetHalfExtents().z;
    SimpleMath::Vector3 Bx = NBx * obbB.GetHalfExtents().x;
    SimpleMath::Vector3 By = NBy * obbB.GetHalfExtents().y;
    SimpleMath::Vector3 Bz = NBz * obbB.GetHalfExtents().z;

    // 最小めり込み量と、そのときの軸
    SimpleMath::Vector3 bestAxis{};
    float minPenetration = FLT_MAX;

    // めり込み量を更新するラムダ
    auto judge =
        [&minPenetration, &bestAxis]
        (float penetration, SimpleMath::Vector3 axis)
        {
            if (penetration < minPenetration)
            {
                minPenetration = penetration;
                bestAxis = axis;
            }
        };

    CollisionInfo info{};
    info.is = false;

    // 通常のSAT軸を判定
    auto judgeAxis =
        [&](SimpleMath::Vector3 axis,
            float rA,
            float rB)
        {
            float distance =  std::abs(interval.Dot(axis));

            // 分離している
            if (distance > rA + rB)
                return false;

            // めり込み量
            judge(rA + rB - distance,axis);

            return true;
        };

    // ======================================
    // Cross軸用の判定
    // ======================================
    constexpr float EPSILON = 1e-6f;

    auto judgeCrossAxis =
        [&](SimpleMath::Vector3 axis,
            SimpleMath::Vector3 a0,
            SimpleMath::Vector3 a1,
            SimpleMath::Vector3 b0,
            SimpleMath::Vector3 b1)
        {
            // Cross軸がほぼゼロなら無視
            float lengthSq = axis.LengthSquared();

            if (lengthSq < EPSILON)
            {
                return true;
            }

            // Cross軸を正規化
            axis /= std::sqrt(lengthSq);

            // A側の射影半径
            float rA = MathLib::LenSegOnSeparateAxis(&axis,&a0,&a1);

            // B側の射影半径
            float rB = MathLib::LenSegOnSeparateAxis(&axis,&b0,&b1);

            // 中心間距離を軸へ射影
            float distance = std::abs(interval.Dot(axis));

            // 分離していたら衝突していない
            if (distance > rA + rB)
                return false;

            // めり込み量を保存
            judge(rA + rB - distance,axis);

            return true;
        };

    // AのX軸
    if (!judgeAxis(NAx,obbA.GetHalfExtents().x,MathLib::LenSegOnSeparateAxis(&NAx,&Bx,&By,&Bz)))
        return info;

    // AのY軸
    if (!judgeAxis(NAy,obbA.GetHalfExtents().y,MathLib::LenSegOnSeparateAxis(&NAy,&Bx,&By,&Bz)))
        return info;
    
    // AのZ軸
    if (!judgeAxis(NAz,obbA.GetHalfExtents().z,MathLib::LenSegOnSeparateAxis(&NAz,&Bx,&By,&Bz)))
        return info;

    // BのX軸
    if (!judgeAxis(NBx,MathLib::LenSegOnSeparateAxis(&NBx,&Ax,&Ay,&Az),obbB.GetHalfExtents().x))
        return info;

    // BのY軸
    if (!judgeAxis(NBy,MathLib::LenSegOnSeparateAxis(&NBy, &Ax, &Ay, &Az), obbB.GetHalfExtents().y))
        return info;

    // BのZ軸
    if (!judgeAxis(NBz,MathLib::LenSegOnSeparateAxis(&NBz,&Ax,&Ay,&Az),obbB.GetHalfExtents().z))
        return info;

    // Ax × Bx
    SimpleMath::Vector3 cross{};
    cross.Cross(NAx, NBx);
    if (!judgeCrossAxis(cross,Ay, Az,By, Bz))
        return info;

    // Ax × By
    cross.Cross(NAx, NBy);
    if (!judgeCrossAxis(cross,Ay, Az,Bx, Bz))
        return info;

    // Ax × Bz
    cross.Cross(NAx, NBz);
    if (!judgeCrossAxis(cross,Ay, Az,Bx, By))
        return info;

    // Ay × Bx
    cross.Cross(NAy, NBx);
    if (!judgeCrossAxis(cross,Ax, Az,By, Bz))
        return info;

    // Ay × By
    cross.Cross(NAy, NBy);
    if (!judgeCrossAxis(cross,Ax, Az,Bx, Bz))
        return info;

    // Ay × Bz
    cross.Cross(NAy, NBz);
    if (!judgeCrossAxis(cross,Ax, Az,Bx, By))
        return info;

    // Az × Bx
    cross.Cross(NAz, NBx);
    if (!judgeCrossAxis(cross,Ax, Ay,By, Bz))
        return info;
    
    // Az × By
    cross.Cross(NAz, NBy);
    if (!judgeCrossAxis(cross,Ax, Ay,Bx, Bz))
        return info;

    // ⑮ Az × Bz
    cross.Cross(NAz, NBz);
    if (!judgeCrossAxis(cross,Ax, Ay,Bx, By))
        return info;

    info.is = true;

    // 法線の向きを B → A に統一
    info.normal = bestAxis;
    if (info.normal.Dot(interval) < 0.0f)
        info.normal = -info.normal;

    // 押し戻し量
    info.push = info.normal * minPenetration;

    return info;
}

CollisionInfo NarrowPhase::IsColliding(OBBCollider& obb, BoxCollider& box)
{
    // 中心間ベクトル
    // B(AABB) → A(OBB)
    SimpleMath::Vector3 interval = obb.GetPos() - box.GetCenter();

    // OBBの回転行列
    SimpleMath::Matrix rot = obb.CreateRotMatrix();

    // OBBのワールド軸
    SimpleMath::Vector3 NAx = SimpleMath::Vector3::Transform(obb.GetAxisX(), rot);
    SimpleMath::Vector3 NAy = SimpleMath::Vector3::Transform(obb.GetAxisY(), rot);
    SimpleMath::Vector3 NAz = SimpleMath::Vector3::Transform(obb.GetAxisZ(), rot);

    // OBBの半径ベクトル
    SimpleMath::Vector3 Ax = NAx * obb.GetHalfExtents().x;
    SimpleMath::Vector3 Ay = NAy * obb.GetHalfExtents().y;
    SimpleMath::Vector3 Az = NAz * obb.GetHalfExtents().z;

    // AABBの半サイズ
    SimpleMath::Vector3 boxHalf = box.GetSize() / 2.0f;

    // AABBの半径ベクトル
    SimpleMath::Vector3 Bx(1.0f, 0.0f, 0.0f);
    SimpleMath::Vector3 By(0.0f, 1.0f, 0.0f);
    SimpleMath::Vector3 Bz(0.0f, 0.0f, 1.0f);

    // AABBの正規化された軸
    SimpleMath::Vector3 NBx(1.0f, 0.0f, 0.0f);
    SimpleMath::Vector3 NBy(0.0f, 1.0f, 0.0f);
    SimpleMath::Vector3 NBz(0.0f, 0.0f, 1.0f);

    // 最小めり込み量
    float minPenetration = FLT_MAX;
    SimpleMath::Vector3 bestAxis{};

    // めり込み量と押し出し方向を更新
    auto judge = [&](float penetration, SimpleMath::Vector3 axis)
        {
            if (penetration < minPenetration)
            {
                minPenetration = penetration;
                bestAxis = axis;
            }
        };

    CollisionInfo info{};
    info.is = false;

    // 通常のSAT軸
    auto judgeAxis = [&](SimpleMath::Vector3 axis, float rA, float rB)
        {
            float centerDistance = interval.Dot(axis);
            float distance = std::abs(centerDistance);

            // 分離している
            if (distance > rA + rB)
                return false;

            // この軸方向で分離するために必要な最小移動量
            float penetration = rA + rB - distance;

            // AをBから離す方向にする
            //
            // centerDistance > 0
            // → Aはaxis方向にある
            //
            // centerDistance < 0
            // → Aは-axis方向にある
            //
            // centerDistance == 0
            // → 中心が完全一致しているため、
            //    この軸の向きをそのまま使用する
            if (centerDistance < 0.0f)
                axis = -axis;

            judge(penetration, axis);
            return true;
        };

    // Cross軸
    constexpr float EPSILON = 1e-6f;

    auto judgeCrossAxis = [&](SimpleMath::Vector3 axis, SimpleMath::Vector3 a0, SimpleMath::Vector3 a1, SimpleMath::Vector3 b0, SimpleMath::Vector3 b1)
        {
            // Cross軸がほぼゼロなら、この軸は不要
            float lengthSq = axis.LengthSquared();

            if (lengthSq < EPSILON)
                return true;

            // Cross軸を正規化
            axis /= std::sqrt(lengthSq);

            // OBB側の射影半径
            float rA = MathLib::LenSegOnSeparateAxis(&axis, &a0, &a1);

            // AABB側の射影半径
            float rB = MathLib::LenSegOnSeparateAxis(&axis, &b0, &b1);

            float centerDistance = interval.Dot(axis);
            float distance = std::abs(centerDistance);

            // 分離している
            if (distance > rA + rB)
                return false;

            // この軸方向で分離するために必要な最小移動量
            float penetration = rA + rB - distance;

            // AをBから離す方向にする
            if (centerDistance < 0.0f)
                axis = -axis;

            judge(penetration, axis);
            return true;
        };

    // OBB X軸
    if (!judgeAxis(NAx, obb.GetHalfExtents().x, MathLib::LenSegOnSeparateAxis(&NAx, &Bx, &By, &Bz)))
        return info;

    // OBB Y軸
    if (!judgeAxis(NAy, obb.GetHalfExtents().y, MathLib::LenSegOnSeparateAxis(&NAy, &Bx, &By, &Bz)))
        return info;

    // OBB Z軸
    if (!judgeAxis(NAz, obb.GetHalfExtents().z, MathLib::LenSegOnSeparateAxis(&NAz, &Bx, &By, &Bz)))
        return info;

    // AABB X軸
    if (!judgeAxis(NBx, MathLib::LenSegOnSeparateAxis(&NBx, &Ax, &Ay, &Az), boxHalf.x))
        return info;

    // AABB Y軸
    if (!judgeAxis(NBy, MathLib::LenSegOnSeparateAxis(&NBy, &Ax, &Ay, &Az), boxHalf.y))
        return info;

    // AABB Z軸
    if (!judgeAxis(NBz, MathLib::LenSegOnSeparateAxis(&NBz, &Ax, &Ay, &Az), boxHalf.z))
        return info;

    SimpleMath::Vector3 cross{};

    // Ax × Bx
    cross.Cross(NAx, NBx);
    if (!judgeCrossAxis(cross, Ay, Az, By, Bz))
        return info;

    // Ax × By
    cross.Cross(NAx, NBy);
    if (!judgeCrossAxis(cross, Ay, Az, Bx, Bz))
        return info;

    // Ax × Bz
    cross.Cross(NAx, NBz);
    if (!judgeCrossAxis(cross, Ay, Az, Bx, By))
        return info;

    // Ay × Bx
    cross.Cross(NAy, NBx);
    if (!judgeCrossAxis(cross, Ax, Az, By, Bz))
        return info;

    // Ay × By
    cross.Cross(NAy, NBy);
    if (!judgeCrossAxis(cross, Ax, Az, Bx, Bz))
        return info;

    // Ay × Bz
    cross.Cross(NAy, NBz);
    if (!judgeCrossAxis(cross, Ax, Az, Bx, By))
        return info;

    // Az × Bx
    cross.Cross(NAz, NBx);
    if (!judgeCrossAxis(cross, Ax, Ay, By, Bz))
        return info;

    // Az × By
    cross.Cross(NAz, NBy);
    if (!judgeCrossAxis(cross, Ax, Ay, Bx, Bz))
        return info;

    // Az × Bz
    cross.Cross(NAz, NBz);
    if (!judgeCrossAxis(cross, Ax, Ay, Bx, By))
        return info;

    // 15軸すべてで分離しなかった
    info.is = true;

    // SATで求めた最小押し出し方向
    info.normal = bestAxis;

    // 押し戻し量
    info.push = info.normal * minPenetration;

    OutputDebugStringA(
        ("interval = " +
            std::to_string(interval.x) + ", " +
            std::to_string(interval.y) + ", " +
            std::to_string(interval.z) + "\n" +
            "normal = " +
            std::to_string(info.normal.x) + ", " +
            std::to_string(info.normal.y) + ", " +
            std::to_string(info.normal.z) + "\n" +
            "penetration = " +
            std::to_string(minPenetration) + "\n").c_str()
    );

    return info;
}

CollisionInfo NarrowPhase::IsColliding(OBBCollider& obb, SphereCollider& sphere)
{
    using namespace DirectX::SimpleMath;

    // ボックスと球の中心
    Vector3 centerBox = obb.GetCenter() + obb.GetPosOffset();
    Vector3 centerSphere = sphere.GetCenter() + sphere.GetPosOffset();
    // ボックスと円の半径
    Vector3 half = obb.GetSize() / 2;
    float   radius = sphere.GetRadius();

    // OBB のローカル軸(列ベクトル。行/列の並びは環境に合わせる)
    auto euler = obb.GetRotation();
    Matrix rot = Matrix::CreateFromYawPitchRoll(euler.y, euler.x, euler.z);
    Vector3 axis[3] = { rot.Right(), rot.Up(), rot.Forward() };

    // 球の中心をボックスのローカル空間へ
    Vector3 d = centerSphere - centerBox;
    Vector3 local = { d.Dot(axis[0]), d.Dot(axis[1]), d.Dot(axis[2]) };

    // ローカル空間で最近接点
    Vector3 nearLocal =
    {
        MathLib::Clamp(local.x, -half.x, half.x),
        MathLib::Clamp(local.y, -half.y, half.y),
        MathLib::Clamp(local.z, -half.z, half.z)
    };

    Vector3 diffLocal = local - nearLocal;
    float distSq = diffLocal.LengthSquared();

    CollisionInfo info{};
    info.is = distSq <= radius * radius;
    if (!info.is) return info;

    Vector3 normalLocal;
    float penetration;

    if (distSq > 0.0001f * 0.0001f)
    {
        // 球の中心がボックスの外側
        float dist = std::sqrt(distSq);
        normalLocal = diffLocal / dist;
        penetration = radius - dist;
    }
    else
    {
        // 球の中心がボックスの内側:最も浅い面から押し出す
        float dx = half.x - std::abs(local.x);
        float dy = half.y - std::abs(local.y);
        float dz = half.z - std::abs(local.z);

        if (dx <= dy && dx <= dz)
        {
            normalLocal = { local.x >= 0 ? 1.0f : -1.0f, 0, 0 };
            penetration = dx + radius;
        }
        else if (dy <= dz)
        {
            normalLocal = { 0, local.y >= 0 ? 1.0f : -1.0f, 0 };
            penetration = dy + radius;
        }
        else
        {
            normalLocal = { 0, 0, local.z >= 0 ? 1.0f : -1.0f };
            penetration = dz + radius;
        }
    }

    // ワールドへ戻す(ボックス→球の向き)
    Vector3 normal = axis[0] * normalLocal.x
        + axis[1] * normalLocal.y
        + axis[2] * normalLocal.z;

    info.normal = normal;
    info.push = normal * penetration;   // 球を押し出すベクトル
    return info;
}

CollisionInfo NarrowPhase::IsColliding(OBBCollider& obb, CylinderCollider& cylinder)
{
    using namespace DirectX::SimpleMath;
    static constexpr float EPS = 0.0001f;

    // ---------- 円柱 ----------
    Vector3 bottom = cylinder.GetBottom();
    Vector3 top = cylinder.GetTop();
    Vector3 cylCenter = (bottom + top) * 0.5f;
    Vector3 cylAxis = top - bottom;
    float height = cylAxis.Length();
    if (height > EPS) cylAxis /= height; else cylAxis = Vector3::UnitY;
    float halfH = height * 0.5f;
    float R = cylinder.GetRadius();

    // ---------- OBB ----------
    Vector3 boxCenter = obb.GetCenter() + obb.GetPosOffset();
    Vector3 half = obb.GetSize() * 0.5f;

    Vector3 euler = obb.GetRotation();   // ラジアン前提(度ならここで変換)
    Matrix rot = Matrix::CreateFromYawPitchRoll(euler.y, euler.x, euler.z);
    Vector3 boxAxis[3] =
    {
        Vector3::TransformNormal(Vector3::UnitX, rot),
        Vector3::TransformNormal(Vector3::UnitY, rot),
        Vector3::TransformNormal(Vector3::UnitZ, rot),
    };

    auto toLocal = [&](const Vector3& w)
        {
            Vector3 v = w - boxCenter;
            return Vector3(v.Dot(boxAxis[0]), v.Dot(boxAxis[1]), v.Dot(boxAxis[2]));
        };
    auto clampBox = [&](const Vector3& v)
        {
            return Vector3(MathLib::Clamp(v.x, -half.x, half.x),
                MathLib::Clamp(v.y, -half.y, half.y),
                MathLib::Clamp(v.z, -half.z, half.z));
        };

    // ---------- 縁用の軸:軸線分とOBBの最近接点(ボックスのローカル空間で反復) ----------
    Vector3 bL = toLocal(bottom);
    Vector3 tL = toLocal(top);
    Vector3 dL = tL - bL;
    float lenSq = dL.Dot(dL);

    Vector3 pL = bL;
    for (int i = 0; i < 8; ++i)
    {
        Vector3 qL = clampBox(pL);
        float t = (lenSq > EPS) ? MathLib::Clamp((qL - bL).Dot(dL) / lenSq, 0.0f, 1.0f) : 0.0f;
        pL = bL + t * dL;
    }
    Vector3 qL = clampBox(pL);
    Vector3 rl = qL - pL;
    // ローカル → ワールドの向きへ
    Vector3 rimAxis = boxAxis[0] * rl.x + boxAxis[1] * rl.y + boxAxis[2] * rl.z;

    // ---------- 候補軸 ----------
    Vector3 axes[8];
    int count = 0;
    for (int i = 0; i < 3; ++i) axes[count++] = boxAxis[i];
    axes[count++] = cylAxis;
    for (int i = 0; i < 3; ++i) axes[count++] = cylAxis.Cross(boxAxis[i]);
    if (rimAxis.LengthSquared() > EPS * EPS) axes[count++] = rimAxis;

    // ---------- SAT ----------
    CollisionInfo info{};
    float minOverlap = FLT_MAX;
    Vector3 minAxis = Vector3::UnitY;

    for (int i = 0; i < count; ++i)
    {
        float l2 = axes[i].LengthSquared();
        if (l2 < 1e-6f) continue;                  // 平行で潰れた軸は飛ばす
        Vector3 n = axes[i] / std::sqrt(l2);

        // 円柱を n に射影した半径
        float ca = cylAxis.Dot(n);
        float rCyl = halfH * std::abs(ca) + R * std::sqrt(std::max(0.0f, 1.0f - ca * ca));

        // OBB を n に射影した半径
        float rBox = half.x * std::abs(boxAxis[0].Dot(n))
            + half.y * std::abs(boxAxis[1].Dot(n))
            + half.z * std::abs(boxAxis[2].Dot(n));

        float dist = (cylCenter - boxCenter).Dot(n);
        float overlap = rCyl + rBox - std::abs(dist);

        if (overlap < 0.0f) return info;           // 分離軸あり → 非衝突

        if (overlap < minOverlap)
        {
            minOverlap = overlap;
            minAxis = (dist >= 0.0f) ? n : -n;     // ボックス→円柱の向き
        }
    }

    info.is = true;
    info.normal = minAxis;
    info.push = minAxis * minOverlap;              // 円柱を押し出す量
    return info;
}



