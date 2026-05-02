#include "DXCamera.h"
#include <D3Dcompiler.h>
#include <DXHelper.h>
#include <WICImage.h>

using namespace DirectX;

void DXCamera::OnInit()
{
    CoInitialize(nullptr);

    LoadPipeline();
    LoadAssets();

    m_scissor = CD3DX12_RECT { 0, 0, (LONG)GetWidth(), (LONG)GetHeight() };
    m_viewport = CD3DX12_VIEWPORT { 0.0f, 0.0f, (float)GetWidth(), (float)GetHeight() };
}

void DXCamera::OnDestroy()
{
    WaitForPreviousFrame();
    CloseHandle(m_fenceEvent);
    CoUninitialize();
}

void DXCamera::LoadPipeline()
{
    UINT dxgiFactoryFlags = 0;

#if defined(_DEBUG)
    // Enable the debug layer (requires the Graphics Tools "optional feature").
    // NOTE: Enabling the debug layer after device creation will invalidate the active device.
    ComPtr<ID3D12Debug> controller;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&controller)))) {
        dxgiFactoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
        controller->EnableDebugLayer();
    }
#endif

    ComPtr<IDXGIFactory4> factory;
    ThrowIfFailed(CreateDXGIFactory2(dxgiFactoryFlags, IID_PPV_ARGS(&factory)));

    SIZE_T maxMemory = 0;
    ComPtr<IDXGIAdapter1> adapter1;
    ComPtr<IDXGIAdapter4> adapter4;
    for (UINT i = 0; factory->EnumAdapters1(i, &adapter1) != DXGI_ERROR_NOT_FOUND; i++) {
        DXGI_ADAPTER_DESC1 adapterDesc;
        adapter1->GetDesc1(&adapterDesc);
        if (adapterDesc.DedicatedVideoMemory > maxMemory
            && (adapterDesc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) == 0
            && SUCCEEDED(D3D12CreateDevice(adapter1.Get(), D3D_FEATURE_LEVEL_11_0, __uuidof(ID3D12Device), nullptr)))
        {
            maxMemory = adapterDesc.DedicatedVideoMemory;
            ThrowIfFailed(adapter1.As(&adapter4));
        }
    }
    ThrowIfFailed(D3D12CreateDevice(adapter4.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&m_device)));

    D3D12_COMMAND_QUEUE_DESC queueDesc{};
    queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    ThrowIfFailed(m_device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&m_queue)));

    DXGI_SWAP_CHAIN_DESC1 swapchainDesc{};
    swapchainDesc.BufferCount = FrameCount;
    swapchainDesc.Width = GetWidth();
    swapchainDesc.Height = GetHeight();
    swapchainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapchainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapchainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swapchainDesc.SampleDesc.Count = 1;

    ComPtr<IDXGISwapChain1> swapchain;
    ThrowIfFailed(factory->CreateSwapChainForHwnd(m_queue.Get(), GetHWND(), &swapchainDesc, nullptr, nullptr, &swapchain));
    ThrowIfFailed(swapchain.As(&m_swapchain));
    m_frameIndex = m_swapchain->GetCurrentBackBufferIndex();

    // This sample does not support fullscreen transitions.
    ThrowIfFailed(factory->MakeWindowAssociation(GetHWND(), DXGI_MWA_NO_ALT_ENTER));

    // Describe and create a render target view (RTV) descriptor heap.
    D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc{};
    rtvHeapDesc.NumDescriptors = FrameCount;
    rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
    rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    ThrowIfFailed(m_device->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&m_rtvHeap)));

    // Describe and create a depth stencil view (DSV) descriptor heap.
    D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc{};
    dsvHeapDesc.NumDescriptors = 1;
    dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
    dsvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    ThrowIfFailed(m_device->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&m_dsvHeap)));

    CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(m_rtvHeap->GetCPUDescriptorHandleForHeapStart());
    for (UINT n = 0; n < FrameCount; n++) {
        ThrowIfFailed(m_swapchain->GetBuffer(n, IID_PPV_ARGS(&m_targets[n])));
        m_device->CreateRenderTargetView(m_targets[n].Get(), nullptr, rtvHandle);
        rtvHandle.Offset(1, m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV));
    }

    D3D12_CLEAR_VALUE depthClearValue{};
    depthClearValue.Format = DXGI_FORMAT_D32_FLOAT;
    depthClearValue.DepthStencil.Depth = 1.0f;
    depthClearValue.DepthStencil.Stencil = 0;
    ThrowIfFailed(m_device->CreateCommittedResource(
                            &CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT), D3D12_HEAP_FLAG_NONE,
                            &CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_D32_FLOAT, GetWidth(),
                            GetHeight(), 1, 0, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL),
                            D3D12_RESOURCE_STATE_DEPTH_WRITE, &depthClearValue, IID_PPV_ARGS(&m_depth)));

    D3D12_DEPTH_STENCIL_VIEW_DESC depthDesc{};
    depthDesc.Flags = D3D12_DSV_FLAG_NONE;
    depthDesc.Format = DXGI_FORMAT_D32_FLOAT;
    depthDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
    m_device->CreateDepthStencilView(m_depth.Get(), &depthDesc, m_dsvHeap->GetCPUDescriptorHandleForHeapStart());
}

