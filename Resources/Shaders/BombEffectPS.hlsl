#include "BombEffect.hlsli"

struct PS_INPUT
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

float4 main(PS_INPUT input) : SV_TARGET
{
    float4 orange = float4(1.0f, 0.5f, 0.0f, 0.7f);
    float orangeLine = 0.5f;
    float4 yellow = float4(1.0f, 1.0f, 0.0f, 0.7f);
    float4 red = float4(1.0f, 0.0f, 0.0f, 0.7f);
    float redLine = 0.8f;
    
    float distance = length(input.uv - float2(0.5, 0.5));
    float radius = time * 0.5f;
    
    if (radius <= 0.0f || distance >= radius)
    {
        return float4(0.0f, 0.0f, 0.0f, 0.0f);
    }

    float t = distance / radius;

    if (t < orangeLine)
    {
        return lerp(yellow, orange, t / orangeLine);
    }
    else if (t < redLine)
    {
        return lerp(orange, red, (t - orangeLine) / (redLine - orangeLine));
    }

    return lerp(red, float4(red.rgb, 0.0f), (t - redLine / (1.0f - redLine)));
}