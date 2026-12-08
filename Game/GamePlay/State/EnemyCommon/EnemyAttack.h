#pragma once
#include "EnemyState.h"

class Enemy;

// ひるみ状態
class EnemyAttack : public EnemyState
{
public:

	EnemyAttack(Enemy* owner);
	~EnemyAttack() override;

	void Enter() override;
	void Update(const GameContext& gameContext, float elapsedTime) override;
	void Render(const GameContext& gameContext, const SimpleMath::Matrix& view) override;
	void RenderText([[maybe_unused]] const GameContext& gameContext, [[maybe_unused]] const SimpleMath::Matrix& view) {};

	void Exit() override;

	virtual bool CanChanged() override { return true; };

private:

	bool m_setValidAttack = false;	// 攻撃を有効化したか

};

