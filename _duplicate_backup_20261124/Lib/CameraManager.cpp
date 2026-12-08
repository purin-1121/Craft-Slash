#include "pch.h"
#include "CameraManager.h"

void CameraManager::Update(float elapsedTime, [[maybe_unused]]const GameContext& gameContext)
{
	UpdateEffect(elapsedTime);
}

void CameraManager::UpdateEffect(float elapsedTime)
{
	if (m_currentEffect == nullptr)
		return;

	// 実行時間が指定時間を超えたら
	if (m_currentEffect(elapsedTime))
	{
		m_currentEffect = nullptr;
	}

}
