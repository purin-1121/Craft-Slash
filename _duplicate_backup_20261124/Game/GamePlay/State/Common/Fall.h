//--------------------------------------------------------------------------------------
// File: Fall.h
//
// おちている状態
//
// Date: 2026.4.21
// Author: Mizuki Takayasu
//--------------------------------------------------------------------------------------


#pragma once
#include "Game/GamePlay/State/State.h"

class Fall :public State<GameObject>
{

public:

	// 落下最高速度
	static constexpr float FALL_SPEED = 0.8f;

public:

	Fall (GameObject* owner);
	~Fall () override;

	void Enter() override;
	void Update(const GameContext& gameContext, float elapsedTime) override;
	void Render(const GameContext& gameContext, const SimpleMath::Matrix& view) override;
	void RenderText([[maybe_unused]] const GameContext& gameContext, [[maybe_unused]] const SimpleMath::Matrix& view) {};
	void Exit() override;


};

