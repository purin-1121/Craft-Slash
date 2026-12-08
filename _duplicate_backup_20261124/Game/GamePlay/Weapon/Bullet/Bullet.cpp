#include "pch.h"
#include "Common/Manager/Resources/JsonDataManager.h"
#include "Common/Collider/ColliderDataApply.h"
#include "Bullet.h"
#include "Common/Draw/ShaderManager.h"
#include "Lib/CameraManager.h"

using namespace DirectX;

Bullet::Bullet()
    : GameObject(SimpleMath::Vector3::Zero, SimpleMath::Vector3::Zero, GameState::Normal, 100.0f, false)
    , m_active{ false }
    , m_aliveTime{}
    , m_flyTime{}
    , body{}
    , bomb{}
    , m_afterImpact{}
    , m_bulletData{}
{
}

Bullet::~Bullet()
{
}

void Bullet::Initialize([[maybe_unused]] const GameContext& gameContext)
{
    m_active = false;
    GetBounding().clear();
    m_reloadSubscription = JsonDataManager<BulletData>::GetInstance().SubscribeReload([this] { ApplyData(); });
}

void Bullet::Update(float elapsedTime, [[maybe_unused]]const GameContext& gameContext, Camera&)
{
    if (m_afterImpact)
    {
        m_aliveTime += elapsedTime;
        if (m_aliveTime >= IMPACT_TIME)
        {
            m_active = false;
            m_bulletData = nullptr;
            CollisionManager::GetInstance()->RemoveCollider(bomb);
            bomb = nullptr;
            m_afterImpact = false;
        }
    }
    else if(m_flyTime > FLY_TIME || GetGround() == GroundState::Ground)
    {
        Bomb();
    }
    else
    {
        SetPosition(GetPosition() + GetVelocity());
        m_flyTime += elapsedTime;
    }
}

void Bullet::Render(const GameContext& gameContext, SimpleMath::Matrix view)
{
        // 処理の構成例
        if (m_afterImpact)
        {
            auto context = gameContext.deviceResources.GetD3DDeviceContext();
            auto pos = GetPosition();
            auto t = m_bulletData->bombRadius * (1.0f - (1.0f - m_aliveTime) / (1.0f - IMPACT_TIME));
            const SimpleMath::Vector3 coner[] =
            {
                { -t,  t, 0.0f },  // 左上
                { -t, -t, 0.0f },  // 左下
                {  t, -t, 0.0f },  // 右下
                {  t,  t, 0.0f },  // 右上
            };

            // 1. 爆発位置に置く四角形の頂点・インデックスを設定
            VertexPositionTexture index[] = {
                { XMFLOAT3{ coner[0].x, coner[0].y, coner[0].z }, XMFLOAT2{0.0f, 0.0f} },
                { XMFLOAT3{ coner[1].x, coner[1].y, coner[1].z }, XMFLOAT2{0.0f, 1.0f} },
                { XMFLOAT3{ coner[2].x, coner[2].y, coner[2].z }, XMFLOAT2{1.0f, 1.0f} },
                { XMFLOAT3{ coner[0].x, coner[0].y, coner[0].z }, XMFLOAT2{0.0f, 0.0f} },
                { XMFLOAT3{ coner[2].x, coner[2].y, coner[2].z }, XMFLOAT2{1.0f, 1.0f} },
                { XMFLOAT3{ coner[3].x, coner[3].y, coner[3].z }, XMFLOAT2{1.0f, 0.0f} },
            };
            // 2. ApplyBombEffect() でシェーダーを設定
            Microsoft::WRL::ComPtr<ID3D11Buffer> vertexBuffer;

            D3D11_BUFFER_DESC desc{};
            desc.ByteWidth = static_cast<UINT>(sizeof(index));
            desc.Usage = D3D11_USAGE_IMMUTABLE;
            desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

            D3D11_SUBRESOURCE_DATA data{};
            data.pSysMem = index;

            auto* device = gameContext.deviceResources.GetD3DDevice();

            HRESULT hr = device->CreateBuffer(
                &desc,
                &data,
                vertexBuffer.GetAddressOf());

            if (FAILED(hr))
                return;

            UINT stride = sizeof(VertexPositionTexture);
            UINT offset = 0;

            ID3D11Buffer* buffer = vertexBuffer.Get();

            context->IASetVertexBuffers(0, 1, &buffer, &stride, &offset);

            context->IASetPrimitiveTopology(
                D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

            using namespace DirectX::SimpleMath;

            Matrix billboard = view.Invert();
            billboard.Translation(GetPosition());

            Matrix worldViewProj = billboard * view * Draw::GetInstance().GetRenderingContext().proj;

            ShaderManager::GetRefarence().ApplyBombEffect(context,worldViewProj,m_aliveTime / IMPACT_TIME);
            // 3. DrawIndexed(6, 0, 0) で四角形を描画
            // 描画前：カリング設定も保存
            Microsoft::WRL::ComPtr<ID3D11RasterizerState> oldRasterizer;
            context->RSGetState(oldRasterizer.GetAddressOf());

            // 深度描画を通常に
            context->RSSetState(gameContext.commonStates.CullNone());
            UINT stencil = 0;
            context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), stencil);
            // 透明有効
            context->OMSetBlendState(gameContext.commonStates.AlphaBlend(), nullptr, 0xFFFFFFFF);

            // 今あるブレンド・深度設定はそのまま
            context->Draw(6, 0);

            // 描画後：元に戻す
            context->RSSetState(oldRasterizer.Get());

            return;
        }

