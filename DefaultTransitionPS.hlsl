#include "TransitionCommon.hlsli"

// VSから渡された画面上の位置を受け取り、描画先へ出す色を返す。
float4 main(float4 position : SV_POSITION) : SV_TARGET0
{
    // RGBは黒、不透明度はCPUから届いたprogressを使う。
    // NonPremultipliedの合成設定により、0なら元の画面、1なら黒になる。
    return float4(0.0f, 0.0f, 0.0f, saturate(progress));
}
