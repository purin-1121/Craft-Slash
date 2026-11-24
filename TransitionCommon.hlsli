#ifndef TRANSITION_COMMON_HLSLI
#define TRANSITION_COMMON_HLSLI
// SceneTransition::DrawがPSSetConstantBuffers(0, ...)で設定するバッファ。
// C++のConstantsと、型・並び・サイズを一致させる。
cbuffer TransitionConstants : register(b0)
{
    float progress; // 黒の不透明度。0なら透明、1なら完全な黒。
    float3 padding; // C++側と合わせて全体を16バイトにする。
};
#endif
