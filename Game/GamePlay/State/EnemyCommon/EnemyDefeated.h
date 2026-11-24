#pragma once
#include "EnemyState.h"

class Enemy;

// 追跡状態
class EnemyDefeated : public EnemyState
{
public:

	EnemyDefeated(Enemy* owner);
	~EnemyDefeated() override;

	void Enter() override;
	void Update(const GameContext& gameContext, float elapsedTime) override;
	void Render(const GameContext& gameContext, const SimpleMath::Matrix& view) override;
	void RenderText([[maybe_unused]] const GameContext& gameContext, [[maybe_unused]] const SimpleMath::Matrix& view) {};
	void Exit() override;

	virtual bool CanChanged() override { return true; };

};

