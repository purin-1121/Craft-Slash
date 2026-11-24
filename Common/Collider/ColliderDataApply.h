#pragma once
#include "Game/GamePlay/GameObject/GameObject.h"

// Call outside collision traversal. Preserve instances when the shape is unchanged.
namespace ColliderDataApply
{
inline void Remove(GameObject& owner, Collider* collider)
{
    if (!collider) 
        return;
    // 登録を解除
    CollisionManager::GetInstance()->RemoveDestroyedCollider(collider);
    // 親のコライダー群から外す
    std::erase(owner.GetBounding(), collider);
    // ポインタの削除
    delete collider;
}

// コライダーに新しいデータを適用
inline Collider* Apply(GameObject& owner, Collider* current, const ColliderData& data,
    bool trigger = false, bool centerXZ = true)
{
    // コライダーの形を判別
    Type type;
    if (data.type == "Box" || data.type == "OBB") type = Type::Box;
    else if (data.type == "Sphere") type = Type::Sphere;
    else if (data.type == "Capsule") type = Type::Capsule;
    else if (data.type == "Cylinder" || data.type == "Search") type = Type::Cylinder;
    // ない場合は登録解除
    else { Remove(owner, current); return nullptr; }

    // コライダーが新しいデータと形状が違ったら一旦nullptrに
    if (current && current->GetType() != type)
    {
        Remove(owner, current);
        current = nullptr;
    }
    // コライダーがない場合
    if (!current)
    {
        // タイプ別にデータ通りに作成
        switch (type)
        {
        case Type::Box:
            current = owner.AddCollider<BoxCollider>(data.position, data.size,SimpleMath::Vector3::Zero, centerXZ, trigger); 
            break;
        case Type::Sphere:
            current = owner.AddCollider<SphereCollider>(data.size.x, data.position, data.vec, trigger); 
            break;
        case Type::Capsule:
            current = owner.AddCollider<CapsuleCollider>(data.size.x, data.size.y, data.position, data.vec, trigger); 
            break;
        case Type::Cylinder:
            current = owner.AddCollider<CylinderCollider>(data.size.x, data.size.y, data.position, data.vec, trigger); 
            break;
        default: 
            return nullptr;
        }
    }
    // オフセットの登録
    auto offset = data.position;
    // 大きさと位置の設定
    switch (type)
    {
    case Type::Box:
        current->SetSize(data.size);
        if (centerXZ) offset -= SimpleMath::Vector3(data.size.x * 0.5f, 0, data.size.z * 0.5f);
        break;
    case Type::Sphere: 
        static_cast<SphereCollider*>(current)->SetRadius(data.size.x); 
        break;
    case Type::Capsule: 
        static_cast<CapsuleCollider*>(current)->SetDimensions(data.size.x, data.size.y, data.vec); 
        break;
    case Type::Cylinder: 
        static_cast<CylinderCollider*>(current)->SetDimensions(data.size.x, data.size.y, data.vec); 
        break;
    default: break;
    }
    current->SetTrigger(trigger);                   // トリガーの設定
    current->SetPosOffset(offset);                  // オフセット登録
    current->SetPos(owner.GetPosition() + offset);  // 位置移動
    return current;
}
}