#include "pch.h"
#include "FadeFactory.h"

std::unique_ptr<SceneTransition> FadeFactory::CreateFade(ID3D11Device* device, float duration) const
{
    // 指定した所要時間で進むトランジションを作成する。
    auto transition = std::make_unique<SceneTransition>(duration);
    // 通常の黒フェード用PSと、描画に必要なGPUリソースを準備する。
    transition->CreateResources(device, L"DefaultTransitionPS.cso");
    // Gameが受け取り、毎フレームUpdateとDrawを呼ぶ。
    return transition;
}
