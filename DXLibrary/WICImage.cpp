#include "WICImage.h"
#include <d3dx12.h>
#include <wrl.h>
#include <DXHelper.h>

using Microsoft::WRL::ComPtr;

static IWICImagingFactory* GetFactory()
{
    static ComPtr<IWICImagingFactory> factory = nullptr;

    if (!factory.Get()) {
        ThrowIfFailed(CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                                       CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)));
    }

    return factory.Get();
}

WICImage WICImageLoader::LoadFile(const WCHAR *path)
{
    IWICImagingFactory *factory = GetFactory();
    ComPtr<IWICBitmapDecoder> decoder;
    ComPtr<IWICFormatConverter> converter;
    ComPtr<IWICBitmapFrameDecode> frame;

    ThrowIfFailed(factory->CreateDecoderFromFilename(
                           path, nullptr, GENERIC_READ,
                           WICDecodeMetadataCacheOnDemand, &decoder));
    ThrowIfFailed(factory->CreateFormatConverter(&converter));
    ThrowIfFailed(decoder->GetFrame(0, &frame));

    converter->Initialize(frame.Get(),                  // Input bitmap to convert
                          GUID_WICPixelFormat32bppRGBA, // Destination pixel format
                          WICBitmapDitherTypeNone,      // Specified dither pattern
                          nullptr,                      // Specify a particular palette
                          0.0f,                         // Alpha threshold
                          WICBitmapPaletteTypeCustom);  // Palette translation type

    UINT width;
    UINT height;
    frame->GetSize(&width, &height);

    UINT stride = width * 4;
    UINT size = width * height * 4;

    images.push_back(new BYTE[size]);
    converter->CopyPixels(nullptr, stride, size, images.back());
    return WICImage { width, height, stride, size, images.back() };
}