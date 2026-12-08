#include "pch.h"
#include "GameObjectManager.h"
#include "Lib/Camera.h"
#include "Common/UI/Canvas.h"
#include "Common/UI/Bar/Bar.h"
#include "Common/Scene/SceneManager.h"
#include "Common/Manager/StorageManager.h"
#include "Common/Draw/DrawSystem.h"
#include "Game/GamePlay/Enemy/Enemy.h"
#include "Game/GamePlay/Factory/DropFactory.h"

using SimpleMath::Vector3;

GameObjectManager::GameObjectManager(InputGroup* group)
    : InputGroup(group)
    , m_Objects{}
    , m_player{}
    , m_of{}
    , m_itemManager{std::make_unique<ItemManager>(2000) }
    , m_worldHeightMap{10}
    , m_enemyManager{m_player}
    , m_spawnAreaManager{&m_enemyManager}
{
}

GameObjectManager::~GameObjectManager()
{
}

void GameObjectManager::Initialize(Canvas& canvas, const GameContext& gameContext)
{
    m_itemManager->Initialize(canvas, gameContext);

    // ---- プレイヤーの作成・設定 ---- //
    auto player = std::make_unique<Player>(this);
    m_player = player.get();

    m_Objects.push_back(std::move(player));

    // ---- スポーンエリアの作成・設定 ---- //
    m_spawnAreaManager.Initialize();
    
    m_enemyManager.SetPlayer(m_player);
    m_enemyManager.Initialize(gameContext);
    

    // 死亡時呼び出し関数
    DropFactory::GetInstance().CreateDropMethod(m_itemManager.get());

	m_enemyManager.RegisterOnDeath(DropFactory::GetInstance().GetDropMethod());


    // ---- 宝箱の作成 ---- //
    std::vector<std::unique_ptr<GameObject>> list;
    for (int i = 0; i < 5; i++)
    {
        float x = Random::Range(-10.0f, 10.0f);
        float z = Random::Range(-10.0f, 10.0f);
        auto chest = m_of.Create<Chest>(SimpleMath::Vector3{x, 0, z}, DropFactory::GetInstance().GetInfo("Chest"), this);
        chest.get()->SetCallBack(DropFactory::GetInstance().GetDropMethod());
        chest.get()->SetInputParent(this);
        list.push_back(std::move(chest));
    }
    for (auto& object : list)
    {
        m_Objects.push_back(std::move(object));
    }

    // ショップの作成
    auto shop = m_of.CreateForJson<Shop>("Normal", SimpleMath::Vector3{ 0,0,0 });
    m_Objects.push_back(std::move(shop));

    for (const auto& obj : m_Objects)
    {
        obj->Initialize(gameContext);
    }

    // 地形マップの初期化
    m_worldHeightMap.Initialize(gameContext);

}

void GameObjectManager::Update(float elapsedTime, const GameContext& gameContext, Camera& camera, const GameState& currentMask)
{
    for (const auto& o : m_Objects)
    {
        // 行動マスクのみ実行
        if (!o->UpdateMask(currentMask))
            continue;

        o->Update(elapsedTime, gameContext, camera);
    }
    m_enemyManager.Update(elapsedTime, gameContext, camera, currentMask);
    m_spawnAreaManager.Update(elapsedTime, gameContext, camera);
    m_itemManager->Update(elapsedTime, m_player->GetPosition(), gameContext, camera, currentMask);

    // 重力と速度で移動した後の座標で、コライダーと地形の衝突を解決する
    PhysicsUtility::GetInstance()->PhysicsUpdate();
    CollisionManager::GetInstance()->ColliderCheck();

    // 動的オブジェクトを取得
    for (auto& object : PhysicsUtility::GetInstance()->GetObjects())
    {
        // プレイヤーの位置
        SimpleMath::Vector3 p = object->GetPosition();
        // ハイトマップから高さを取得(範囲外だったらFLT_MINを返す)
        float height = m_worldHeightMap.GetWorldHeight(p.x, p.z);
        //// FLT_MINならそのまま落下させる
        //if (height <= std::numeric_limits<float>::min())
        //    continue;
        // 滑るかどうか
        bool slide = m_worldHeightMap.IsSlide(p.x, p.z);
        // 床と同じ高さでも、上昇中でなければ接地を維持する
        if (p.y < height || (p.y == height && object->GetVelocity().y <= 0.0f))
        {
                // 滑るなら
                if (slide)
                {
                    // 交点のある面の法線を取得
                    SimpleMath::Vector3 normal = m_worldHeightMap.GetNormal(p.x, p.z);
                    // 押し戻し量を計算
                    float penetrationY = height - p.y;
                    // 面に垂直な最短距離だけ押し戻す
                    float pushLength = penetrationY * normal.y;
				    const SimpleMath::Vector3 push = normal * pushLength;


                    // 押し戻し距離から水平方向のみを抽出
                    const SimpleMath::Vector3 horizontalDir = { push.x, 0.0f, push.z };
				    // 押し戻した先の法線を取得
                    auto nextNormal = m_worldHeightMap.GetNormal(p.x + push.x, p.z + push.z);
				    // 押し戻し先の法線と水平方向の内積が負なら、押し戻し先は壁側なので、Y座標を強制的に床の高さにする
                    if (nextNormal.Dot(horizontalDir) < 0)
                    {
                        // Y座標だけ補正
                        p.y = height;
                        // 落下中なら速度を止める
                        if (object->GetVelocity().y < 0.0f)
                            object->SetVelocity_Y(0.0f);
                    }
                    else
                        p += push;
                }
            else
            {
                // 滑らない床なら、強制的にY座標を合わせる
                p.y = std::max(p.y, height);
                // 着地したら落下速度だけを止め、ジャンプの上昇速度は残す
                if (object->GetVelocity().y < 0.0f)
                    object->SetVelocity_Y(0.0f);
            }
            // 滑らない状態の時設置判定
            object->Flying(GroundState::Ground);
        }
        else
        {
            object->Flying(GroundState::Fly);
        }

        // 位置と頂点の高さを設定
        object->SetPosition(p);
		object->SetHeight(height);
    }

    // マップにプレイヤー位置保存
    m_worldHeightMap.SetPlayerPos(m_player->GetPosition());

    // カメラのアップデート
    camera.SetChasePos(m_player->GetCenter() + SimpleMath::Vector3{0, 1.0f, 0}, Camera::ChasePatern::Object);

    DrawSystem::GetRefarence().SetOriginAndRadius(m_player->GetPosition());
}

void GameObjectManager::Render(const GameContext& gameContext, Camera& camera)
{
    m_itemManager->Render(gameContext, camera.GetCameraView());
}

void GameObjectManager::RenderText()
{
    for (const auto& obj : m_Objects)
    {
        obj->RenderText();
    }
    m_enemyManager.RenderText();
    m_itemManager->RenderText();
}

void GameObjectManager::RenderBounding(const GameContext& gameContext, SimpleMath::Matrix view)
{
    gameContext;
    view;
}

void GameObjectManager::Finalize()
{
    for (auto& obj : m_Objects)
    {
        obj->Finalize();
    }
    m_enemyManager.Finalize();
    m_spawnAreaManager.Finalize();
    m_itemManager->Finalize();
    DeleteObservers();

    m_Objects.clear();
    m_player = nullptr;
}


