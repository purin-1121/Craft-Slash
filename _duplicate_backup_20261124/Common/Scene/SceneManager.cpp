#include "pch.h"

#include "SceneManager.h"
#include "Scene.h"


// 実態宣言
SceneManager* SceneManager::s_sceneManager = nullptr;

// コンストラクタ
SceneManager::SceneManager()
	: m_scenes{}
	, m_pCurrentScene{ nullptr }
{
}

// デストラクタ
SceneManager::~SceneManager()
{
	// 実行中のシーンの終了処理
	if (m_pCurrentScene) m_pCurrentScene->Finalize();

	m_pCurrentScene = nullptr;

	m_scenes.clear();

}

void SceneManager::RequestSceneChange(const std::string& name) {
    // 登録済みシーンへの最初の要求を保存する。Gameが実行するまで別の要求で上書きしない。
    if (m_requestedSceneName.empty() && m_factories.find(name) != m_factories.end())
        m_requestedSceneName = name;
}

void SceneManager::Initialize()
{
	if (m_pCurrentScene) m_pCurrentScene->Initialize();
}

// Gameが決めたタイミングで、保留していたシーン切り替えを実行する。
void SceneManager::CommitSceneChange(GameContext& gameContext){
    // シーン切り替え要求があったら
    if (!m_requestedSceneName.empty()) {
        // 現在のシーンの終了処理を呼ぶ。オブジェクトの破棄は下のunique_ptrへの代入時に行われる。
        if (m_pCurrentScene) m_pCurrentScene->Finalize();
        
        // シーンを作成
        m_pCurrentScene = m_factories[m_requestedSceneName](gameContext);
        
        // 初期化
        m_pCurrentScene->Initialize();
        
        // 実行済みの要求を消し、同じシーンへの切り替えを繰り返さないようにする。
        m_requestedSceneName.clear();
    }

}

// シーンの更新だけを行う。要求があっても、ここでは即座に切り替えない。
void SceneManager::Update(float elapsedTime)
{
    if (m_pCurrentScene) m_pCurrentScene->Update(elapsedTime);
}

// 描画処理
void SceneManager::Render()
{
	// シーンの描画処理
	if (m_pCurrentScene) m_pCurrentScene->Render();
}

void SceneManager::UpdatePresentation(float elapsedTime)
{
    if (m_pCurrentScene) m_pCurrentScene->UpdatePresentation(elapsedTime);
}

void SceneManager::Finalize()
{
	m_pCurrentScene = nullptr;
	m_scenes.clear();
}

// 開始シーンの設定
void SceneManager::SetStartScene(const std::string& startSceneName)
{
	RequestSceneChange(startSceneName);
}


void SceneManager::EachSceneCreateResources([[maybe_unused]] ID3D11Device1* device, [[maybe_unused]] EffectFactory& fx)
{

}

