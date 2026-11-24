#include "pch.h"
#include "Common/Manager/Resources/JsonDataManager.h"
#include "Common/Collider/ColliderDataApply.h"
#include "RangedWeapon.h"
#include "Game/GamePlay/GameObject/GameObject.h"
#include "Game/GamePlay/Actor/Player.h"

RangedWeapon::RangedWeapon(WeaponData* data)
    : IWeapon()
    , m_data{data}
    , m_owner{}
    , m_muzzleOffset{}
    , m_bulletManager{}
    , m_model{data->modelName}
    , m_currentData{}
    , m_coolTimer{}
{
    ApplyData();
    m_reloadSubscription = JsonDataManager<WeaponData>::GetInstance().SubscribeReload([this] { ApplyData(); });
}

void RangedWeapon::Update(float elapsedTime, const GameContext& gameContext, Camera& camera)
{
    
    // クールタイムの更新
    m_coolTimer = std::max(m_coolTimer - elapsedTime , 0.0f);
    m_bulletManager.Update(elapsedTime, gameContext, camera);
    
}

void RangedWeapon::Render(const GameContext& gameContext, SimpleMath::Matrix view)
{

    m_bulletManager.Render(gameContext, view);

}

void RangedWeapon::AttackOn(ColliderTag tag)
{
    using Tag = ColliderTag;

    if (m_coolTimer > 0.0f) return; // クールタイム中は撃てない

    SimpleMath::Vector3 pos = m_model.GetWorldMatrix().Translation();
    SimpleMath::Vector3 dir = (tag == Tag::PlayerAttack)
        ? m_owner->GetCameraForward()
        : m_owner->GetForward();

    // Bulletを生成して発射する
    m_bulletManager.Shoot(pos, dir * 3, m_data->bulletName, (tag == Tag::PlayerAttack ? Tag::PlayerAttack : Tag::EnemyAttack));

    m_coolTimer = m_data->coolTime;    
}

void RangedWeapon::ApplyData()
{
    m_model.SetModelName(m_data->modelName);
    m_coolTimer = std::min(m_coolTimer, std::max(0.0f, m_data->coolTime));
}