void DXCamera::LoadAssets()
{ 
    CD3DX12_DESCRIPTOR_RANGE ranges[] = {
        { D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 2, 0 },
    };
    CD3DX12_ROOT_PARAMETER params[2];
    params[0].InitAsDescriptorTable(_countof(ranges), ranges);
    params[1].InitAsConstants(16, 0, 0, D3D12_SHADER_VISIBILITY_VERTEX);
    CD3DX12_STATIC_SAMPLER_DESC samplers[] = {
        { 0, D3D12_FILTER_MIN_MAG_MIP_POINT }, // register(s0)
        { 1, D3D12_FILTER_MIN_MAG_MIP_LINEAR }, // register(s1)
    };

    ComPtr<ID3DBlob> sig;
    ComPtr<ID3DBlob> error;
    CD3DX12_ROOT_SIGNATURE_DESC rootDesc;
    rootDesc.Init(_countof(params), params, _countof(samplers), samplers, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);
    ThrowIfFailed(D3D12SerializeRootSignature(&rootDesc, D3D_ROOT_SIGNATURE_VERSION_1, &sig, &error));
    ThrowIfFailed(m_device->CreateRootSignature(0, sig->GetBufferPointer(), sig->GetBufferSize(), IID_PPV_ARGS(&m_root)));

    m_fenceValue = 1;
    m_fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
    ThrowIfFailed(m_device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&m_fence)));
    if (m_fenceEvent == nullptr) { ThrowIfFailed(HRESULT_FROM_WIN32(GetLastError())); }

    ComPtr<ID3DBlob> vertexShader;
    ComPtr<ID3DBlob> pixelShader;

#if defined(_DEBUG)
    UINT compileFlags = D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#else
    UINT compileFlags = 0;
