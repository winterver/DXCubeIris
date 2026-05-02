#include "Buffer.h"
#include <DXHelper.h>

void Buffer::Initialize(ID3D12Device *device, UINT size)
{
    m_device = device;
    ThrowIfFailed(m_device->CreateCommittedResource(
                            &CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT), D3D12_HEAP_FLAG_NONE,
                            &CD3DX12_RESOURCE_DESC::Buffer(size), D3D12_RESOURCE_STATE_COMMON,
                            nullptr, IID_PPV_ARGS(&m_buffer)));
}

void Buffer::Upload(ID3D12GraphicsCommandList *list, ID3D12Resource **tmp, UINT size, const void *data)
{
    D3D12_SUBRESOURCE_DATA subresource{};
    subresource.SlicePitch = size;
    subresource.RowPitch = size;
    subresource.pData = data;
    ThrowIfFailed(m_device->CreateCommittedResource(
                            &CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_UPLOAD), D3D12_HEAP_FLAG_NONE,
                            &CD3DX12_RESOURCE_DESC::Buffer(size), D3D12_RESOURCE_STATE_GENERIC_READ,
                            nullptr, IID_PPV_ARGS(tmp)));
    UpdateSubresources(list, m_buffer.Get(), *tmp, 0, 0, 1, &subresource);
}

void Buffer::GetVertexBufferView(D3D12_VERTEX_BUFFER_VIEW *view, UINT stride, UINT size)
{
    view->BufferLocation = m_buffer->GetGPUVirtualAddress();
    view->StrideInBytes = stride;
    view->SizeInBytes = size;
}

void Buffer::GetIndexBufferView(D3D12_INDEX_BUFFER_VIEW *view, DXGI_FORMAT format, UINT size)
{
    view->BufferLocation = m_buffer->GetGPUVirtualAddress();
    view->SizeInBytes = size;
    view->Format = format;
}
