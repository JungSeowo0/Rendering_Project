#include "Texture.h"

#include <wincodec.h>
#include <vector>

#pragma comment(lib, "windowscodecs.lib")

namespace {

// WIC 팩토리는 프로세스당 하나면 충분하다.
IWICImagingFactory* GetWICFactory()
{
    static ComPtr<IWICImagingFactory> factory;
    if (!factory)
    {
        // WIC는 COM 기반이라 사용 전에 COM을 초기화해야 한다.
        // 이미 초기화되어 있으면 S_FALSE가 오므로 실패로 보지 않는다.
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);

        HR_CHECK(CoCreateInstance(CLSID_WICImagingFactory, nullptr,
                                  CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory)));
    }
    return factory.Get();
}

} // namespace

void Texture::LoadFromFile(ID3D11Device* device, const wchar_t* path)
{
    IWICImagingFactory* factory = GetWICFactory();

    // 1) 파일을 열어 디코더를 만든다
    ComPtr<IWICBitmapDecoder> decoder;
    HR_CHECK(factory->CreateDecoderFromFilename(
        path, nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder));

    // 2) 첫 프레임을 꺼낸다 (GIF 등은 여러 장일 수 있다)
    ComPtr<IWICBitmapFrameDecode> frame;
    HR_CHECK(decoder->GetFrame(0, &frame));

    // 3) 원본 포맷이 무엇이든 32bpp RGBA로 변환한다.
    //    D3D 텍스처 포맷(DXGI_FORMAT_R8G8B8A8_UNORM)과 맞추기 위해서다.
    ComPtr<IWICFormatConverter> converter;
    HR_CHECK(factory->CreateFormatConverter(&converter));
    HR_CHECK(converter->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA,
                                   WICBitmapDitherTypeNone, nullptr, 0.0,
                                   WICBitmapPaletteTypeCustom));

    UINT w = 0, h = 0;
    HR_CHECK(converter->GetSize(&w, &h));

    // 4) 픽셀을 CPU 메모리로 복사
    const UINT stride = w * 4;
    std::vector<uint8_t> pixels(static_cast<size_t>(stride) * h);
    HR_CHECK(converter->CopyPixels(nullptr, stride,
                                   static_cast<UINT>(pixels.size()), pixels.data()));

    // 5) 그 픽셀로 텍스처와 SRV를 만든다.
    //    한 번 만들고 바뀌지 않으므로 IMMUTABLE.
    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width            = w;
    desc.Height           = h;
    desc.MipLevels        = 1;
    desc.ArraySize        = 1;
    desc.Format           = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage            = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags        = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA data = {};
    data.pSysMem     = pixels.data();
    data.SysMemPitch = stride;

    ComPtr<ID3D11Texture2D> tex;
    HR_CHECK(device->CreateTexture2D(&desc, &data, &tex));
    HR_CHECK(device->CreateShaderResourceView(tex.Get(), nullptr, &m_srv));

    m_width  = static_cast<int>(w);
    m_height = static_cast<int>(h);

    LogInfo("Texture loaded: %S (%ux%u)", path, w, h);
}
