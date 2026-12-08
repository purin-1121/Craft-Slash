#include "pch.h"
#include "Chest.h"
#include "Lib/Camera.h"

using SimpleMath::Vector3;

Chest::Chest(SimpleMath::Vector3 pos, TypeInfo* info, InputGroup* group)
    : GameObject(pos, SimpleMath::Vector3::Zero, GameState::Normal, 100.0f, false)
    , Drop(*info)
    , IInputObserver(group)
    , m_isOpend{}
    , m_canOpend{}
    , body{}
    , search{}
{
}

void Chest::Initialize([[maybe_unused]] const GameContext& gameContext)
{
    body = AddCollider<BoxCollider>(GetPosition(), bodySize, true);
    body->SetLayer(ColliderLayer::ChestBody);
    search = AddCollider<SphereCollider>(searchSize, GetPosition(), SimpleMath::Vector3::Zero, true);
    search->SetLayer(ColliderLayer::Chest);

    // 更新しないのであらかじめワールド行列を計算していく
    SetWorldMatrix(SimpleMath::Matrix::CreateFromQuaternion(GetQuaternion()) * // ★回転（ここで計算した角度を入れる）
        SimpleMath::Matrix::CreateTranslation(GetPosition())      // 位置
    );
}

void Chest::Update([[maybe_unused]] float elapsedTime, [[maybe_unused]] const GameContext& gameContext, [[maybe_unused]] Camera& camera)
{
    // 死んだら何もしない
    if (!IsAlive()) return;
}

void Chest::Render(const GameContext& gameContext, SimpleMath::Matrix view)
{
    Draw::GetInstance().DrawModel(gameContext, GetWorldMatrix(), view, ObjectLib::GetModel("Chest"));
}

void Chest::RenderText()
{
}

void Chest::Finalize()
{
    IInputObserver::m_parent->DeleteObserver(this);
}

void Chest::OnTriggerEnter([[maybe_unused]] Collider* mine, Collider* other, [[maybe_unused]] GameObject* otherObj, [[maybe_unused]] const CollisionInfo& info) 
{
    if (other->GetTag() == ColliderTag::Player)
    {
        m_canOpend = true;
    }
}

void Chest::OnTriggerExit([[maybe_unused]] Collider* mine, Collider* other, [[maybe_unused]] GameObject* otherObj)  
{
    if (other->GetTag() == ColliderTag::Player)
    {
        m_canOpend = false;
    }
}

bool Chest::OnInputAccept(Message::InputEvent input)
{
    if (input == Message::InputEvent::OPEN)
    {
        if (m_canOpend)
        {
            Interact();
        }
    }

    return false;
}


