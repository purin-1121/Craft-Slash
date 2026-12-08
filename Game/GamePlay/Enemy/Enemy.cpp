#include "pch.h"
#include "Common/Manager/Resources/JsonDataManager.h"
#include "Common/Collider/ColliderDataApply.h"
#include "Enemy.h"
#include "Message/AnnouncementManager.h"
#include "Lib/Camera.h"
#include "Lib/CameraManager.h"
#include "Croutine/Croutine.h"
#include "Game/GamePlay/State/EnemyCommon/EnemyAttack.h"
#include "Game/GamePlay/State/EnemyCommon/EnemyChase.h"
#include "Game/GamePlay/State/EnemyCommon/EnemyNotice.h"
#include "Game/GamePlay/State/Actor/StunState.h"
#include "Game/GamePlay/Factory/EnemyStateFactory.h"
#include "Game/GamePlay/Factory/DropFactory.h"
#include "Game/GamePlay/Weapon/MeleeWeapon.h"
#include "Game/GamePlay/Actor/Player.h"
#include "Common/Draw/ShadowRenderer.h"

using namespace DirectX;
class Stun;

Enemy::Enemy(Player* player, SimpleMath::Vector3 pos, int id, const EnemyData& data)
    : Actor(data.maxHp, pos,SimpleMath::Vector3::Zero, 1000.0f)
    , Drop(*DropFactory::GetInstance().GetInfo(data.name))
    , m_targetPlayer{player}
    , bodys{}
    , playerSearch{}
    , m_attackColliders{}
    , m_myData{&data}
    , m_idleAnimationName{data.name + "Idle"}
    , m_hitCount{}
    , m_id{id}
{
    ApplyData();
    m_reloadSubscription = JsonDataManager<EnemyData>::GetInstance().SubscribeReload([this] { ApplyData(); });
    m_appliedStateIDs = m_myData->stateIDs;
    // ステートの作成と登録
    for (auto& state : m_myData->stateIDs)
    {
        std::unique_ptr<IGameObjectState> s = EnemyStateFactory::GetRefarence().GetEnemyState(m_myData->name, state, this);
        if (s != nullptr)
        {
            m_stateMachine.RegisterState(std::move(s), state);
        }
        else
        {
            // nullptrが返ってきた場合のログ
            OutputDebugStringA("Failed to create state!\n");
        }
    }

}

void Enemy::Initialize(const GameContext& gameContext)
{

    SetVelocity(SimpleMath::Vector3::Zero);

    m_stateMachine.RequestChangeState(StateID::Idle);

    UpdateCollider();
    m_dieCallback = DropFactory::GetInstance().GetDropMethod();

    auto device = gameContext.deviceResources.GetD3DDevice();

    // 描画リソースを作成
    if (!m_skinnedRenderer.Initialize(device))
    {
        OutputDebugStringA("描画クラスの初期化に失敗しました。\n");
    }

    if (!m_skinnedRenderer.CreateFromResource(
        device, *ObjectLib::m_animatedModels[GetIdleAnimationName()]))
    {
        OutputDebugStringA("メッシュのGPUリソース作成に失敗しました。\n");
    }

    // このエンティティがボスの場合読み込んだモデルをもとにコライダーを作成
    if (m_myData->useBossCollider)
    {
        PlayAnimation("Idle");
        CreateCapsuleColliderForBoss();
        UpdateCollider();
    }

	// 武器の初期化  
    m_weapons->ChangeWeapon(m_myData->weaponName, gameContext);
    m_appliedWeaponName = m_myData->weaponName;
}

void Enemy::Render(const GameContext& gameContext, SimpleMath::Matrix view)
{
    // 死んだら何もしない
    if (!IsAlive()) return;

    auto context = gameContext.deviceResources.GetD3DDeviceContext(); 
    // カリング方向を変更
	context->RSSetState(gameContext.commonStates.CullClockwise());

	SetRotateMatrix(SimpleMath::Matrix::CreateFromQuaternion(GetQuaternion()));
	SimpleMath::Matrix world = GetRotateMatrix() *
		SimpleMath::Matrix::CreateTranslation(GetPosition());

	// 深度ステンシルステートをデフォルトに設定
	context->OMSetDepthStencilState(gameContext.commonStates.DepthDefault(), 0);

    // 影の描画
	const float radius = 0.7f;

	// groundHeightは、プレイヤーの真下の地面の高さ
	const SimpleMath::Matrix shadowWorld =
		SimpleMath::Matrix::CreateScale(radius, 1.0f, radius) *
		SimpleMath::Matrix::CreateTranslation(
			GetPosition().x,
			GetHeight() + 0.01f,
			GetPosition().z);

	const SimpleMath::Matrix shadowWVP =
		shadowWorld * view *
		Draw::GetInstance().GetRenderingContext().proj;

	ShadowRenderer::GetInstance()->Draw(gameContext, shadowWVP, 0.4f);
    
	// モデルの描画
	m_skinnedRenderer.Draw(
		gameContext.deviceResources.GetD3DDeviceContext(),world,view,
		Draw::GetInstance().GetRenderingContext().proj, (m_invisibleTime ? 0.5f : 0.0f), m_invisibleTime);


    SetWorldMatrix(world);  // Renderでも更新しておく（描画用に最新を保証）

	// 子供にワールド行列を登録
	for (auto& child : GetChildren())
	{
		child->SetWorldMatrix(GetWorldMatrix());
	}
	
	context->RSSetState(gameContext.commonStates.CullCounterClockwise());

	// 武器の描画
    m_weapons->Render(gameContext, view);
}

