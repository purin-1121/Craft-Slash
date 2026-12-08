#pragma once
#include "Game/GamePlay/GameObject/GameObject.h"
#include "InterFace/IInputObserver.h"

class IGimmick
{

public:

	virtual ~IGimmick() = default;
	// ギミック発動
	virtual bool Interact() = 0;
	// 動作可能か
	virtual bool CanInteract() const = 0;

};
