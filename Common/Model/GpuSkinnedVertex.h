#pragma once

#include <DirectXMath.h>
#include <cstdint>

// 頂点バッファ上の1頂点分。ShaderManagerの入力レイアウトを通して頂点シェーダーに渡る。
struct GpuSkinnedVertex
{
    DirectX::XMFLOAT3 position;
    DirectX::XMFLOAT2 textureCoordinate;
    // boneIDs[i] はメッシュ内のボーン行列の番号。weightsの同じ位置が影響の強さ。
    std::uint32_t boneIDs[4];
    DirectX::XMFLOAT4 weights;
};

// 位置12 + UV 8 + ボーン番号16 + ウェイト16 = 52バイト。想定外のサイズ変更を検出する。
static_assert(sizeof(GpuSkinnedVertex) == 52, "Unexpected skinned vertex layout");