#pragma once

#include <memory>
#include <vector>

#include <d3d11.h>
#include <wrl/client.h>

#include <SimpleMath.h>

#include "ModelResource.h"
#include "Animator.h"

// CPUで求めたボーン行列をGPUへ送り、頂点シェーダーでメッシュを変形して描画する。
class CpuSkinnedRenderer
{
public:
    // D3D11デバイスが有効か確認する。
    bool Initialize(ID3D11Device* device);

    // ModelResourceからメッシュとインデックスを登録する
    bool CreateFromResource(
        ID3D11Device* device,
        const ModelResource& resource);

    // 現在の姿勢からボーン行列を求め、キャラクター専用のGPUバッファに書き込む。
    bool UpdateBoneMatrices(
        ID3D11DeviceContext* context,
        const Animator& animator,
        const ModelResource& resource);

    // 変形前の頂点と現在のボーン行列を設定して描画する。
    void Draw(
        ID3D11DeviceContext* context,
        const DirectX::SimpleMath::Matrix& world,
        const DirectX::SimpleMath::Matrix& view,
        const DirectX::SimpleMath::Matrix& projection,
        float whiteAmount, float time);

private:
    // 同じモデルを使うキャラクター間で共有できる描画データ。
    struct SharedMeshGpuData
    {
        Microsoft::WRL::ComPtr<ID3D11Buffer> vertexBuffer;
        Microsoft::WRL::ComPtr<ID3D11Buffer> indexBuffer;
        UINT indexCount = 0;
        UINT vertexCount = 0;
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> diffuseTexture;
    };

    struct SharedModelGpuData
    {
        std::vector<SharedMeshGpuData> meshes;
    };

    // キャラクターごとに内容が変わる、メッシュ単位のボーン行列。
    struct MeshGpuData
    {
        Microsoft::WRL::ComPtr<ID3D11Buffer> boneBuffer;
        Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> boneMatrices;
        std::vector<aiMatrix4x4> cpuBoneMatrices;
    };

    static std::shared_ptr<SharedModelGpuData> GetOrCreateSharedGpuResources(
        ID3D11Device* device,
        const ModelResource& resource);

    std::shared_ptr<SharedModelGpuData> m_sharedModelGpuData;
    std::vector<MeshGpuData> m_meshes;
};