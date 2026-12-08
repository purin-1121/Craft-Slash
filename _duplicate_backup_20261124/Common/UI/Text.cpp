#include "pch.h"
#include "Text.h"

Text::Text(const std::wstring& text, SimpleMath::Vector2 pos, float scale)
    : UIObject(SimpleMath::Vector3(pos),SimpleMath::Vector3{scale, scale, 1})
    , m_text{text}
    , m_initPos{m_worldPosition}
    , m_initScale{scale}
    , m_color{Colors::White}
	, m_type{DisPlayType::Normal}
	, m_time{}
	, m_currentTime{}
	, m_displayCount{}
{
}

Text::~Text()
{
}

void Text::Initialize([[maybe_unused]] const GameContext& gameContext)
{
}

void Text::Update([[maybe_unused]] const GameContext& gameContext,[[maybe_unused]] const float& elapsedTime)
{
	if (m_type == DisPlayType::Normal)
		return;

	m_currentTime = std::min(m_currentTime + elapsedTime, m_time);
}

void Text::Render([[maybe_unused]] const GameContext& gameContext, [[maybe_unused]] const Camera& camera)
{
}

void Text::RenderText()
{
	std::wstring display = m_text;
	switch (m_type)
	{
	case Text::DisPlayType::Normal:
		break;
	case Text::DisPlayType::Step:
		{
		float t = m_currentTime / m_time;
		display = m_text.substr(0, static_cast<unsigned int>(std::floor(m_text.length() * t)));
		}
		break;
	default:
		break;
	}
	Draw::GetInstance().DrawText(display, m_worldPosition + m_posOffset, Colors::White, m_scale);
}

void Text::Finalize()
{
	m_currentTime = 0.0f;
}

void Text::SetCenter(SimpleMath::Vector2 center)
{
	// 文字列のサイズを計測して中心を計算
	XMVECTOR sizeVec = Draw::GetInstance().GetRenderingContext().spriteFont.MeasureString(m_text.c_str());
	SimpleMath::Vector2 textSize(XMVectorGetX(sizeVec), XMVectorGetY(sizeVec));

	// スケールの適応
	auto currentScale = GetScale();
	textSize.x *= currentScale.x;
	textSize.y *= currentScale.y;

	// テキストの描画開始位置
	SimpleMath::Vector2 textPos = center - (textSize / 2.0f);

	// 計算した位置にテキストをセット
	SetOffset(m_posOffset);
	SetPosition(SimpleMath::Vector3(textPos.x, textPos.y, 0));
	SetInitPosition(GetPosition());
}
