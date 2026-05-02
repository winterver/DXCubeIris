#pragma once
#include <DXApplication.h>
#include <d3dx12.h>
#include <dxgi1_6.h>
#include <wrl.h>

#include <Buffer.h>
#include <Texture.h>
#include <Camera.h>
#include <ResourceHeap.h>

using Microsoft::WRL::ComPtr;

class DXCamera : public DXApplication
{
public:
    DXCamera(std::wstring title, int width, int height)
        : DXApplication(title, width, height) { }

private:
    virtual void OnInit();
    virtual void OnDestroy();
    virtual void OnUpdate(float delta);
    virtual void OnRender();

    static const UINT FrameCount = 2; 

    // Pipeline objects.
    ComPtr<ID3D12Device> m_device;
    ComPtr<ID3D12CommandQueue> m_queue;
    ComPtr<IDXGISwapChain3> m_swapchain;
    ComPtr<ID3D12DescriptorHeap> m_rtvHeap;
    ComPtr<ID3D12DescriptorHeap> m_dsvHeap;
    ComPtr<ID3D12Resource> m_targets[FrameCount];
    ComPtr<ID3D12Resource> m_depth;
    ComPtr<ID3D12RootSignature> m_root;
    ComPtr<ID3D12PipelineState> m_state;
    ComPtr<ID3D12CommandAllocator> m_cmdAlloc;
    ComPtr<ID3D12CommandAllocator> m_resAlloc;
    ComPtr<ID3D12GraphicsCommandList> m_cmdList;
    ComPtr<ID3D12GraphicsCommandList> m_resList;

    // App resources.
    Buffer m_vertices;
    Buffer m_indices;
    D3D12_VERTEX_BUFFER_VIEW m_verticesView;
    D3D12_INDEX_BUFFER_VIEW m_indicesView;
    Texture m_texture;
    Texture m_missing;

    Camera m_camera;
    ResourceHeap m_srvHeap;

    CD3DX12_RECT m_scissor;
    CD3DX12_VIEWPORT m_viewport;

    // Synchronization objects.
    UINT m_frameIndex;
    UINT64 m_fenceValue;
    HANDLE m_fenceEvent;
    ComPtr<ID3D12Fence> m_fence;

    void LoadPipeline();
    void LoadAssets();

    void PopulateCommandList();
    void WaitForPreviousFrame();
};
