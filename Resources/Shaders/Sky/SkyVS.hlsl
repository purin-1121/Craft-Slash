#include "SkyCommon.hlsli"

struct VS_INPUT
{
    float3 position : SV_POSITION;
    float2 uv : TEXCOORD0;
};

SkyVertexOutput main(VS_INPUT input)
{
    SkyVertexOutput output;
    
    output.position = float4(input.position, 1.0f);
    //output.position = mul(float4(input.position, 1.0f), view);
    output.uv = input.uv;
    
	return output;
}