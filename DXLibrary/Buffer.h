#pragma once
#include <d3dx12.h>
#include <dxgi1_6.h>
#include <wrl.h>

using Microsoft::WRL::ComPtr;

class Buffer
{
public:
    void Initialize(ID3D12Device *device, UINT size);
    void Upload(ID3D12GraphicsCommandList *list, ID3D12Resource **tmp, UINT size, const void *data);
    void GetVertexBufferView(D3D12_VERTEX_BUFFER_VIEW *view, UINT stride, UINT size);
    void GetIndexBufferView(D3D12_INDEX_BUFFER_VIEW *view, DXGI_FORMAT format, UINT size);

private:
    ID3D12Device *m_device;
    ComPtr<ID3D12Resource> m_buffer;
};