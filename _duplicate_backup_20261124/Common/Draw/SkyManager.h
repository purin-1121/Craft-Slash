#pragma once

class GameContext;

struct SkyVertex
	{
		DirectX::XMFLOAT3 position;
		DirectX::XMFLOAT2 uv;
	};

class SkyManager
{

public:
	void Initialize(const GameContext& context);
	void Update(const GameContext& context, float elapsedTime);
	void Render(const GameContext& context, const SimpleMath::Matrix& view, const SimpleMath::Matrix& proj);

	// コンストラクタ・デストラクタ
public:
	SkyManager();
	~SkyManager() = default;

private:

	// 経過時間
	float m_drawTime;				

	// 風向き
	static constexpr SimpleMath::Vector2 WINDVELOCITY = { 0.02f, 0.0f };

	// 頂点バッファ
	Microsoft::WRL::ComPtr<ID3D11Buffer> m_vertexBuffer;

};
