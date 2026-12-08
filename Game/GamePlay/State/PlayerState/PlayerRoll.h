//--------------------------------------------------------------------------------------
// File:public PlayerRoll .h
//
// プレイヤーの回避
//
// Date: 2026.4.21
// Author: Mizuki Takayasu
//--------------------------------------------------------------------------------------


#pragma once
#include "PlayerState.h"
class Player;

class PlayerRoll : public PlayerState
{

public:

	PlayerRoll (Player* owner);
	~PlayerRoll () override;

	void Enter() override;
	void Update(const GameContext& gameContext, float elapsedTime) override ;
	void Render(const GameContext& gameContext, const SimpleMath::Matrix& view) override ;
	void Exit() override ;

	bool OnInputAccept(Message::InputEvent input) override;
	bool CanChanged() override;

private:

	// プレイヤー本来のコライダー
	Collider* m_body;
	// 回避のコライダー
	Collider* m_roll;
	// 回避する向き
	SimpleMath::Vector3 m_vec;
	// 回避始点
	SimpleMath::Vector3 m_start;
	// 回避時間
	static constexpr float ROLL_TIME = 1.0f;
	// 回避する距離
	static constexpr float ROLL_DIS = 1.5f;


};

