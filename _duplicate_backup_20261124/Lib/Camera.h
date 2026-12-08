#pragma once
#include "Common/Collider/CollisionManager.h" 

class Camera
{
public:

	// カメラの追従パターン
	enum class ChasePatern
	{
		None,	// 追従しない
		Pos,	// 位置だけ
		Angle,	// 角度だけ
		Object	// 位置も角度も
	};

public:

	Camera(int windowWidth, int windowHeight);

	void Update(float elapsedTime, Mouse::State mouseState, float deltaX, float deltaY);
	void Render();

	float GetDistanceScale() const { return m_distanceScale; }
	void SetDistanceScale(float scale);

	SimpleMath::Matrix GetCameraView() { return m_view; }
	float GetAngleX() { return m_xTmp + 90.0f; };
	float GetAngleY() { return m_yTmp * MOVE; };
	// カメラが向いている水平方向のベクトルを取得
	SimpleMath::Vector3 GetForward();
	// カメラのクオータニオンを取得
	SimpleMath::Quaternion GetRotation() const;
	void SetWindowSize(int windowWidth, int windowHeight);
	// 射影行列を作るために必要なパラメータを返す関数
	SimpleMath::Vector3 GetEye() { return m_eye; }
	SimpleMath::Vector3 GetTarget() { return m_target; }
	SimpleMath::Vector3 GetUp() { return m_up; }

	// 演出時の回転量設定
	void EffectingRot(SimpleMath::Quaternion rot);
	// 追従先を変えずに演出中のカメラ位置と回転を反映する
	void SetEffectPose(const SimpleMath::Vector3& position, const SimpleMath::Quaternion& rotation);

	// 動けるかの設定
	void SetMove(bool flag) { m_canMove = flag; }

	// 追従する場所とパターンを設定
	void SetChasePos(SimpleMath::Vector3 pos, ChasePatern chasePatern = ChasePatern::None) 
	{ m_chasePos = pos, m_chase = chasePatern, m_startPos = m_eye; }
	// 法線ベクトルの設定
	void SetNormalVec(SimpleMath::Vector3 normal) { m_chaseNormal = normal; }
	// カメラからレイを飛ばす
	LineCollider ScreenPointToRay(SimpleMath::Vector2 screenPos, SimpleMath::Matrix proj, float screenWidth, float screenHeight);


protected:

	// カメラの距離
	static const SimpleMath::Vector3 DEFAULT_CAMERA_DISTANCE;
	float m_distanceScale = 1.0f;

	//　カメラの動く倍率
	static constexpr float MOVE = 5.0f;;
	static constexpr float SCROLL_MULTIPLIERS = 1.0f;

	// 横回転
	float m_yAngle, m_yTmp;

	// 縦回転
	float m_xAngle, m_xTmp;

	// 演出用の角度
	SimpleMath::Quaternion m_rotation = SimpleMath::Quaternion::Identity;

	// ドラッグされた座標
	int m_x, m_y;
	float m_sx, m_sy;

	// マウスのホイール
	float m_scrollWheelValue = 0.0f;

	// ビュー行列作成用の変数
	SimpleMath::Vector3 m_eye;	// 視点
	SimpleMath::Vector3 m_target;	// 
	SimpleMath::Vector3 m_up;

	// マウストラッカー
	Mouse::ButtonStateTracker m_tracker;

	// ビュー行列
	SimpleMath::Matrix m_view;

	// 追従するオブジェクトの位置, 法線ベクトル
	SimpleMath::Vector3 m_chasePos;
	SimpleMath::Vector3 m_chaseNormal;

	// 追従パターン
	Camera::ChasePatern m_chase;

	// 追従し始めるまでの位置
	SimpleMath::Vector3 m_startPos;

	// 自分の意志で動けるか
	bool m_canMove = true;

protected:

	// 行列の生成
	void Motion(int x, int y);
	// ゲームプレイカメラ
	void GameCamera(Mouse::State state, float deltaX, float deltaY);

};

