#pragma once
#include <d3dx12.h>
#include <dxgi1_6.h>
#include <wrl.h>

using Microsoft::WRL::ComPtr;

class Texture
{
public:
    void Initialize(ID3D12Device *device, UINT width, UINT height, UINT mipLevels = 1);
    void Upload(ID3D12GraphicsCommandList *list, ID3D12Resource **tmp, int rowPitch, int slicePitch, const void *data);
    ID3D12Resource* Get() { return m_texture.Get(); }

private:
    ID3D12Device *m_device;
    ComPtr<ID3D12Resource> m_texture;
};