#pragma once

#include "Common.h"
#include <d3d11.h>

// WIC(Windows Imaging Component)로 이미지 파일을 읽어 SRV를 만든다.
// WIC는 Windows SDK에 포함되어 있어 외부 라이브러리가 필요 없다.
// PNG, JPG, BMP, GIF 등을 지원한다.
class Texture
{
public:
    void LoadFromFile(ID3D11Device* device, const wchar_t* path);

    ID3D11ShaderResourceView* SRV() const { return m_srv.Get(); }
    int Width()  const { return m_width; }
    int Height() const { return m_height; }

private:
    ComPtr<ID3D11ShaderResourceView> m_srv;
    int m_width  = 0;
    int m_height = 0;
};
