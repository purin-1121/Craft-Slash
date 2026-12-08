#include "BombEffect.hlsli"

struct VS_INPUT
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

struct VS_OUTPUT
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};


VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;
    output.position = mul(input.position, viewProj);
    output.uv = input.uv;
    return output;
}