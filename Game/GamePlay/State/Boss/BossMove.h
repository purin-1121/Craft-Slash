#pragma once
#include "Common/Manager/Resources/JsonReloadSignal.h"
#include "BossState.h"
#include <optional>
#include "Game/GamePlay/Enemy/Enemy.h"

class Enemy;

// ひるみ状態
class BossMove : public BossState
{
public:

	BossMove(Enemy* owner);
	~BossMove() override;

	void Enter() override;
	void Update(const GameContext& gameContext, float elapsedTime) override;
	void Render(const GameContext& gameContext, const SimpleMath::Matrix& view) override;
	void Exit() override;

	virtual bool CanChanged() override { return true; }

private:

	// 現在の移動リクエストデータ
	std::optional<MoveRequest> m_currentMove;
};


