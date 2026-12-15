#pragma once

#include "Common.h"
#include "Shader.h"

#include <d3d11.h>
#include <DirectXMath.h>

// Phase 1 검증용 쿼드 하나.
// 정점/인덱스 버퍼, 상수 버퍼, 텍스처, 샘플러를 모두 직접 만들어 본다.
// Phase 3에서 SpriteBatch 로 대체될 예정이므로 구조는 단순하게 둔다.
class Quad
{
public:
    struct Vertex
    {
        DirectX::XMFLOAT3 pos;
        DirectX::XMFLOAT2 uv;
        DirectX::XMFLOAT4 color;
    };

    void Create(ID3D11Device* device);
    void Draw(ID3D11DeviceContext* ctx, const DirectX::XMMATRIX& transform);

private:
    void CreateBuffers(ID3D11Device* device);
    void CreateCheckerTexture(ID3D11Device* device);   // 외부 로더 없이 코드로 생성

    Shader                           m_shader;
    ComPtr<ID3D11Buffer>             m_vb;
    ComPtr<ID3D11Buffer>             m_ib;
    ComPtr<ID3D11Buffer>             m_cb;
    ComPtr<ID3D11ShaderResourceView> m_srv;
    ComPtr<ID3D11SamplerState>       m_sampler;
};
