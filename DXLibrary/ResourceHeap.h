#pragma once
#include <d3dx12.h>
#include <dxgi1_6.h>
#include <wrl.h>

using Microsoft::WRL::ComPtr;

class ResourceHeap
{
public:
    void Initialize(ID3D12Device *device, UINT count);
    void CreateTextureView(UINT index, ID3D12Resource *texture, UINT mipLevels = 1);
    
    ID3D12DescriptorHeap* Get() { return m_heap.Get(); }
    CD3DX12_GPU_DESCRIPTOR_HANDLE GetGPUResourceTable() {
        return CD3DX12_GPU_DESCRIPTOR_HANDLE(m_heap->GetGPUDescriptorHandleForHeapStart()); }

private:
    ID3D12Device *m_device;
    ComPtr<ID3D12DescriptorHeap> m_heap;
};