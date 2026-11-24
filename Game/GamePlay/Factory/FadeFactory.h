#pragma once
#include "Common/Draw/SceneTransition.h"
#include <memory>

// トランジションを作る役。生成後の時間管理・描画はSceneTransitionが担当する。
class FadeFactory
{
public:
    // 黒フェードを作ってGameへ所有権を渡す。durationは片道の秒数。
    std::unique_ptr<SceneTransition> CreateFade(ID3D11Device* device, float duration = 0.4f) const;
};