void Enemy::RenderText()
{
}

void Enemy::Finalize()
{
}
    
SimpleMath::Vector3 Enemy::GetPlayerPos() const
{
    if (m_targetPlayer)
    {
        return m_targetPlayer->GetPosition(); 
    }
    return SimpleMath::Vector3::Zero;
}

bool Enemy::IsPlayerInSearchArea()
{
    if (!m_targetPlayer || !playerSearch) return false;
    return playerSearch->IsPointInside(m_targetPlayer->GetPosition());
}
void Enemy::AttackOn()
{
    for (auto& col : m_attackColliders)
    {
        col->SetEnable(true);
    }
    m_stateMachine.ResetTimer();
}

void Enemy::AttackOff()
{
    if(m_currentWeapon)
        m_currentWeapon->AttackOff();
    for (auto& col : m_attackColliders)
    {
        col->SetEnable(false);
    }
}


void Enemy::CreateCapsuleColliderForBoss()
{
    // ボスのモデルを取得
    const auto* bossModel = m_animator.GetModel();
    if (!bossModel)
        return;

    // ボスモデルのボーン階層を取得
    const auto* scene = bossModel->GetSkeletonScene();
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
    for (const auto& mesh : bossModel->GetSkinMeshes())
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
            if (!m_animator.GetModelSpaceTransform(parentName, currentTransform) ||
                !m_animator.GetModelSpaceTransform(childName, nextTransform))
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
    for (const auto& mesh : bossModel->GetSkinMeshes())
    {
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
            m_animator.GetModelSpaceTransform(name, transform);
            SimpleMath::Vector3 start = { transform.a4, transform.b4, transform.c4 };

            const SimpleMath::Vector3 point{
                vertex.position.x, vertex.position.y, vertex.position.z
            };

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
                const float t = std::clamp(
                    (point - bone.start).Dot(bone.line) / lengthSq, 0.0f, 1.0f);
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

            // カプセルの中心は、骨の線分の真ん中
            const auto center = bone.start + bone.line * 0.5f;
            auto* collider = AddCollider<CapsuleCollider>(
                bone.radius, bone.line.Length(), center, bone.line);

            collider->SetTag(ColliderTag::Enemy);
            collider->SetLayer(ColliderLayer::Enemy);
            collider->SetEnable(true);
            bodys.push_back(collider);
        }
    }

}