#endif

    const char source[] = R"(
        struct PSInput
        {
            float4 position : SV_POSITION;
            float2 uv : TEXCOORD;
        };

        matrix mvp : register(b0);

        PSInput VSMain(float3 position : POSITION, float2 uv : TEXCOORD)
        {
            PSInput result;

            result.position = mul(float4(position, 1), mvp);
            result.uv = uv;

            return result;
        }

        Texture2D tex : register(t0);
        SamplerState smp : register(s0);

        float4 PSMain(PSInput input) : SV_TARGET
        {
            return tex.Sample(smp, input.uv);
        }
    )";
    ThrowIfFailed(D3DCompile(source, sizeof(source), nullptr, nullptr, nullptr, "VSMain", "vs_5_0", compileFlags, 0, &vertexShader, nullptr));
    ThrowIfFailed(D3DCompile(source, sizeof(source), nullptr, nullptr, nullptr, "PSMain", "ps_5_0", compileFlags, 0, &pixelShader, nullptr));

    D3D12_INPUT_ELEMENT_DESC inputDesc[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
    };

    D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc{};
    psoDesc.pRootSignature = m_root.Get();
    psoDesc.InputLayout = { inputDesc, _countof(inputDesc) };
    psoDesc.VS = CD3DX12_SHADER_BYTECODE(vertexShader.Get());
    psoDesc.PS = CD3DX12_SHADER_BYTECODE(pixelShader.Get());
    psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
    psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
    psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);
    psoDesc.SampleMask = UINT_MAX;
    psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    psoDesc.NumRenderTargets = 1;
    psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
    psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
    psoDesc.SampleDesc.Count = 1;
    ThrowIfFailed(m_device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&m_state)));

    ThrowIfFailed(m_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_cmdAlloc)));
    ThrowIfFailed(m_device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&m_resAlloc)));
    ThrowIfFailed(m_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, m_cmdAlloc.Get(), m_state.Get(), IID_PPV_ARGS(&m_cmdList)));
    ThrowIfFailed(m_device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, m_resAlloc.Get(), m_state.Get(), IID_PPV_ARGS(&m_resList)));
    ThrowIfFailed(m_cmdList->Close());
    ThrowIfFailed(m_resList->Close());

    struct Vertex
    {
        XMFLOAT3 position;
        XMFLOAT2 uv;
    };

    Vertex vertices[] = {
        // +X (right)
        {{+0.5f, -0.5f, -0.5f}, {0.0f, 1.0f}},
        {{+0.5f, +0.5f, -0.5f}, {0.0f, 0.0f}},
        {{+0.5f, +0.5f, +0.5f}, {1.0f, 0.0f}},
        {{+0.5f, -0.5f, +0.5f}, {1.0f, 1.0f}},

        // -X (left)
        {{-0.5f, -0.5f, +0.5f}, {0.0f, 1.0f}},
        {{-0.5f, +0.5f, +0.5f}, {0.0f, 0.0f}},
        {{-0.5f, +0.5f, -0.5f}, {1.0f, 0.0f}},
        {{-0.5f, -0.5f, -0.5f}, {1.0f, 1.0f}},

        // +Y (top)
        {{-0.5f, +0.5f, -0.5f}, {0.0f, 1.0f}},
        {{-0.5f, +0.5f, +0.5f}, {0.0f, 0.0f}},
        {{+0.5f, +0.5f, +0.5f}, {1.0f, 0.0f}},
        {{+0.5f, +0.5f, -0.5f}, {1.0f, 1.0f}},

        // -Y (bottom)
        {{-0.5f, -0.5f, +0.5f}, {0.0f, 1.0f}},
        {{-0.5f, -0.5f, -0.5f}, {0.0f, 0.0f}},
        {{+0.5f, -0.5f, -0.5f}, {1.0f, 0.0f}},
        {{+0.5f, -0.5f, +0.5f}, {1.0f, 1.0f}},

        // +Z (front)
        {{-0.5f, -0.5f, +0.5f}, {0.0f, 1.0f}},
        {{+0.5f, -0.5f, +0.5f}, {1.0f, 1.0f}},
        {{+0.5f, +0.5f, +0.5f}, {1.0f, 0.0f}},
        {{-0.5f, +0.5f, +0.5f}, {0.0f, 0.0f}},

        // -Z (back)
        {{+0.5f, -0.5f, -0.5f}, {0.0f, 1.0f}},
        {{-0.5f, -0.5f, -0.5f}, {1.0f, 1.0f}},
        {{-0.5f, +0.5f, -0.5f}, {1.0f, 0.0f}},
        {{+0.5f, +0.5f, -0.5f}, {0.0f, 0.0f}},
    };

    WORD indices[] = {
         0, 1, 2,  0, 2, 3, // +X
         4, 5, 6,  4, 6, 7, // -X
         8, 9,10,  8,10,11, // +Y
        12,13,14, 12,14,15, // -Y
        16,17,18, 16,18,19, // +Z
        20,21,22, 20,22,23, // -Z
    };

    m_vertices.Initialize(m_device.Get(), sizeof(vertices));
    m_indices.Initialize(m_device.Get(), sizeof(indices));
    m_vertices.GetVertexBufferView(&m_verticesView, sizeof(Vertex), sizeof(vertices));
    m_indices.GetIndexBufferView(&m_indicesView, DXGI_FORMAT_R16_UINT, sizeof(indices));

    WICImageLoader loader;
    WICImage image = loader.LoadFile(L"C:\\Data\\DXCamera\\IRIS.PNG");

    uint32_t missing[] = {
        0xff000000, 0xfff800f8,
        0xfff800f8, 0xff000000,
    };

    m_texture.Initialize(m_device.Get(), image.Width, image.Height);
    m_missing.Initialize(m_device.Get(), 2, 2);

    m_srvHeap.Initialize(m_device.Get(), 2);
    m_srvHeap.CreateTextureView(0, m_texture.Get());
    m_srvHeap.CreateTextureView(1, m_missing.Get());

    ThrowIfFailed(m_resAlloc->Reset());
    ThrowIfFailed(m_resList->Reset(m_resAlloc.Get(), m_state.Get()));

    ComPtr<ID3D12Resource> tmp[4];
    m_vertices.Upload(m_resList.Get(), &tmp[0], sizeof(vertices), vertices);
    m_indices.Upload(m_resList.Get(), &tmp[1], sizeof(indices), indices);
    m_texture.Upload(m_resList.Get(), &tmp[2], image.RowPitch, image.SlicePitch, image.Pixels);
    m_missing.Upload(m_resList.Get(), &tmp[3], 8, 16, missing);

    ThrowIfFailed(m_resList->Close());
    
    ID3D12CommandList *lists[] = { m_resList.Get() };
    m_queue->ExecuteCommandLists(_countof(lists), lists);
    WaitForPreviousFrame();
}

