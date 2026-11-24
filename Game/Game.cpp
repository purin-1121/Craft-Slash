//
// Game.cpp
//

#include "pch.h"
#include "Game.h"
#include "GamePlay/GamePlay.h"
#include "Common/Manager/DataManager.h"
#include "Common/Draw/ShaderManager.h"
#include "Common/Draw/ShadowRenderer.h"
#include "Result/Result.h"
#include "Title/Title.h"
#include "Common/Manager/StorageManager.h"
#include "Croutine/Croutine.h"
#include "Lib/CameraManager.h"


extern void ExitGame() noexcept;

using namespace DirectX;

using Microsoft::WRL::ComPtr;

Game::Game() noexcept(false)
    : m_gameContext{}
    , m_renderingContext{}
    , m_sky{}
    , m_fadeFc{}
    , m_transition{}
{
    m_deviceResources = std::make_unique<DX::DeviceResources>();
    //m_gamePlay = std::make_unique<GamePlay>();
    // TODO: Provide parameters for swapchain format, depth/stencil format, and backbuffer count.
    //   Add DX::DeviceResources::c_AllowTearing to opt-in to variable rate displays.
    //   Add DX::DeviceResources::c_EnableHDR for HDR10 display.
    m_deviceResources->RegisterDeviceNotify(this);
}

// Initialize the Direct3D resources required to run.
void Game::Initialize(HWND window, int width, int height)
{
    m_deviceResources->SetWindow(window, width, height);

    m_deviceResources->CreateDeviceResources();
    CreateDeviceDependentResources();

    m_deviceResources->CreateWindowSizeDependentResources();
    CreateWindowSizeDependentResources();

    // 入力トラッカーの作成
    m_keyboardTracker = std::make_unique<Keyboard::KeyboardStateTracker>();
    m_mouseTracker = std::make_unique<Mouse::ButtonStateTracker>();

    // 空マネージャの作成
    m_sky = std::make_unique<SkyManager>();

    // ゲームコンテキスト作成
    m_gameContext = std::make_unique<GameContext>(
        m_timer,
        *m_deviceResources,
        *m_keyboardTracker,
        *m_mouseTracker,
        *m_states,
        *m_sky
    );

    m_sky->Initialize(*m_gameContext);

    // ---- シングルトンクラスの初期化 ---- //
    Random::Initialize();
    DataManager::GetInstance();
    StorageManager::GetInstance();
    Draw::CreateInstance();
    ResourceManager::GetInstance().Initialize(m_deviceResources->GetD3DDevice());
    Croutine::GetInstace();
    ShaderManager::GetInstance()->CreateResources(m_gameContext->deviceResources.GetD3DDevice());
    ShadowRenderer::GetInstance()->Initialize(m_gameContext->deviceResources.GetD3DDevice());
    
    // Physics uses a 1/60-second step, so update the entire simulation at 60 Hz.
    // StepTimer accumulates real time; rendering remains independent of updates.
    m_timer.SetFixedTimeStep(true);
    m_timer.SetTargetElapsedSeconds(1.0 / 60.0);

    Draw::GetInstance();
    Draw::GetInstance().Initielize(m_gameContext->deviceResources.GetD3DDeviceContext());
    Draw::GetInstance().SetRenderingContext(
        m_proj,
        *m_effect,
        m_inputLayout,
        *m_spriteBatch,
        *m_spriteFont,
        *m_batch
    );

    // ---- シーンの登録・作成 ---- //
    auto sm = SceneManager::GetInstanse();
    sm->RegisterScene<Title>("Title", *m_gameContext.get());
    sm->RegisterScene<GamePlay>("GamePlay", *m_gameContext.get());
    sm->RegisterScene<Result>("Result", *m_gameContext.get());
    sm->SetStartScene("GamePlay");
    // 初期化
    sm->Initialize();
    m_presentationTimer.ResetElapsedTime();
}

