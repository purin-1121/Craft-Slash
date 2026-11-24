//====================================================//
// ファイル名   : DrawSystem.h
// 作成者       : 高安瑞貴
//
// 概要 : 物理挙動を管理する名前空間
//====================================================//

#pragma once

#include <memory>
#include <vector>

//====================================================//
// インクルードファイル
//====================================================//

//====================================================//
// 宣言
//====================================================//
struct GameContext;
class GameObject;
class Camera;

class DrawSystem
{

public:

	void Render(const GameContext& gameContext, Camera & camera);
	void RenderText();

	
	// 深度順に並び替え
	void SortDepth(Camera& camera);
	// 描画範囲の中心と半径を設定する
	void SetOriginAndRadius(const SimpleMath::Vector3& origin) { m_rendOrigin = origin; };

	// オブジェクトの登録
	void RegisterObject(GameObject* object) { m_objects.push_back(object); };
	// オブジェクトの解除
	void UnRegisterObject(GameObject* object);
	// オブジェクトの登録
	std::vector<GameObject*>& GetObjects() { return m_objects; }

	~DrawSystem() = default;

	static DrawSystem* GetInstance()
	{
		if (s_drawSystem == nullptr)
		{
			s_drawSystem.reset(new DrawSystem);
		}

		return s_drawSystem.get();
	}

	static DrawSystem& GetRefarence()
	{
		if (s_drawSystem == nullptr)
		{
			s_drawSystem.reset(new DrawSystem);
		}

		return *s_drawSystem.get();
	}

	static void Dispose()
	{
		s_drawSystem.reset();
	}


private:

	std::vector<GameObject*> m_objects;	// 実行するオブジェクト

	static std::unique_ptr<DrawSystem> s_drawSystem;

	// 描画中心地点
	SimpleMath::Vector3 m_rendOrigin;
	// 描画半径
	static constexpr float REND_RADIUS = 25.0f;

	DrawSystem() :m_objects{}, m_rendOrigin{} {};

	
};