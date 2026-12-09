#pragma once

#include "pch.h"
#include "CollisionManager.h"
#include "CollisionResolver.h"
#include "CollisionMatrix.h"
#include "NarrowPhase.h"
#include "Common/Model/Animator.h"
#include "Game/GamePlay/GameObject/GameObject.h"
#include <tchar.h>

CollisionManager* CollisionManager::m_collsionManager = nullptr;

void CollisionManager::ColliderCheck()
{
    m_checkedPairs.clear();

    // このループでUpdateしたオーナーオブジェクト
    std::vector<GameObject*> owners{};

    // コライダーの更新と八分木の更新
    for (auto& c : m_colliders)
    {
        // 更新済みリストに登録されているか
        auto it = std::find(owners.begin(), owners.end(), c->m_owner);
        // 登録されていない場合のみ更新
        if (it == owners.end())
        {
            c->m_owner->UpdateCollider();
            owners.push_back(c->m_owner);
        }

        // コライダーが更新されていたら八分木に再登録する
        if (c->IsDirty())
        {
            m_octree->Update(c);
        }
    }

    // ツリー取得
    auto& tree = m_octree->GetTree();
    // 親ノード内のオブジェクト
    std::vector<OctreeObject> list{};

    for (uint16_t index = 0; index < tree.size(); ++index)
    {
        // ルートがなかったらスキップ
        if (tree[index] == nullptr)
            continue;

        auto& objects = tree[index]->objects;

        //---------------------------------------------
        // 同じNode内のオブジェクト同士
        //---------------------------------------------
        for (int i = 0; i < objects.size(); ++i)
        {

            if (!objects[i].col->GetEnable())
                continue;

            for (int j = i + 1; j < objects.size(); ++j)
                CollisionHelper(objects[i].col,objects[j].col);
        }

        //---------------------------------------------
        // 候補リストと
        //---------------------------------------------
        // 祖先ノードのオブジェクトと
        for (int anc = index; anc != 0; )
        {
            anc = (anc - 1) / 8;
            if (!tree[anc]) continue;

            for (auto& o : objects)
            {
                if (!o.col->GetEnable()) continue;
                for (auto& p : tree[anc]->objects)
                    CollisionHelper(o.col, p.col);
            }
        }
    }

    // トリガー抜けの処理
    for (auto& pair : m_prevPairs)
    {
        if (!m_nowPairs.contains(pair))
        {
            pair.a->m_owner->OnTriggerExit(pair.a, pair.b, pair.b->m_owner);
            pair.b->m_owner->OnTriggerExit(pair.b, pair.a, pair.a->m_owner);
        }
    }

    m_prevPairs = std::move(m_nowPairs);
    m_nowPairs.clear();
}