#pragma region Frame Update
// Executes the basic game loop.
void Game::Tick()
{
    m_timer.Tick([&]()
    {
        Update(m_timer);
    });

    // This timer uses real frame time rather than the fixed simulation step.
    m_presentationTimer.Tick([&]()
    {
        SceneManager::GetInstanse()->UpdatePresentation(
            static_cast<float>(m_presentationTimer.GetElapsedSeconds()));
    });

    Render();
}

// Updates the world.
void Game::Update(DX::StepTimer const& timer)
{
    float elapsedTime = float(timer.GetElapsedSeconds());

    // TODO: Add your game logic here.

    // Fixed-step elapsed time measures the update rate, not the render FPS.
    std::wstring title =
    std::wstring(g_szAppName) +
    L" Update Hz: " +
    std::to_wstring(static_cast<int>(std::ceil(1.0f / elapsedTime)));

    SetWindowTextW(m_deviceResources->GetWindow(), title.c_str());

    // キー入力を取得
    auto key = Keyboard::Get().GetState();
    auto mouse = Mouse::Get().GetState();
    m_keyboardTracker->Update(key);
    m_mouseTracker->Update(mouse);

    // 空の更新
    m_sky->Update(*m_gameContext, elapsedTime);

    auto sceneManager = SceneManager::GetInstanse();
    // 初回起動時は隠すシーンがないため、開始シーンをすぐに作成する。
    if (!sceneManager->HasCurrentScene())
        sceneManager->CommitSceneChange(*m_gameContext);

    // 切り替え要求を見つけたらFactoryに作らせ、Gameが所有する。
    if (!m_transition && sceneManager->HasPendingSceneChange())
        m_transition = m_fadeFc.CreateFade(m_deviceResources->GetD3DDevice());

    if (m_transition)
    {
        // 黒画面を表示できたら、次のシーンを作成・初期化する。
        if (m_transition->CanChangeScene())
        {
            sceneManager->CommitSceneChange(*m_gameContext);

            // 新しいシーンを表示するため、黒を透明に戻し始める。
            m_transition->BeginFadeIn();
        }

        // フェードの不透明度を更新する。
        m_transition->Update(elapsedTime);

        // フェードが完了したら解放する。
        if (m_transition->IsFinished())
            m_transition.reset();
    }

    // フェード中も更新し、カメラ・モデル・UIの描画準備を行う。
    sceneManager->Update(elapsedTime);

    CameraManager::GetInstance().UpdateEffect(elapsedTime);
}
#pragma endregion

#pragma region Frame Render
// Draws the scene.
void Game::Render()
{
    // Don't try to render anything before the first Update.
    if (m_timer.GetFrameCount() == 0)
    {
        return;
    }

    Clear();

    m_deviceResources->PIXBeginEvent(L"Render");

    // TODO: Add your rendering code here.

    SceneManager::GetInstanse()->Render();

    // シーンとUIを描いた上からフェードを重ねる。バッファ更新と描画はDrawが担当する。
    if (m_transition)
        m_transition->Draw(m_deviceResources->GetD3DDeviceContext(), *m_states);

    // Show the new frame.
    m_deviceResources->Present();
}

