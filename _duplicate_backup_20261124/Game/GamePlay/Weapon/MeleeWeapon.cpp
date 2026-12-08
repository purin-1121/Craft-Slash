#include "pch.h"
#include "Common/Manager/Resources/JsonDataManager.h"
#include "Common/Collider/ColliderDataApply.h"
#include "MeleeWeapon.h"
#include "WeaponManager.h"
#include "Common/Draw/DrawSystem.h"

using namespace DirectX;

MeleeWeapon::MeleeWeapon(WeaponData* data)
    : GameObject(SimpleMath::Vector3::Zero, SimpleMath::Vector3::Zero, GameState::Normal, 100.0f, false)
    , IWeapon()
    , m_active{}
    , m_data{ data }
    , m_initPosition{ SimpleMath::Vector3::Zero }
    , m_attack{}
    , m_attackTime{}
    , m_animStepEndPos{}
    , m_owner{}
    , m_coolTime{}
{
}

MeleeWeapon::~MeleeWeapon()
{
}

void MeleeWeapon::Initialize([[maybe_unused]] const GameContext& gameContext)
{
    m_active = false;
    ApplyData();
    m_reloadSubscription = JsonDataManager<WeaponData>::GetInstance().SubscribeReload([this] { ApplyData(); });
}

void MeleeWeapon::ApplyData()
{
    auto definitions = m_data->colliders;
    if (definitions.empty()) definitions.push_back(ColliderData{});
    const auto old = GetBounding();
    const auto tag = old.empty() ? ColliderTag::PlayerAttack : old.front()->GetTag();
    const auto layer = old.empty() ? ColliderLayer::PlayreAttack : old.front()->GetLayer();
    std::vector<Collider*> updated;
    for (std::size_t i = 0; i < definitions.size(); ++i)
    {
        auto* collider = ColliderDataApply::Apply(*this,
            i < old.size() ? old[i] : nullptr, definitions[i], true, false);
        if (!collider) continue;
        collider->SetPosOffset(definitions[i].position);
        collider->SetTag(tag);
        collider->SetLayer(layer);
        collider->SetEnable(m_attack);
        updated.push_back(collider);
    }
    for (std::size_t i = definitions.size(); i < old.size(); ++i)
        ColliderDataApply::Remove(*this, old[i]);
    GetBounding() = std::move(updated);
    m_coolTime = m_data->coolTime;
    UpdateCollider();
}
void MeleeWeapon::Update([[maybe_unused]] float elapsedTime, [[maybe_unused]] const GameContext& gameContext, [[maybe_unused]] Camera& camera)
{
    Flying(GroundState::Ground);
}
void MeleeWeapon::Render(const GameContext& gameContext, SimpleMath::Matrix view)
{
    // 現在のベクトルからオブジェクトの向きを設定
    auto vec = GetVelocity();

    // モデルの指定がない場合は描画なし
    if (m_data->modelName == "" || m_data->modelName.empty())
        return;

    SimpleMath::Matrix r;
    if (m_attack)
    {
        auto off = GetPosition();
        r = GetRotateMatrix();
    }
    else
    {
        r = SimpleMath::Matrix::CreateFromQuaternion(GetQuaternion());
    }
    auto world = r * SimpleMath::Matrix::CreateTranslation(GetPosition() + GetPosOffset()) * GetWorldMatrix();
    Draw::GetInstance().DrawModel(gameContext, world, view, ObjectLib::GetModel(m_data->modelName));
}

void MeleeWeapon::RenderText()
{
}

void MeleeWeapon::RenderBounding([[maybe_unused]] const GameContext& gameContext, [[maybe_unused]] SimpleMath::Matrix view)
{
    //GetBounding()->Draw(Colors::Yellow);  
}

void MeleeWeapon::Finalize()
{
    // GameObject's destructor unregisters and deletes the owned colliders.
    AttackOff();
}

void MeleeWeapon::OnTriggerEnter([[maybe_unused]] Collider* mine, Collider* other, [[maybe_unused]] GameObject* obj, [[maybe_unused]] const CollisionInfo& info)
{
    if (other->GetTag() == ColliderTag::Enemy)
    {
        int damage = GetDamage();
        EventBus::GetInstance()->Publish(Message::EventID::ENEMY_TAKE_DAMAGE, &damage);
    }
}

void MeleeWeapon::AttackOn(ColliderTag tag)
{
    m_active = true;
    for (auto& b : GetBounding())
    {
        b->SetEnable(true);
        b->SetTag(tag);
        b->SetLayer((tag == ColliderTag::PlayerAttack ? ColliderLayer::PlayreAttack : ColliderLayer::Enemy));
        m_attack = true;
    }
}

void MeleeWeapon::AttackOff()
{
    m_active = false;
    for (auto& b : GetBounding())
    {
        b->SetEnable(false);
        m_attack = false;
    }
}

void MeleeWeapon::UpdateCollider()
{
    // 武器自身のワールド行列
    SimpleMath::Matrix world = GetWorldMatrix();

    // 描画と同じ回転行列を取得
    SimpleMath::Matrix r;

    if (m_attack)
    {
        r = GetRotateMatrix();
    }
    else
    {
        r = SimpleMath::Matrix::CreateFromQuaternion(GetQuaternion());
    }

    // 描画時と同じ行列を作成
    world =
        r
        * SimpleMath::Matrix::CreateTranslation(
            GetPosition() + GetPosOffset())
        * world;

    // コライダーの位置と回転を更新
    for (auto& b : GetBounding())
    {
        // コライダーのローカルオフセットをワールド変換
        SimpleMath::Vector3 offset = b->GetPosOffset();

        SimpleMath::Vector3 worldOffset =
            SimpleMath::Vector3::TransformNormal(offset, world);

        // コライダーの中心位置
        SimpleMath::Vector3 center =
            world.Translation() + worldOffset;

        // SetPosが左下奥の座標を受け取る場合
        SimpleMath::Vector3 finalPos =
            b->GetType() == Type::Box ? center - b->GetSize() / 2.0f : center;

        b->SetPos(finalPos);
        b->SetRotatetion(GetQuaternion().ToEuler());
    }
}