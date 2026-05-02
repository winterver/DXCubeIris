cmake_minimum_required(VERSION 4.1)
project(DXLibrary)

set(SOURCES
    Buffer.h
    Buffer.cpp
    Camera.h
    Camera.cpp
    Texture.h
    Texture.cpp
    WICImage.h
    WICImage.cpp
    ResourceHeap.h
    ResourceHeap.cpp
    DXApplication.h
    DXApplication.cpp
)

add_library(DXLibrary ${SOURCES})
target_include_directories(DXLibrary PUBLIC . D3DX12)
target_compile_definitions(DXLibrary PUBLIC _UNICODE WIN32_LEAN_AND_MEAN)
target_link_libraries(DXLibrary PUBLIC d3d12.lib dxgi.lib dxguid.lib D3DCompiler.lib)
