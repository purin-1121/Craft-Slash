#include "pch.h"
#include "Common/Manager/Resources/JsonDataManager.h"
#include "Common/Collider/ColliderDataApply.h"
#include "BossBrain.h"
#include "Game/GamePlay/Data/BossMoveData.h"
#include "Game/GamePlay/Enemy/Enemy.h"
#include "Game/GamePlay/Actor/Player.h"
#include "BossChase.h"
#include "BossIdle.h"
#include "Game/GamePlay/Data/BossAlgorithmData.h"

BossBrain::BossBrain(Enemy* owner)
	: BossState(owner, "Attack")
	, m_notChoice{}
{
	ApplyData();
    m_reloadSubscription = JsonDataManager<BossAlgorithmData>::GetInstance().SubscribeReload([this] { ApplyData(); });
}

BossBrain::~BossBrain()
{
}

void BossBrain::Enter()
{
	// 止める
	m_owner->SetVelocity(DirectX::SimpleMath::Vector3::Zero);
	// 項目の状態を取得
	m_notChoice = false;
}

void BossBrain::Update(const GameContext& gameContext, float elapsedTime)
{
	m_owner->GetStateMachine().AddTimer(elapsedTime);

	// ある程度時間がたったらもう一度データを取得する
	if (m_owner->GetStateMachine().GetTimer() > REACQUISITION && m_notChoice)
	{
		m_owner->GetStateMachine().ResetTimer();
		return;
	}

	gameContext;
	if (TryRequestMove())
		return;

	if (!m_data)
	{
		m_owner->GetStateMachine().RequestChangeState<BossChase>();
		return;
	}

	// 次のステートの候補ID
	std::pair<float, StateID> first = { 0.0f, StateID::Idle };
	std::pair<float, StateID> second = { 0.0f, StateID::Idle };

	const auto& conde = m_owner->GetConsiderations();

	for (auto& action : m_data->actionMap)
	{
		// スコアを計算
		float score = CalcActionScore(action.targetConsideration, m_data->responceCurve, conde, m_data->minMax);
		// 候補と比較して大きかったら上書き
		if (first.first < score)
		{
			second = first;
			first = { score, action.actionID };
		}
		else if(second.first < score)
			second = { score, action.actionID };
	};

	// 第一候補が前回と違ったらそのまま移行
	if (first.second != m_owner->GetBeforID())
	{
		m_owner->GetStateMachine().RequestChangeState(first.second);
	}
	// 第二候補がスコアの下限を超えていたら移行
	else if (second.first > LIMIT_SCORE)
	{
		m_owner->GetStateMachine().RequestChangeState(second.second);
	}
	// いなかったらしばらく待機状態に
	else
	{
		if(!m_notChoice)
		{	
			m_owner->PlayAnimation(m_owner->GetIdleAnimationName());
			m_owner->SetVelocity(DirectX::SimpleMath::Vector3::Zero);
			m_notChoice = true;
		}
	}
}

void BossBrain::Render(const GameContext& gameContext, const SimpleMath::Matrix& view)
{
	gameContext;
	view;
	Draw::GetInstance().DrawModel(gameContext, m_owner->GetWorldMatrix(), view, ObjectLib::GetModel(m_owner->GetData()->name));

}

void BossBrain::Exit()
{
	m_owner->SetBeforID(StateID::Brain);
}

// 移動リクエストがあるか確認後、移動
bool BossBrain::TryRequestMove()
{
    // 行動データもしくは移動準備ができていない場合は移動しない
    if (!m_data || !m_owner->IsMoveReady())
        return false;

	// ステートマシーンとステートIDマップを取得
    auto& state = m_owner->GetStateMachine();
    const auto& states = state.GetStatesIDMaps();

	// 移動ステートがない場合は移動しない
    if (!states.contains(StateID::Move))
        return false;

	// プレイヤーが攻撃中かどうか
    const bool playerAttacking = m_owner->GetConsiderations()[static_cast<int>(Consideration::PlayerIsAttack)] > 0.0f;
	// プレイヤーの位置を取得、水平方向のみに
    auto toPlayer = m_owner->GetPlayerPos() - m_owner->GetPosition();
    toPlayer.y = 0.0f;
	// プレイヤーとの距離を取得、0に近い場合は移動しない
    const float distance = toPlayer.Length();
    if (distance <= 0.0001f)
        return false;
	// プレイヤーの方向を正規化
    toPlayer /= distance;

	// 移動データを取得、ない場合は移動しない
    const auto* data = JsonDataManager<BossMoveData>::GetInstance().GetData(m_owner->GetData()->name);
    if (!data)
        return false;

	// ------ 最適な移動ルールを探す ------ //

    const MoveRule* best = nullptr;
    bool bestIsSideMove = false;
    MoveRequest request{};
	// プレイヤーの右方向を計算
    const SimpleMath::Vector3 right{toPlayer.z, 0.0f, -toPlayer.x};

	// 移動ルールを順番に確認
    for (const auto& rule : m_data->moveRules)
    {
		// 移動ルールの条件を満たしているか確認
        if (distance < rule.minDistance || distance > rule.maxDistance ||	// 距離が範囲内か		
			(rule.requiresPlayerAttack && !playerAttacking))				// プレイヤーが攻撃中であることが必要な場合は確認
            continue;

		// 移動方向の優先度を確認
        const bool isLeft = rule.direction == "LeftRelativeToPlayer";
        const bool isRight = rule.direction == "RightRelativeToPlayer";
        const bool preferredSide = m_preferLeft ? isLeft : isRight;

		// すでに最適な移動ルールが見つかっていて、今回のルールが優先度が低い場合はスキップ
        if (best && (rule.priority < best->priority ||									 // 最適候補よりも優先度が低い
            (rule.priority == best->priority && !(bestIsSideMove && preferredSide))))	 // 最適候補が左右移動で、今回のルールが優先度が低い場合
            continue;

		// 移動プロファイルを取得、ない場合または移動時間が0以下の場合はスキップ
        const auto* profile = data->FindProfile(rule.moveProfile);
        if (!profile || profile->durationSeconds <= 0.0f)
            continue;

		// 移動距離を計算、距離が0以下の場合はスキップ
        const float moveDistance = profile->distance > 0.0f
            ? profile->distance
			: profile->speed * profile->durationSeconds;	// 移動距離 = 移動速度 * 移動時間
        if (moveDistance <= 0.0f)
            continue;

		// 移動方向を計算
        SimpleMath::Vector3 direction;
        if (rule.direction == "AwayFromPlayer")
            direction = -toPlayer;
        else if (isLeft)
            direction = -right;
        else if (isRight)
            direction = right;
        else
            continue;

		// 最適な移動ルールを更新
        best = &rule;
        bestIsSideMove = isLeft || isRight;
        request.direction = direction;
        request.distance = moveDistance;
        request.duration = profile->durationSeconds;
        request.cooldownSeconds = std::max(0.0f, profile->cooldownSeconds);
    }

	// 最適な移動ルールが見つからなかった場合は移動しない
    if (!best)
        return false;

	// 移動リクエストを送信して、移動ステートに遷移
    m_owner->RequestMove(request);
    state.RequestChangeState(StateID::Move);
	// 最適な移動ルールが左右移動の場合は、次回の優先方向を反転させる
    if (bestIsSideMove)
        m_preferLeft = !m_preferLeft;

    return true;
}

void BossBrain::ApplyData()
{
    m_data = JsonDataManager<BossAlgorithmData>::GetInstance().GetData(m_owner->GetData()->name);
}