// Helper method to clear the back buffers.
void Game::Clear()
{
    m_deviceResources->PIXBeginEvent(L"Clear");

    // Clear the views.
    auto context = m_deviceResources->GetD3DDeviceContext();
    auto renderTarget = m_deviceResources->GetRenderTargetView();
    auto depthStencil = m_deviceResources->GetDepthStencilView();

    context->ClearRenderTargetView(renderTarget, Colors::CornflowerBlue);
    context->ClearDepthStencilView(depthStencil, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    context->OMSetRenderTargets(1, &renderTarget, depthStencil);

    // Set the viewport.
    const auto viewport = m_deviceResources->GetScreenViewport();
    context->RSSetViewports(1, &viewport);

    //SceneManager::GetInstanse()->Finalize();

    m_deviceResources->PIXEndEvent();
}
#pragma endregion

#pragma region Message Handlers
// Message handlers
void Game::OnActivated()
{
    // TODO: Game is becoming active window.
}

void Game::OnDeactivated()
{
    // TODO: Game is becoming background window.
}

void Game::OnSuspending()
{
    // TODO: Game is being power-suspended (or minimized).
}

void Game::OnResuming()
{
    m_timer.ResetElapsedTime();
    m_presentationTimer.ResetElapsedTime();

    // TODO: Game is being power-resumed (or returning from minimize).
}

void Game::OnWindowMoved()
{
    const auto r = m_deviceResources->GetOutputSize();
    m_deviceResources->WindowSizeChanged(r.right, r.bottom);
}

void Game::OnDisplayChange()
{
    m_deviceResources->UpdateColorSpace();
}

void Game::OnWindowSizeChanged(int width, int height)
{
    if (!m_deviceResources->WindowSizeChanged(width, height))
        return;

    CreateWindowSizeDependentResources();

    // TODO: Game window is being resized.
}

// Properties
void Game::GetDefaultSize(int& width, int& height) const noexcept
{
    // TODO: Change to desired default window size (note minimum size is 320x200).
    width = (int)DataManager::GetInstance()->ScreenX;
    height = (int)DataManager::GetInstance()->ScreenY;
}
#pragma endregion

#pragma region Direct3D Resources
// These are the resources that depend on the device.
void Game::CreateDeviceDependentResources()
{
    auto device = m_deviceResources->GetD3DDevice();
    auto context = m_deviceResources->GetD3DDeviceContext();

    // コモンステートの作成
    m_states = std::make_unique<CommonStates>(device);

    // TODO: Initialize device dependent ObjectLib here (independent of window size).
    EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");

    // モデルの読み込み
    ObjectLib::CreateResources(device, fx);
    ObjectLib::m_animatedModels;

    // プリミティブバッチの作成
    m_batch = std::make_unique<PrimitiveBatch<VertexPositionColor>>(context);

    // エフェクトの作成
    m_effect = std::make_unique<BasicEffect>(device);
    m_effect->SetVertexColorEnabled(true);

    // 入力レイアウトの作成
    void const* shaderByteCode;
    size_t byteCodeLength;
    m_effect->GetVertexShaderBytecode(&shaderByteCode, &byteCodeLength);

    DX::ThrowIfFailed(
        device->CreateInputLayout(
            VertexPositionColor::InputElements,
            VertexPositionColor::InputElementCount,
            shaderByteCode, byteCodeLength,
            m_inputLayout.GetAddressOf()
        )
    );

    // スプライトバッチ、スプライトのフォントの初期設定
    m_spriteBatch = std::make_unique<SpriteBatch>(context);
    m_spriteFont = std::make_unique<SpriteFont>(device, L"Resources/Fonts/myfont.spritefont");

    // ---- スカイボックスの初期設定 ---- //
    Draw::GetInstance().InitSkyBox(m_deviceResources.get());
}

// Allocate all memory resources that change on a window SizeChanged event.
void Game::CreateWindowSizeDependentResources()
{
    // TODO: Initialize windows-size dependent ObjectLib here.
    // 画面サイズを取得する
    int w, h;
    GetDefaultSize(w, h);

    // 射影行列の作成
    m_proj = SimpleMath::Matrix::CreatePerspectiveFieldOfView(
        // 画角　　　　　　　　　　アスペクト比
        XMConvertToRadians(45.0f), static_cast<float>(w) / static_cast<float>(h),
        // Near Far
        0.1f, 100.0f);

    Draw::GetInstance().SetSkyBoxProj(m_proj);
}

void Game::OnDeviceLost()
{
    // デバイスを失ったら、トランジションのGPUリソースも解放する。
    if (m_transition) m_transition->ReleaseResources();
    // TODO: Add Direct3D resource cleanup here.
    Draw::GetInstance().ResetSkyBox();
}

void Game::OnDeviceRestored()
{
    CreateDeviceDependentResources();

    // デバイス復旧後、進行中のフェードに必要なGPUリソースを作り直す。
    if (m_transition)
        m_transition->CreateResources(m_deviceResources->GetD3DDevice(), L"DefaultTransitionPS.cso");

    CreateWindowSizeDependentResources();
}
#pragma endregion