void CollisionManager::CreateCapsuleColliderFromModelBones(
    Animator& animator,
    std::vector<BoneColliderBinding>& colliders, 
    const float& modelScale,
    const ColliderTag& tag,
    const ColliderLayer& layer
)
{
    // モデルを取得
    const auto* model = animator.GetModel();
    if (!model)
        return;

    // ボスモデルのボーン階層を取得
    const auto* scene = model->GetSkeletonScene();
    if (!scene || !scene->mRootNode)
        return;
    struct BoneSegment
    {
        std::string endBone;
        SimpleMath::Vector3 start;
        SimpleMath::Vector3 line;
        float radius = -1.0f; // まだ頂点が割り当てられていない
    };

    // 始点と終点、そこの間の距離ベクトル保存するマップ
    std::unordered_map<std::string, std::vector<BoneSegment>> segmentMap;

    std::unordered_set<std::string_view> processedBones;
    for (const auto& mesh : model->GetSkinMeshes())
    {
        for (const auto& childBone : mesh.bones)
        {
            // 同じボーンが複数のメッシュにあっても、線分は一度だけ作る
            if (!processedBones.insert(childBone.name).second)
                continue;

            // ボーン名から、骨格の階層にあるノードを探す
            const aiNode* child = scene->mRootNode->FindNode(aiString(childBone.name.c_str()));

            if (!child || !child->mParent)
                continue;

            // 実際につながっている親と子の名前を取得
            const char* parentName = child->mParent->mName.C_Str();
            const char* childName = child->mName.C_Str();

            // 各ボーンの行列を取得
            aiMatrix4x4 currentTransform{};
            aiMatrix4x4 nextTransform{};
            // 両方の骨の姿勢が取れた組だけ使う
            if (!animator.GetModelSpaceTransform(parentName, currentTransform) ||
                !animator.GetModelSpaceTransform(childName, nextTransform))
            {
                continue;
            }

            // 各ボーンの位置座標を取得(取得した行列から平行移動行列を取得)
            SimpleMath::Vector3 curretPos = { currentTransform.a4, currentTransform.b4, currentTransform.c4 };
            SimpleMath::Vector3 nextPos = { nextTransform.a4, nextTransform.b4, nextTransform.c4 };
            // 距離ベクトルを計算
            auto axis = nextPos - curretPos;
        
            // 骨格をたどるループで登録する
            segmentMap[parentName].push_back({childName, curretPos, axis});
        }
    }


    // 各頂点がどのボーンとの頂点がおおきいか取得
    std::vector<aiMatrix4x4> boneMatrices;
    for (const auto& mesh : model->GetSkinMeshes())
    {
        animator.GetSkinningMatrices(mesh, boneMatrices);
        for (const auto& vertex : mesh.vertices)
        {
            // ボーンの重さとボーン番号
            float maxWeight = 0.0f;
            int boneID = 0;
            // 大きい場合に入れ替え
            for (int i = 0; i < 4; i++)
            {
                if (maxWeight < vertex.weights[i])
                {
                    maxWeight = vertex.weights[i];
                    boneID = vertex.boneIDs[i];
                }
            }

            // ウェイトがない頂点や、無効なボーン番号は飛ばす
            if (maxWeight <= 0.0f || boneID < 0 || static_cast<std::size_t>(boneID) >= mesh.bones.size())
            {
                continue;
            }

            // 対象のボーンの名前
            std::string name = mesh.bones[boneID].name;
            // 線分と点との距離
            float min = FLT_MAX;
            // 終点の頂点の位置
            SimpleMath::Vector3 endBone = SimpleMath::Vector3::Zero;

            // 始点ボーンの頂点を計算
            aiMatrix4x4 transform{};
            animator.GetModelSpaceTransform(name, transform);
            SimpleMath::Vector3 start = { transform.a4, transform.b4, transform.c4 };

            const auto posed = animator.DeformVertex(vertex, boneMatrices);
            const SimpleMath::Vector3 point{ posed.x, posed.y, posed.z };

            // ボーンの名前の要素を取得
            const auto it = segmentMap.find(mesh.bones[boneID].name);
            if (it == segmentMap.end())
                continue;

            BoneSegment* closest = nullptr;
            float minDistance = FLT_MAX;

            for (auto& bone : it->second)
            {
                const float lengthSq = bone.line.LengthSquared();
                if (lengthSq <= 0.0f)
                    continue;

                // 頂点から、この線分上の最近点までの距離を測る
                const float t = std::clamp((point - bone.start).Dot(bone.line) / lengthSq, 0.0f, 1.0f);
                const auto nearest = bone.start + bone.line * t;
                const float distance = (point - nearest).Length();

                if (distance < minDistance)
                {
                    minDistance = distance;
                    closest = &bone;
                }
            }

            // 選ばれた線分に、この頂点の距離を反映する
            if (closest)
                closest->radius = std::max(closest->radius, minDistance);

        }
    }

    for (const auto& entry : segmentMap)
    {
        for (const auto& bone : entry.second)
        {
            if (bone.radius <= 0.0f)
                continue;

            // 描画時と同じ倍率で、サイズと中心のオフセットを縮める
            constexpr float radiusScale = 0.6f;
            const auto center = (bone.start + bone.line * 0.5f) * modelScale;
            std::unique_ptr<CapsuleCollider> collider = std::make_unique<CapsuleCollider>(
                bone.radius * modelScale * radiusScale,
                bone.line.Length() * modelScale,
                center,
                bone.line);

            // コライダーの情報を変更、オブジェクトのボディに登録
            collider->SetTag(tag);
            collider->SetLayer(layer);
            collider->SetEnable(true);

            // ボーンコライダーに追加
            colliders.push_back(
                {
                    std::move(collider),
                    entry.first,
                    bone.endBone,
                    bone.start * modelScale,
                    (bone.start + bone.line) * modelScale
                }
            );
        }
    }
}

