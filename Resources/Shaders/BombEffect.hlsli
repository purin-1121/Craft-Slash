cbuffer BombEffectConstants : register(b0)
{
    float time;
    float3 padding;
    row_major float4x4 viewProj;
};