if (!body)
    return;
    using namespace DirectX::SimpleMath;
    auto world = Matrix::CreateScale(GetScale()) * Matrix::CreateFromQuaternion(GetQuaternion()) * Matrix::CreateTranslation(GetPosition());
    Draw::GetInstance().DrawModel(gameContext, world, view, ObjectLib::GetModel(m_bulletData->modelPath));
}

void Bullet::RenderText()
{
}

void Bullet::RenderBounding([[maybe_unused]] const GameContext& gameContext, [[maybe_unused]] SimpleMath::Matrix view)
{
}

void Bullet::Finalize()
{
}

void Bullet::OnTriggerEnter(Collider* mine, Collider* other, [[maybe_unused]] GameObject* obj, [[maybe_unused]] const CollisionInfo& info)
{
    if (!m_active || m_afterImpact) return;
    if (!other->IsTrigger() && mine == body)
    {
        Bomb();
    }
}

void Bullet::AttackOn(SimpleMath::Vector3 pos, SimpleMath::Vector3 vec, BulletData* data, ColliderTag tag)
{
    // Reuse happens outside collision traversal.
    for (auto* collider : GetBounding())
    {
        CollisionManager::GetInstance()->RemoveDestroyedCollider(collider);
        delete collider;
    }
    GetBounding().clear();
    m_reloadSubscription = JsonDataManager<BulletData>::GetInstance().SubscribeReload([this] { ApplyData(); });
    body = nullptr;
    bomb = nullptr;
    m_aliveTime = 0;
    m_flyTime = 0;
    m_afterImpact = false;
    m_active = true;
    m_bulletData = data;
    body = AddCollider<SphereCollider>(m_bulletData->bulletRadius, SimpleMath::Vector3::Zero, SimpleMath::Vector3::Zero, true);
    body->SetTag(tag);
    body->SetLayer((tag == ColliderTag::PlayerAttack ? ColliderLayer::Player : ColliderLayer::Enemy));
    SetPosition(pos);
    SetVelocity(vec / 10);
    UpdateCollider();
    ApplyData();
    Flying(GroundState::Fly);
    SetScale(SimpleMath::Vector3::One * body->GetSize().x);
    bomb = nullptr;
}

// 爆破
void Bullet::Bomb()
{
    if (!m_active || m_afterImpact || !body) return;
    bomb = AddCollider<SphereCollider>(m_bulletData->bombRadius, SimpleMath::Vector3::Zero, SimpleMath::Vector3::Zero, true);
    UpdateCollider();
    bomb->SetTag((body->GetTag() == ColliderTag::PlayerAttack ? ColliderTag::PlayerAttack : ColliderTag::EnemyAttack));
    CollisionManager::GetInstance()->RemoveCollider(body);
    body = nullptr;
    m_afterImpact = true;
    SetVelocity(SimpleMath::Vector3::Zero);
    m_aliveTime = 0;
    m_flyTime = 0;
    CameraManager::GetInstance().StartEffect<CameraEffect::Shake>(10, 0.2f, 0.05f);
}

void Bullet::ApplyData()
{
    if (!m_bulletData || !m_active) return;
    if (body)
    {
        static_cast<SphereCollider*>(body)->SetRadius(m_bulletData->bulletRadius);
        SetScale(SimpleMath::Vector3::One * m_bulletData->bulletRadius);
    }
    if (bomb) static_cast<SphereCollider*>(bomb)->SetRadius(m_bulletData->bombRadius);
    UpdateCollider();
}