void CollisionManager::Update()
{
    for (auto& c : m_colliders)
    {
        c->m_owner->UpdateCollider();
    }
}

void CollisionManager::TriggerMethod(Collider* a, Collider* b, GameObject* objA, GameObject* objB, CollisionInfo& info)
{
    // 接触したオブジェクトペアの登録
    CollisionPair p = { a, b };
    m_nowPairs.emplace(p);

    // 未だ接触していなかったら
    if (!m_prevPairs.contains(p))
    {
        objA->OnTriggerEnter(a, b, objB, info);
        objB->OnTriggerEnter(b, a, objA, info);
    }
    else
    {
        objA->OnTrigger(a, b, objB, info);
        objB->OnTrigger(b, a, objA, info);
    }
}

void CollisionManager::CollisionMethod(Collider* a, Collider* b, GameObject* objA, GameObject* objB, CollisionInfo& info)
{
    auto aPush = 
        info.push * 
        (objA->IsKinematic() 
            ? (objB->IsKinematic() 
                ? objB->GetMass() / (objA->GetMass() + objB->GetMass()) 
                : 1) 
            : 0);
    auto bPush = aPush - info.push;

    // 動的オブジェクトなら位置補正
    if (objA->IsKinematic())
    {
        objA->AddPosition(aPush);
        objA->UpdateCollider();

        // オブジェクトの速度
        SimpleMath::Vector3 vA = objA->GetVelocity();
        // オブジェクトにまっすぐにぶつかる向き
        float dotA = vA.Dot(info.normal);
        // Bの方向に向かっているときだけ速度を調整
        if (dotA < 0.0f)
        {
            objA->SetVelocity(vA - info.normal * dotA);
        }
    }
    objA->OnCollision(a, b, objB, info);
    if (objB->IsKinematic())
    {
        objB->AddPosition(bPush);
        objB->UpdateCollider();

        // オブジェクトの速度
        SimpleMath::Vector3 vB = objB->GetVelocity();
        // オブジェクトにまっすぐにぶつかる向き
        auto normalB = -info.normal;
        float dotB = vB.Dot(normalB);
        // Bの方向に向かっているときだけ速度を調整
        if (dotB < 0.0f)
        {
            objB->SetVelocity(vB - normalB * dotB);
        }
    }
    objB->OnCollision(b, a, objA, info);
}

void CollisionManager::CollisionHelper(Collider* a, Collider* b)
{
    // 無効状態ならスキップ
    if (!a->GetEnable() || !b->GetEnable())
        return;

    // 同じオブジェクトならスキップ
    if (a->GetObj() == b->GetObj())
        return;

    // 無視レイヤーならスキップ
    if (!CollisionMatrix::CanCollide(a->GetLayer(), b->GetLayer()))
        return;

    // コライダーペア
    CollisionPair pair{ a, b };
    // すでに接触済みだったらスキップ
    if (m_checkedPairs.contains(pair))
        return;

    // 衝突情報
    CollisionInfo info{};

    // 衝突していなかったらスキップ
    info = NarrowPhase::IsColliding(a, b);
    if (!info.is)
        return;

    // コライダーの親
    GameObject* objA = a->GetObj();
    GameObject* objB = b->GetObj();

    if (a->IsTrigger() || b->IsTrigger())
    {
        TriggerMethod(a, b, objA, objB, info);
    }
    else
    {
        CollisionMethod(a, b, objA, objB, info);
    }
}





