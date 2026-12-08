#pragma once
#include <d3d11.h>
#include <wrl/client.h>
#include <CommonStates.h>

// フェードの時間管理と、シェーダー・定数バッファを使った全画面描画を担当する。
class SceneTransition
{
public:
    // duration：黒くする／透明に戻す、それぞれ片道にかける秒数。
    explicit SceneTransition(float duration);
    // コンパイル済みシェーダーを読み込み、GPU側の定数バッファを作成する。
    void CreateResources(ID3D11Device* device, const wchar_t* pixelShaderFile);
    // デバイスを失ったときにGPUリソースを解放する。進行状態は保持する。
    void ReleaseResources();
    // 経過秒数から黒の不透明度を計算する。ここではGPUへの設定は行わない。
    void Update(float elapsedTime);
    // 不透明度をPSのb0に設定し、シーンの上に黒い画面を重ねる。
    void Draw(ID3D11DeviceContext* context, DirectX::CommonStates& states);
    // 完全に黒い状態で描画済みなら、Gameにシーン切り替えを許可する。
    bool CanChangeScene() const noexcept;
    // Gameがシーンを切り替えた後に呼び、黒を透明に戻し始める。
    void BeginFadeIn();
    // 透明に戻し終わったか。trueならGameがこのオブジェクトを破棄できる。
    bool IsFinished() const noexcept;

private:
    // FadeOut：黒くする、Covered：黒画面で待つ、FadeIn：透明に戻す、Finished：完了。
    enum class Phase { FadeOut, Covered, FadeIn, Finished };
    // TransitionCommon.hlsliと同じ並び。progressは不透明度、paddingは16バイトに揃える領域。
    struct Constants { float progress; float padding[3]; };
    static_assert(sizeof(Constants) == 16);
    Phase m_phase = Phase::FadeOut;
    // 現在の段階で経過した秒数。
    float m_elapsed = 0.0f;
    float m_duration; // 片道の所要秒数。0以下はコンストラクタで受け付けない。
    // 0なら透明、1なら完全な黒。FadeInでは1から0へ減らす。
    float m_progress = 0.0f;
    // 数値が1になっただけでは切り替えず、黒画面の描画を待つためのフラグ。
    bool m_coveredDrawn = false;
    // このトランジションが所有するGPUリソース。GameはDrawを呼ぶだけでよい。
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_constants;
};
