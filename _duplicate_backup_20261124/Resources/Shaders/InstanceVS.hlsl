// 全アイテム共通のビュー・射影行列。C++のVSSetConstantBuffersでb0へ渡す。
cbuffer CameraConstants : register(b0)
{
    row_major float4x4 viewProjection;
};
struct VS_INPUT
{
    float3 position : POSITION;
    float2 texcoord : TEXCOORD0;
    // スロット1のWORLD0～3から受け取る、アイテムごとのワールド行列。
    // C++と行の並びを合わせるためrow_majorを指定する。
    row_major float4x4 world : WORLD;
};
struct VS_OUTPUT
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
};
VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;
    // モデルの頂点を「ワールド座標→カメラ座標→射影後の座標」の順に変換する。
    output.position = mul(mul(float4(input.position, 1.0f), input.world), viewProjection);
    output.texcoord = input.texcoord;
    return output;
}
