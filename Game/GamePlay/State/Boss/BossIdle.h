#pragma once
#include "BossState.h"
#include "Message/EventBus.h"

class Boss;

// ひるみ状態
class BossIdle : public BossState
{
public:

	BossIdle(Enemy* owner);
	~BossIdle() override;

	void Enter() override;
	void Update(const GameContext& gameContext, float elapsedTime) override;
	void Render(const GameContext& gameContext, const SimpleMath::Matrix& view) override;
	void RenderText([[maybe_unused]] const GameContext& gameContext, [[maybe_unused]] const SimpleMath::Matrix& view) {};
	void Exit() override;

	virtual bool CanChanged() override { return true; };

};

