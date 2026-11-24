// SV_VertexID（0、1、2）から頂点を作り、大きな三角形1枚で画面全体を覆う。
float4 main(uint vertexID : SV_VertexID) : SV_POSITION
{
    // 頂点番号から(0,0)、(2,0)、(0,2)を作る。頂点バッファは不要。
    float2 uv = float2((vertexID << 1) & 2, vertexID & 2);
    // クリップ座標の(-1,1)、(3,1)、(-1,-3)へ変換する。画面外の部分は切り取られる。
    return float4(uv * float2(2.0f, -2.0f) + float2(-1.0f, 1.0f), 0.0f, 1.0f);
}
