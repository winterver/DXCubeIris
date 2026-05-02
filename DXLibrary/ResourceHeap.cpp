#include "ResourceHeap.h"
#include <DXHelper.h>

void ResourceHeap::Initialize(ID3D12Device *device, UINT count)
{
    m_device = device;

    D3D12_DESCRIPTOR_HEAP_DESC desc{};
    desc.NumDescriptors = count;
    desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
    desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
    ThrowIfFailed(m_device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&m_heap)));
}

void ResourceHeap::CreateTextureView(UINT index, ID3D12Resource *texture, UINT mipLevels)
{
    D3D12_SHADER_RESOURCE_VIEW_DESC desc{};
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    desc.Texture2D.MipLevels = mipLevels;

    CD3DX12_CPU_DESCRIPTOR_HANDLE handle(m_heap->GetCPUDescriptorHandleForHeapStart(),
        index, m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV)); 

    m_device->CreateShaderResourceView(texture, &desc, handle);
}
