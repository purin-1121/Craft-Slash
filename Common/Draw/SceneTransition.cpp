#include "pch.h"
#include "SceneTransition.h"
#include "Common/ReadData.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

using Microsoft::WRL::ComPtr;

SceneTransition::SceneTransition(float duration) : m_duration(duration)
{
    // 所要時間が0以下・NaN・無限大だと正常な進行度を計算できないため拒否する。
    if (!std::isfinite(duration) || duration <= 0.0f)
        throw std::invalid_argument("Transition duration must be positive");
}

void SceneTransition::CreateResources(ID3D11Device* device, const wchar_t* pixelShaderFile)
{
    // VSは全画面用の共通処理、PSはFactoryが指定した見た目の処理を読み込む。
    const auto vs = DX::ReadData(L"TransitionVS.cso");
    const auto ps = DX::ReadData(pixelShaderFile);
    // 読み込んだバイトコードから、GPUで使うシェーダーを作成する。
    DX::ThrowIfFailed(device->CreateVertexShader(vs.data(), vs.size(), nullptr,
        m_vertexShader.ReleaseAndGetAddressOf()));
    DX::ThrowIfFailed(device->CreatePixelShader(ps.data(), ps.size(), nullptr,
        m_pixelShader.ReleaseAndGetAddressOf()));
    // PSへ不透明度を渡す16バイトの定数バッファを作成する。
    // DEFAULTで作成し、値の変更にはDraw内のUpdateSubresourceを使う。
    D3D11_BUFFER_DESC desc{};
    desc.ByteWidth = sizeof(Constants);
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    DX::ThrowIfFailed(device->CreateBuffer(&desc, nullptr, m_constants.ReleaseAndGetAddressOf()));
}

void SceneTransition::ReleaseResources()
{
    // 古いデバイスのリソースを解放する。復旧時はCreateResourcesで作り直す。
    m_vertexShader.Reset();
    m_pixelShader.Reset();
    m_constants.Reset();
}

void SceneTransition::Update(float elapsedTime)
{
    // 黒画面で待っている間と完了後は、時間を進めない。
    if (m_phase == Phase::Covered || m_phase == Phase::Finished) return;
    // 負の経過時間は0として扱い、現在の段階の進行率を0〜1に収める。
    m_elapsed += (std::max)(elapsedTime, 0.0f);
    const float t = std::clamp(m_elapsed / m_duration, 0.0f, 1.0f);
    // 黒くするときは0→1、透明に戻すときは1→0の不透明度にする。
    m_progress = (m_phase == Phase::FadeOut) ? t : 1.0f - t;
    // 黒くし終えたら切り替え待ち、透明に戻し終えたら完了にする。
    if (t >= 1.0f)
        m_phase = (m_phase == Phase::FadeOut) ? Phase::Covered : Phase::Finished;
}

bool SceneTransition::CanChangeScene() const noexcept
{
    // Gameはこの判定で切り替える。Drawを通るまでは黒画面で待機する。
    return m_phase == Phase::Covered && m_coveredDrawn;
}

void SceneTransition::BeginFadeIn()
{
    // 黒く覆われた状態からだけフェードインを始める。
    if (m_phase != Phase::Covered) return;
    m_phase = Phase::FadeIn;
    // フェードインの経過時間をリセットし、不透明度1から再開する。
    m_elapsed = 0.0f;
    m_progress = 1.0f;
}

bool SceneTransition::IsFinished() const noexcept
{
    return m_phase == Phase::Finished;
}

