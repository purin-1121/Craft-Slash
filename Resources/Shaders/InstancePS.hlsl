// t0: model texture set by Effect::Apply.
Texture2D itemTexture : register(t0);
// s0: sampling settings bound by ItemManager::Render.
SamplerState itemSampler : register(s0);

float4 main(float4 position : SV_POSITION, float2 texcoord : TEXCOORD0) : SV_TARGET
{
    // Output the texture color and alpha; lighting is not applied.
    return itemTexture.Sample(itemSampler, texcoord);
}
