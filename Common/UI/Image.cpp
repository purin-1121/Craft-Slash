#include "pch.h"
#include "Image.h"

Image::Image( SimpleMath::Vector2 pos, SimpleMath::Color color, SimpleMath::Vector2 scale, const std::wstring& image, bool active)
    : UIObject(SimpleMath::Vector3(pos),SimpleMath::Vector3{scale.x, scale.y, 1})
    , m_image{image}
	, m_color{color}
{
	SetActive(active);
}

Image::~Image()
{
}

void Image::Initialize([[maybe_unused]] const GameContext& gameContext)
{
    if(m_image != L"none" && m_image != L"None")
	    m_ghHundle = ResourceManager::GetInstance().GetTexture(m_image);
}

void Image::Update([[maybe_unused]] const GameContext& gameContext,[[maybe_unused]] const float& elapsedTime)
{
}

void Image::Render([[maybe_unused]] const GameContext& gameContext, [[maybe_unused]] const Camera& camera)
{
}

void Image::RenderText()
{
    if (m_image == L"none" || m_image == L"None")
        return;

    // 画像の描画
	SimpleMath::Vector2 pos = { m_worldPosition.x + m_posOffset.x, m_worldPosition.y + m_posOffset.y };
	Draw::GetInstance().DrawSpriteBox(m_ghHundle, pos, { m_scale.x, m_scale.y }, m_color);
}

void Image::SetCenterX([[maybe_unused]]float x)
{
	auto pos = GetPosition();
	auto scale = GetScale();
    float width = 0, height = 0;

    if (m_ghHundle == nullptr)
        return;
	
	// 1. SRVからベースリソースを取得
    Microsoft::WRL::ComPtr<ID3D11Resource> resource;
    m_ghHundle->GetResource(&resource);

    // 2. リソースをID3D11Texture2Dインターフェースにキャスト(QueryInterface)
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture2D;
    HRESULT hr = resource.As(&texture2D); // または resource->QueryInterface(IID_PPV_ARGS(&texture2D));

    if (SUCCEEDED(hr))
    {
        // 3. テクスチャの詳細情報を取得
        D3D11_TEXTURE2D_DESC desc;
        texture2D->GetDesc(&desc);

        // 4. 横・縦のピクセル数を代入
        width = desc.Width;   // 画像の幅（ピクセル数）
        height = desc.Height; // 画像の高さ（ピクセル数）
    }

    // ピクセル数にスケールを掛ける
    width *= scale.x;

	pos -= {width / 2.0f, 0.0f, 0.0f};
    SetPosition(pos);
}

void Image::SetCenterY([[maybe_unused]]float y)
{
    auto pos = GetPosition();
	auto scale = GetScale();
    int width = 0, height = 0;

    if (m_ghHundle == nullptr)
        return;
	
	// 1. SRVからベースリソースを取得
    Microsoft::WRL::ComPtr<ID3D11Resource> resource;
    m_ghHundle->GetResource(&resource);

    // 2. リソースをID3D11Texture2Dインターフェースにキャスト(QueryInterface)
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture2D;
    HRESULT hr = resource.As(&texture2D); // または resource->QueryInterface(IID_PPV_ARGS(&texture2D));

    if (SUCCEEDED(hr))
    {
        // 3. テクスチャの詳細情報を取得
        D3D11_TEXTURE2D_DESC desc;
        texture2D->GetDesc(&desc);

        // 4. 横・縦のピクセル数を代入
        width = desc.Width;   // 画像の幅（ピクセル数）
        height = desc.Height; // 画像の高さ（ピクセル数）
    }

    // ピクセル数にスケールを掛ける
    height *= static_cast<int>(scale.y);

	pos -= {0.0f, height / 2.0f, 0.0f};
    SetPosition(pos);
}

void Image::SetCenter()
{
	auto pos = GetPosition();
	auto scale = GetScale();
    int width = 0, height = 0;

    if (m_ghHundle == nullptr)
        return;
	
	// 1. SRVからベースリソースを取得
    Microsoft::WRL::ComPtr<ID3D11Resource> resource;
    m_ghHundle->GetResource(&resource);

    // 2. リソースをID3D11Texture2Dインターフェースにキャスト(QueryInterface)
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture2D;
    HRESULT hr = resource.As(&texture2D); // または resource->QueryInterface(IID_PPV_ARGS(&texture2D));

    if (SUCCEEDED(hr))
    {
        // 3. テクスチャの詳細情報を取得
        D3D11_TEXTURE2D_DESC desc;
        texture2D->GetDesc(&desc);

        // 4. 横・縦のピクセル数を代入
        width = desc.Width;   // 画像の幅（ピクセル数）
        height = desc.Height; // 画像の高さ（ピクセル数）
    }

    // ピクセル数にスケールを掛ける
    width *= scale.x;
    height *= scale.y;

	pos -= {width / 2.0f, height / 2.0f, 0.0f};
    SetPosition(pos);

}
