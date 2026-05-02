cmake_minimum_required(VERSION 4.1)
project(DXCamera)

set(SOURCES
    DXCamera/Main.cpp
    DXCamera/DXCamera.h
    DXCamera/DXCamera.cpp
)

add_subdirectory(DXLibrary)
add_executable(DXCamera ${SOURCES})
target_link_libraries(DXCamera PRIVATE DXLibrary)