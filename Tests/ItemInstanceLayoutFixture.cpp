#include <d3d11.h>
#include <wrl/client.h>
#include <VertexTypes.h>
#include <fstream>
#include <iterator>
#include <vector>
#include <cstdio>
#include <cstring>
using Microsoft::WRL::ComPtr;
int main() {
    ComPtr<ID3D11Device> device;
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, nullptr);
    if (FAILED(hr)) return 1;
    std::ifstream file("x64/Debug/Resources/Shaders/InstanceVertexShader.cso", std::ios::binary);
    std::vector<char> shader((std::istreambuf_iterator<char>(file)), {});
    using Vertex = DirectX::VertexPositionNormalTangentColorTexture;
    std::vector<D3D11_INPUT_ELEMENT_DESC> layout(Vertex::InputElements, Vertex::InputElements + Vertex::InputElementCount);
    for (auto& element : layout) printf("%s%u slot=%u offset=%u\n", element.SemanticName, element.SemanticIndex, element.InputSlot, element.AlignedByteOffset);
    for (UINT row = 0; row < 4; ++row)
        layout.push_back({"WORLD", row, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, row * 16, D3D11_INPUT_PER_INSTANCE_DATA, 1});
    ComPtr<ID3D11InputLayout> result;
    hr = device->CreateInputLayout(layout.data(), static_cast<UINT>(layout.size()), shader.data(), shader.size(), &result);
    printf("Original layout HRESULT=0x%08lX\n", hr);
    if (SUCCEEDED(hr)) return 2;
    for (auto& element : layout)
        if (_stricmp(element.SemanticName, "SV_Position") == 0) element.SemanticName = "POSITION";
    hr = device->CreateInputLayout(layout.data(), static_cast<UINT>(layout.size()), shader.data(), shader.size(), result.ReleaseAndGetAddressOf());
    printf("Normalized layout HRESULT=0x%08lX\n", hr);
    return FAILED(hr) ? 3 : 0;
}
