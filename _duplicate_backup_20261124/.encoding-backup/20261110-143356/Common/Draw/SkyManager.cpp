#include "pch.h"
#include "SkyManager.h"
#include "ShaderManager.h"

SkyManager::SkyManager()
	: m_drawTime{}
{
}

void SkyManager::Initialize(const GameContext& context)
{
    auto device = context.deviceResources.GetD3DDevice();

	// 画面全体を覆うクリップ空間の板（TRIANGLESTRIP順）
    const SkyVertex vertices[] =
    {
        { {-1.0f,  1.0f, 0.0f}, {0.0f, 0.0f} },
        { { 1.0f,  1.0f, 0.0f}, {1.0f, 0.0f} },
        { {-1.0f, -1.0f, 0.0f}, {0.0f, 1.0f} },
        { { 1.0f, -1.0f, 0.0f}, {1.0f, 1.0f} },
    };

	// 頂点バッファ
    D3D11_BUFFER_DESC vertexDesc{};
    vertexDesc.ByteWidth = static_cast<UINT>(sizeof(vertices));
    vertexDesc.Usage = D3D11_USAGE_IMMUTABLE;   // 読み取り専用
	vertexDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;    // 頂点バッファとして使用

    D3D11_SUBRESOURCE_DATA vertexData{};
    vertexData.pSysMem = vertices;

    HRESULT hr = device->CreateBuffer(
        &vertexDesc,
        &vertexData,
        m_vertexBuffer.GetAddressOf());

    DX::ThrowIfFailed(hr);
}

void SkyManager::Update([[maybe_unused]]const GameContext& context, float elapsedTime)
{
	m_drawTime += elapsedTime;  
}

void SkyManager::Render(const GameContext& context, const SimpleMath::Matrix& view, const SimpleMath::Matrix& proj)
{
	auto ct = context.deviceResources.GetD3DDeviceContext();

	// 作成済みの頂点バッファを設定
	ID3D11Buffer* buffer = m_vertexBuffer.Get();
	UINT stride = sizeof(SkyVertex);
	UINT offset = 0;

	ct->IASetVertexBuffers(0, 1, &buffer, &stride, &offset);

	ct->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);

	ShaderManager::GetInstance()->ApplySky(ct,view, proj, m_drawTime, WINDVELOCITY);
	ct->Draw(4, 0);
	
}