void SceneTransition::Draw(ID3D11DeviceContext* context, DirectX::CommonStates& states)
{
    // 完了後、またはGPUリソースがない場合は描画しない。
    if (IsFinished() || !m_constants) return;

    // フェード用に変更する描画設定を保存する。最後に戻して次のシーン描画への影響を防ぐ。
    ComPtr<ID3D11InputLayout> oldLayout;
    ComPtr<ID3D11VertexShader> oldVS;
    ComPtr<ID3D11PixelShader> oldPS;
    ComPtr<ID3D11GeometryShader> oldGS;
    ComPtr<ID3D11HullShader> oldHS;
    ComPtr<ID3D11DomainShader> oldDS;
    ComPtr<ID3D11Buffer> oldCB;
    ComPtr<ID3D11BlendState> oldBlend;
    ComPtr<ID3D11DepthStencilState> oldDepth;
    ComPtr<ID3D11RasterizerState> oldRasterizer;
    D3D11_PRIMITIVE_TOPOLOGY oldTopology;
    float blendFactor[4];
    UINT sampleMask, stencilRef;
    context->IAGetInputLayout(oldLayout.GetAddressOf());
    context->IAGetPrimitiveTopology(&oldTopology);
    context->VSGetShader(oldVS.GetAddressOf(), nullptr, nullptr);
    context->PSGetShader(oldPS.GetAddressOf(), nullptr, nullptr);
    context->GSGetShader(oldGS.GetAddressOf(), nullptr, nullptr);
    context->HSGetShader(oldHS.GetAddressOf(), nullptr, nullptr);
    context->DSGetShader(oldDS.GetAddressOf(), nullptr, nullptr);
    context->PSGetConstantBuffers(0, 1, oldCB.GetAddressOf());
    context->OMGetBlendState(oldBlend.GetAddressOf(), blendFactor, &sampleMask);
    context->OMGetDepthStencilState(oldDepth.GetAddressOf(), &stencilRef);
    context->RSGetState(oldRasterizer.GetAddressOf());

    // CPUで計算した不透明度を定数バッファへ書き込む。残りのpaddingは0にする。
    const Constants data{ m_progress, {} };
    context->UpdateSubresource(m_constants.Get(), 0, nullptr, &data, 0, 0);
    // バッファをPSのb0へ接続する。HLSLのregister(b0)に対応する。
    ID3D11Buffer* buffer = m_constants.Get();
    context->PSSetConstantBuffers(0, 1, &buffer);
    // VSがSV_VertexIDから頂点を作るため、頂点バッファ用の入力レイアウトは不要。
    context->IASetInputLayout(nullptr);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    // フェード用のVS・PSを設定し、今回使わないシェーダーステージを無効にする。
    context->VSSetShader(m_vertexShader.Get(), nullptr, 0);
    context->PSSetShader(m_pixelShader.Get(), nullptr, 0);
    context->GSSetShader(nullptr, nullptr, 0);
    context->HSSetShader(nullptr, nullptr, 0);
    context->DSSetShader(nullptr, nullptr, 0);
    // PSのアルファ値で背景と合成する。深度判定と裏面除去を無効にして全画面に重ねる。
    context->OMSetBlendState(states.NonPremultiplied(), nullptr, 0xffffffff);
    context->OMSetDepthStencilState(states.DepthNone(), 0);
    context->RSSetState(states.CullNone());
    // 画面を覆う大きな三角形を1枚描く。Gameはこの後Presentして画面に表示する。
    context->Draw(3, 0);
    // 黒画面の描画を記録し、次のUpdateでGameがシーンを切り替えられるようにする。
    if (m_phase == Phase::Covered) m_coveredDrawn = true;

    // 描画前に保存した設定を戻す。
    context->IASetInputLayout(oldLayout.Get());
    context->IASetPrimitiveTopology(oldTopology);
    context->VSSetShader(oldVS.Get(), nullptr, 0);
    context->PSSetShader(oldPS.Get(), nullptr, 0);
    context->GSSetShader(oldGS.Get(), nullptr, 0);
    context->HSSetShader(oldHS.Get(), nullptr, 0);
    context->DSSetShader(oldDS.Get(), nullptr, 0);
    buffer = oldCB.Get();
    context->PSSetConstantBuffers(0, 1, &buffer);
    context->OMSetBlendState(oldBlend.Get(), blendFactor, sampleMask);
    context->OMSetDepthStencilState(oldDepth.Get(), stencilRef);
    context->RSSetState(oldRasterizer.Get());
}
