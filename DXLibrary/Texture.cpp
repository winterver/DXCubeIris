#include "Texture.h"
#include <DXHelper.h>

void Texture::Initialize(ID3D12Device *device, UINT width, UINT height, UINT mipLevels)
{
    m_device = device;

    D3D12_RESOURCE_DESC desc{};
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    desc.DepthOrArraySize = 1;
    desc.SampleDesc.Count = 1;
    desc.MipLevels = mipLevels;
    desc.Width = width;
    desc.Height = height;

    ThrowIfFailed(m_device->CreateCommittedResource(
                            &CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT), D3D12_HEAP_FLAG_NONE,
                            &desc, D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&m_texture)));
}

void Texture::Upload(ID3D12GraphicsCommandList *list, ID3D12Resource **tmp, int rowPitch, int slicePitch, const void *data)
{
    D3D12_SUBRESOURCE_DATA subresource{};
    subresource.SlicePitch = slicePitch;
    subresource.RowPitch = rowPitch;
    subresource.pData = data;
    ThrowIfFailed(m_device->CreateCommittedResource(
                            &CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD), D3D12_HEAP_FLAG_NONE,
                            &CD3DX12_RESOURCE_DESC::Buffer(GetRequiredIntermediateSize(m_texture.Get(), 0, 1)),
                            D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(tmp)));
    UpdateSubresources(list, m_texture.Get(), *tmp, 0, 0, 1, &subresource);

    D3D12_RESOURCE_BARRIER desc{};
    desc.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    desc.Transition.StateBefore = D3D12_RESOURCE_STATE_COPY_DEST;
    desc.Transition.StateAfter = D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE;
    desc.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    desc.Transition.pResource = m_texture.Get();
    list->ResourceBarrier(1, &desc);
}