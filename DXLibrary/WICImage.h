#pragma once
#include <wincodec.h>
#include <vector>

struct WICImage
{
    const UINT Width;
    const UINT Height;
    const UINT RowPitch;
    const UINT SlicePitch;
    const BYTE * const Pixels;
};

class WICImageLoader
{
public:
    ~WICImageLoader() { for (auto i : images) { delete[] i; } }
    WICImage LoadFile(const WCHAR *path);

private:
    std::vector<BYTE*> images;
};