void DXCamera::OnUpdate(float delta)
{
    if (IsJustPressed(VK_ESCAPE))
        Exit();

    m_camera.Update(this, delta);
}

void DXCamera::OnRender()
{
    PopulateCommandList();
    ID3D12CommandList *lists[] = { m_cmdList.Get() };
    m_queue->ExecuteCommandLists(_countof(lists), lists);

    ThrowIfFailed(m_swapchain->Present(1, 0));
    WaitForPreviousFrame();
}

void DXCamera::PopulateCommandList()
{
    ThrowIfFailed(m_cmdAlloc->Reset());
    ThrowIfFailed(m_cmdList->Reset(m_cmdAlloc.Get(), m_state.Get()));

    m_cmdList->RSSetViewports(1, &m_viewport);
    m_cmdList->RSSetScissorRects(1, &m_scissor);
    m_cmdList->SetGraphicsRootSignature(m_root.Get());

    m_cmdList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(
                                m_targets[m_frameIndex].Get(),
                                D3D12_RESOURCE_STATE_PRESENT,
                                D3D12_RESOURCE_STATE_RENDER_TARGET));

    CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(m_rtvHeap->GetCPUDescriptorHandleForHeapStart(),
        m_frameIndex, m_device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV));
    CD3DX12_CPU_DESCRIPTOR_HANDLE dsvHandle(m_dsvHeap->GetCPUDescriptorHandleForHeapStart());
    m_cmdList->OMSetRenderTargets(1, &rtvHandle, FALSE, &dsvHandle);

    const float clearColor[] = { 0.0f, 0.2f, 0.4f, 1.0f };
    m_cmdList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);
    m_cmdList->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

    XMMATRIX mvp = XMMatrixTranspose(m_camera.ViewProjection);
    m_cmdList->SetGraphicsRoot32BitConstants(1, 16, &mvp, 0);

    ID3D12DescriptorHeap* heaps[] = { m_srvHeap.Get() };
    m_cmdList->SetDescriptorHeaps(_countof(heaps), heaps);
    m_cmdList->SetGraphicsRootDescriptorTable(0, m_srvHeap.GetGPUResourceTable());

    m_cmdList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    m_cmdList->IASetVertexBuffers(0, 1, &m_verticesView);
    m_cmdList->IASetIndexBuffer(&m_indicesView);
    m_cmdList->DrawIndexedInstanced(36, 1, 0, 0, 0);

    m_cmdList->ResourceBarrier(1, &CD3DX12_RESOURCE_BARRIER::Transition(
                                m_targets[m_frameIndex].Get(),
                                D3D12_RESOURCE_STATE_RENDER_TARGET,
                                D3D12_RESOURCE_STATE_PRESENT));

    ThrowIfFailed(m_cmdList->Close());
}

void DXCamera::WaitForPreviousFrame()
{
    const UINT64 fence = m_fenceValue++;
    ThrowIfFailed(m_queue->Signal(m_fence.Get(), fence));

    if (m_fence->GetCompletedValue() < fence) {
        ThrowIfFailed(m_fence->SetEventOnCompletion(fence, m_fenceEvent));
        WaitForSingleObject(m_fenceEvent, INFINITE);
    }

    m_frameIndex = m_swapchain->GetCurrentBackBufferIndex();
}
