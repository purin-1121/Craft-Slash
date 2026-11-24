#include "pch.h"
#include "Canvas.h"


Canvas::Canvas(bool active, InputGroup* group)
	: InputGroup(group)
	, m_isActive{ active }
	, m_UI{}
	, m_threadFunc{}
	, m_func{}
{
}

void Canvas::Initialize(const GameContext& gameContext)
{
	for (auto& UI : m_UI)
	{
		UI.object->Initialize(gameContext);
	}
}

bool Canvas::Update(const GameContext& gameContext,const float& elapsedTime)
{
	// 非アクティブなら実行しない
	if (!m_isActive)
		return false;
	for (auto& UI : m_UI)
	{
		// 非アクティブだったら次へ
		if (!UI.object->IsActive())
			continue;
		UI.object->Update(gameContext, elapsedTime);
		UI.object->SetOffset(m_position);
	}
	// 内蔵された関数の実行
	for (auto& f : m_func)
	{
		f.second(elapsedTime);
	}

	return false;
}

void Canvas::Render(const GameContext& gameContext, const Camera& camera)
{
	// 非アクティブなら実行しない
	if (!m_isActive)
		return;
	for (auto& UI : m_UI)
	{
		// 非アクティブだったら次へ
		if (!UI.object->IsActive())
			continue;
		UI.object->Render(gameContext, camera);
	}
}

void Canvas::RenderText()
{
	// 非アクティブなら実行しない
	if (!m_isActive)
		return;
	for (auto& UI : m_UI)
	{
		// 非アクティブだったら次へ
		if (!UI.object->IsActive())
			continue;
		UI.object->RenderText();
	}
}

void Canvas::Finalize()
{
	for (auto& UI : m_UI)
	{
		UI.object->Finalize();
		delete UI.object;
	}

	m_UI.clear();
}

bool Canvas::IsOnUIs()
{
	// 全UIを検知
	for (auto& ui : m_UI)
	{
		// 非アクティブだったら次へ
		if (!ui.object->IsActive())
			continue;
		// 何か一つでも反応したらtrue
		if (ui.object->MouseOn())
			return true;
	}
	return false;
}