void Enemy::ApplyData()
{
    // 攻撃中か取得
    const bool attacking = std::any_of(m_attackColliders.begin(), m_attackColliders.end(),
        [](Collider* c) { return c->GetEnable(); });
    // 現在のコライダーを保存
    const auto old = GetBounding();
	// 新しいコライダーを作成
    std::vector<Collider*> updated;
    // コライダーのクリア
    bodys.clear();
    m_legs.clear();
    m_attackColliders.clear();
    playerSearch = nullptr;

	// 新しいコライダーを作成
    for (std::size_t i = 0; i < m_myData->colliders.size(); ++i)
    {
		// コライダーのデータを取得
        auto data = m_myData->colliders[i];
        // コライダーのタイプを取得
        const bool search = data.type == "Search";
        const bool attack = data.tag == ColliderTag::EnemyAttack;

		// コライダーを作成、作成できなかったらスキップ
        auto* collider = ColliderDataApply::Apply(*this,
            i < old.size() ? old[i] : nullptr, data, search || attack);
        if (!collider) continue;

		// 作成したコライダーを保存
        updated.push_back(collider);
		// コライダーのタグとレイヤーを設定、攻撃中かどうかで有効化
        collider->SetTag(data.tag == ColliderTag::Default ? ColliderTag::Enemy : data.tag);
        collider->SetLayer(search ? ColliderLayer::EnemySearch : ColliderLayer::Enemy);
        collider->SetEnable(attack ? attacking : !m_isStop);

		// コライダーの種類に応じて保存
        if (search) playerSearch = collider;
        else if (attack) m_attackColliders.push_back(collider);
        else if (data.tag == ColliderTag::Leg) m_legs.push_back(collider);
        else bodys.push_back(collider);
    }

	// 古いコライダーで新しいコライダーに置き換えられなかったものを削除
    for (std::size_t i = m_myData->colliders.size(); i < old.size(); ++i)
        ColliderDataApply::Remove(*this, old[i]);
	// 新しいコライダーを登録
    GetBounding() = std::move(updated);
	// HPを最大値以下に調整
    m_hp = std::min(m_hp, m_myData->maxHp);
    // コライダーの更新
    UpdateCollider();
}
void Enemy::OnTriggerEnter(Collider* mine, Collider* other, GameObject* otherObj, [[maybe_unused]] const CollisionInfo& info)
{
    // プレイヤーの攻撃だったら
    if (other->GetTag() == ColliderTag::PlayerAttack && mine != playerSearch)
    {
        // 自分の攻撃コライダー同士の判定は無視
        if (std::find(m_attackColliders.begin(), m_attackColliders.end(), mine) != m_attackColliders.end())
            return;

        if (!ShouldProcessHit(otherObj)) return; // ← Actor側の共通処理を呼ぶだけ

        if (IsInvisible())
            return;

        // ダメージ処理
        int damage = dynamic_cast<IDamageDealer*>(otherObj)->GetDamage();
        int d = m_buffManager.Calculate(m_myData->defense, StatesEffectType::Defence);
        // ヒットストップ
        int hitStop = 3;
        EventBus::GetInstance()->Publish(Message::EventID::HIT_STOP, &hitStop);
        // 揺れ
        int shakeCount = hitStop * 2;
        CameraManager::GetInstance().StartEffect<CameraEffect::Shake>(shakeCount, 0.2f, 0.03f);
        m_hp -= damage / d;
        if (m_hp <= 0)
        {
            m_stateMachine.RequestChangeState(StateID::Defeat);
        }
        else
        {
            m_stateMachine.RequestChangeState<Stun>();

            // 吹き飛ばす
			/*SimpleMath::Vector3 impuctVec = GetCenter() - otherObj->GetCenter();
			impuctVec.Normalize();
			impuctVec *= static_cast<Enemy*>(otherObj)->GetData()->power / 10;
			SetVelocity(impuctVec);*/
        }
    }

    // 自分の判定がsearch用で相手がプレイヤーだったら
    if (mine == playerSearch && other->GetTag() == ColliderTag::Player)
    {
        // 追跡中ではない場合、発見モードに移行
        if (!m_stateMachine.IsState(StateID::Attack) && !m_stateMachine.IsState(StateID::Chase))
            m_stateMachine.RequestChangeState(StateID::Notice);
    }
}

void Enemy::OnTriggerExit([[maybe_unused]] Collider* mine, Collider* other, GameObject* otherObj)
{
    if (other->GetTag() == ColliderTag::PlayerAttack)
        ClearHit(otherObj);
}

void Enemy::DisposeWeapon()
{
    m_currentWeapon->Finalize();
    m_currentWeapon = nullptr;
}




void Enemy::Update(float elapsedTime, const GameContext& gameContext, Camera& camera)
{
    if (m_appliedWeaponName != m_myData->weaponName)
    {
        m_weapons->Request(m_myData->weaponName);
        m_appliedWeaponName = m_myData->weaponName;
    }
    if (m_appliedStateIDs != m_myData->stateIDs)
    {
        // Structural changes are applied outside event dispatch/state execution.
        m_stateMachine.ClearStates();
        for (auto id : m_myData->stateIDs)
        {
            auto state = EnemyStateFactory::GetRefarence().GetEnemyState(m_myData->name, id, this);
            if (state) m_stateMachine.RegisterState(std::move(state), id);
        }
        m_appliedStateIDs = m_myData->stateIDs;
        if (!m_appliedStateIDs.empty())
            m_stateMachine.RequestChangeState(m_appliedStateIDs.front());
    }

    m_considerations[(int)Consideration::Hungry] = 0.5f;
    m_considerations[(int)Consideration::Fatigue] = 0.2f;
    m_considerations[(int)Consideration::Threat] = 0.5f;
    // プレイヤーとの距離
    auto dis = (m_targetPlayer->GetPosition() - GetPosition());
    m_considerations[(int)Consideration::Distance] = dis.Length();
    // プレイヤーとの角度
    auto forward = GetForward();
    dis.y = 0.0f;
    forward.y = 0.0f;
    if (dis.LengthSquared() > 0.000001f &&
        forward.LengthSquared() > 0.000001f)
    {
        dis.Normalize();
        forward.Normalize();
        m_considerations[(int)Consideration::Angle] = dis.Dot(forward);
    }
    else
    {
        m_considerations[(int)Consideration::Angle] = 1.0f;
    }
    m_considerations[(int)Consideration::PlayerIsAttack] = m_targetPlayer->IsAttacking();

    m_moveCooldown = std::max(0.0f, m_moveCooldown - elapsedTime);
    Actor::Update(elapsedTime, gameContext, camera);

    // A pending move is only valid while Brain is requesting the transition.
    if (!m_stateMachine.IsState(StateID::Brain))
        TrashMoveRequest();
}