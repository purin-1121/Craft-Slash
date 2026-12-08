#include "pch.h"
#include "Common/Manager/Resources/JsonDataManager.h"
#include "Common/Collider/ColliderDataApply.h"
#include "Game/GamePlay/Enemy/Enemy.h"
#include "Game/GamePlay/Actor/Player.h"
#include "BossAttack.h"
#include "BossChase.h"
#include "BossBrain.h"
#include "Game/GamePlay/Data/BossAttackData.h"

BossAttack::BossAttack(Enemy* owner, const std::vector<BossAttackData>& data)
	: BossState(owner, "Attack")
	, m_data{data}
{
    CreateAttackMethod();
    m_reloadSubscription = JsonDataManager<BossAttackData>::GetInstance().SubscribeReload([this] { ApplyData(); });
}

BossAttack::~BossAttack()
{
	m_isCharge = false;
}

void BossAttack::Enter()
{
	m_owner->SetVelocity(DirectX::SimpleMath::Vector3::Zero);

	// 攻撃選択
	m_currentAttack = SelectAttack();

	// 選択した攻撃を開始
	if (m_currentAttack)
	{
		m_currentAttack->Enter();
	}
	else
	{
		m_owner->GetStateMachine()
			.RequestChangeState<BossBrain>();
	}
}

void BossAttack::Update(const GameContext& gameContext, float elapsedTime)
{
	gameContext;
	
	if (!m_currentAttack)
		return;

	// 現在の攻撃を実行
	m_currentAttack->Update(
		gameContext,
		elapsedTime);

	// 攻撃終了？
	if (m_currentAttack->IsFinished())
	{
		m_currentAttack->Exit();

		m_currentAttack = nullptr;
		m_owner->GetStateMachine()
			.RequestChangeState<BossBrain>();
	}
}

void BossAttack::Render(const GameContext& gameContext, const SimpleMath::Matrix& view)
{
	gameContext;
	view;
	Draw::GetInstance().DrawModel(gameContext, m_owner->GetWorldMatrix(), view, ObjectLib::GetModel(m_owner->GetData()->name));

}

void BossAttack::Exit()
{
	if(m_currentAttack)
		m_currentAttack->Exit();

	m_owner->AttackOff();
	m_owner->SetBeforID(StateID::Attack);
}

bool BossAttack::CanUseAttack(const BossAttackData& data) const
{
	const float hpRate = static_cast<float>(m_owner->GetHP()) / m_owner->GetData()->maxHp;
	auto direction = m_owner->GetPlayerPos() - m_owner->GetPosition();
	direction.y = 0.0f;
	const float distance = direction.Length();
	return hpRate >= data.minHpRate && hpRate <= data.maxHpRate
		&& distance >= data.minDistance && distance <= data.maxDistance
		&& (!data.isOnce || !m_executeAttacks.contains(data.attackID))
		&& m_attacks.contains(data.attackID);
}

bool BossAttack::HasAvailableAttack() const
{
	return std::any_of(m_data.begin(), m_data.end(),
		[this](const BossAttackData& data) { return CanUseAttack(data); });
}

BossAttackBase* BossAttack::SelectAttack()
{
	// 攻撃候補
	std::vector<BossAttackData> candidate{};
	int s = static_cast<int>(m_data.size());
	candidate.reserve(s);

	for (const auto& data : m_data)
	{
		if (!CanUseAttack(data))
		{
			continue;
		}

		// 候補に追加
		candidate.push_back(data);
	}

	// 優先順位順に並び替え
	if (!candidate.empty())
	{
		std::sort(candidate.begin(), candidate.end(),
			[](BossAttackData a, BossAttackData b) {return a.priority > b.priority; });

		// 最優先の攻撃を取得
		BossAttackData selected = candidate.front();

		// 選択された攻撃が一度きりなら実行済みにする
		if (selected.isOnce)
		{
			m_executeAttacks.insert(selected.attackID);
		}

		return GetAttack(candidate.begin()->attackID);
	}
	else
	{
		return nullptr;
	}

}

BossAttackBase* BossAttack::GetAttack(const std::string& id)
{
	return m_attacks.at(id).get();
}

void BossAttack::CreateAttackMethod()
{
	for (auto& method : m_data)
	{
		if (m_attacks.contains(method.attackID)) continue;
        if (method.attackID == "Slash") m_attacks[method.attackID] = std::make_unique<SlashAttack>(m_owner);
		if (method.attackID == "Charge") m_attacks[method.attackID] = std::make_unique<ChargeAttack>(m_owner);
		if (method.attackID == "Dash") m_attacks[method.attackID] = std::make_unique<DashAttack>(m_owner);
	}
}

void BossAttack::ApplyData()
{
    m_data = JsonDataManager<BossAttackData>::GetInstance().GetDataList(m_owner->GetData()->name);
    // Keep the executing attack alive; updated candidates are used at next selection.
    CreateAttackMethod();
}