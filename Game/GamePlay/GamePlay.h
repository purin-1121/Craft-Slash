#pragma once

#include "Common/Scene/Scene.h"
#include "Common/UI/Canvas.h"
#include "Common/UI/Text.h"
#include "Factory/ObjectFactory.h"
#include "Game/GamePlay/GameState.h"
#include "Game/GamePlay/Maps/EditManager.h"
#include "Game\GamePlay\GameObject\GameObjectManager.h"
#include "Item/InventryMenu.h"
#include "Message/EventBus.h"
#include "HitStop.h"



class GamePlay : public Scene, public InputGroup
{

public:

	// カメラとオブジェクトの距離
	static constexpr float CAMERA_DISTANCE = 2.0f;

public:

	GamePlay(const GameContext& gameContext);
	~GamePlay();

	void Initialize() override;
	void Update(float elapsedTime) override;
	void UpdatePresentation(float elapsedTime) override;
	void Render() override;
	void Finalize() override;

	bool CanPlayed() {
		return m_gameState != GameState::Pause &&
			m_gameState != GameState::Inventry &&
			m_gameState != GameState::Edit &&
			m_gameState != GameState::Clear;
	}

	bool OnInputAccept(Message::InputEvent input) override;

private:

	// システムボタンの大きさ
	static constexpr SimpleMath::Vector3 BUTTON_SIZE = { 400, 100, 1 };
	// システムUIの開始位置
	static constexpr SimpleMath::Vector3 CANVAS_START_POS = SimpleMath::Vector3{ 0.0f, -DataManager::ScreenY, 0.0f };

	// ---- イベントID ---- //
	SubsprictionID m_pauseSubscriptionID;	// ポーズ
	SubsprictionID m_editSubscriptionID;	// エディット
	SubsprictionID m_rendSubscriptionID;	// 描画
	SubsprictionID m_inventrySubscriptionID;// インベントリ
	SubsprictionID m_clearSubscriptionID;	// クリア
	SubsprictionID m_failSubscriptionID;	// 失敗
	SubsprictionID m_changeStateID;			// ステート変更
	SubsprictionID m_hitStopID;				// ヒットストップ

	// ----- テキスト ----- //
	// タイムテキスト
	Text m_timeText;

	// ---- ボタン ---- //
	std::unique_ptr<FunctionButton> m_toTitleButton;
	std::unique_ptr<FunctionButton> m_replayButton;
	std::unique_ptr<FunctionButton> m_endButton;

	// ゲームオブジェクトマネージャ
	GameObjectManager m_gameObjectManager;
	// エディットマネージャ
	EditManager m_editManager;
	
	// ----- キャンバス ----- //
	Canvas m_gamePlayCanvas;
	Canvas m_PauseCanvas;
	Canvas m_clearCanvas;
	Canvas m_failCanvas;

	// ポーズキャンバスの位置
	SimpleMath::Vector3 m_pauseTargetPos;
	// クリアキャンバスの位置
	SimpleMath::Vector3 m_clearTargetPos;
	SimpleMath::Vector3 m_failTargetPos;

	// ポーズ中
	bool m_isPause;
	// 描画状態
	RendState m_rendState;
	// ゲーム状態
	GameState m_gameState;
	// インベントリ
	std::unique_ptr<InventryMenu> m_inventryMenu;
	// ゲームの速度倍率
	float m_multiElapsed;
	// フレーム速度
	float m_elapsedTime;
	// ヒットストップ
	HitStop m_hitStop;

	// ---- キャンバスの設定 ---- //
	void CreateGamePlayCanvas();
	void CreatePauseCanvas();
	void CreateClearCanvas();
	void CreateFailCanvas();

	// ---- イベントの設定 ---- //
	void SetEvent();

	// ---- 共通UIの作成 ---- //
	void CreateCommonUI(Canvas& canvas, SimpleMath::Vector3& targetPos);
};

