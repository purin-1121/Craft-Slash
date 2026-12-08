#pragma once
#include "Common/Manager/Resources/JsonReloadSignal.h"
#include "BossState.h"
#include "Game/GamePlay/Data/BossAlgorithmData.h"
#include <unordered_set>

class Enemy;

// 行動を考えるクラス
class BossBrain : public BossState
{
public:

	BossBrain(Enemy* owner);
	~BossBrain() override;

	void Enter() override;
	void Update(const GameContext& gameContext, float elapsedTime) override;
	void Render(const GameContext& gameContext, const SimpleMath::Matrix& view) override;
	void Exit() override;

	virtual bool CanChanged() override { return true;};

private:

	// algorithmデータ
	const BossAlgorithmData* m_data;
	// 思考開始時の項目
	std::array<float, (int)Consideration::All>* m_consides;
	// 行動選択できなかったか
	bool m_notChoice;

	// 行動をする最低スコア
	static constexpr float LIMIT_SCORE = 0.65f;
	// もう一度データを取得するまでの時間
	static constexpr float REACQUISITION = 3.0f;

private:

    bool TryRequestMove();
    bool m_preferLeft = true;
    void ApplyData();
    JsonReloadSubscription m_reloadSubscription;
};


