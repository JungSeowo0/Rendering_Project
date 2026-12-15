#include "Quad.h"
#include <vector>

using namespace DirectX;

namespace {

// 상수 버퍼는 16바이트 단위로 정렬되어야 한다. 행렬 하나면 64바이트라 맞는다.
struct PerObject
{
    XMMATRIX transform;
};

} // namespace

void Quad::Create(ID3D11Device* device)
{
    // 정점 구조체의 메모리 배치를 D3D에 알려주는 표.
    // AlignedByteOffset 을 D3D11_APPEND_ALIGNED_ELEMENT 로 두면 앞 항목 크기를
    // 보고 자동으로 계산한다 (직접 세는 것보다 실수가 적다).
    const D3D11_INPUT_ELEMENT_DESC layout[] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT,    0, 0,
          D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0, D3D11_APPEND_ALIGNED_ELEMENT,
          D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D11_APPEND_ALIGNED_ELEMENT,
          D3D11_INPUT_PER_VERTEX_DATA, 0 },
    };

    m_shader.CreateFromFile(device, L"Basic.hlsl", "VSMain", "PSMain",
                            layout, ARRAYSIZE(layout));

    CreateBuffers(device);
    CreateCheckerTexture(device);
}

void Quad::CreateBuffers(ID3D11Device* device)
{
    // NDC 좌표계: 화면 중앙이 (0,0), 좌하단 (-1,-1), 우상단 (1,1).
    // UV 좌표계: 좌상단 (0,0), 우하단 (1,1)  ← Y축 방향이 반대인 점에 주의.
    const Vertex vertices[] = {
        { { -0.5f,  0.5f, 0.0f }, { 0.0f, 0.0f }, { 1, 1, 1, 1 } },  // 좌상
        { {  0.5f,  0.5f, 0.0f }, { 1.0f, 0.0f }, { 1, 1, 1, 1 } },  // 우상
        { {  0.5f, -0.5f, 0.0f }, { 1.0f, 1.0f }, { 1, 1, 1, 1 } },  // 우하
        { { -0.5f, -0.5f, 0.0f }, { 0.0f, 1.0f }, { 1, 1, 1, 1 } },  // 좌하
    };

    // 사각형 = 삼각형 2개. 시계방향으로 감아야 앞면으로 취급된다(기본 설정 기준).
    const uint16_t indices[] = { 0, 1, 2,  0, 2, 3 };

    // --- 정점 버퍼 ---------------------------------------------------------
    // IMMUTABLE: 만든 뒤 절대 바뀌지 않는다고 선언 → 드라이버가 가장 빠른
    // 메모리에 배치할 수 있다. 내용이 고정이므로 초기 데이터를 반드시 넘긴다.
    D3D11_BUFFER_DESC vbDesc = {};
    vbDesc.ByteWidth = sizeof(vertices);
    vbDesc.Usage     = D3D11_USAGE_IMMUTABLE;
    vbDesc.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA vbData = {};
    vbData.pSysMem = vertices;
    HR_CHECK(device->CreateBuffer(&vbDesc, &vbData, &m_vb));

    // --- 인덱스 버퍼 -------------------------------------------------------
    D3D11_BUFFER_DESC ibDesc = {};
    ibDesc.ByteWidth = sizeof(indices);
    ibDesc.Usage     = D3D11_USAGE_IMMUTABLE;
    ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA ibData = {};
    ibData.pSysMem = indices;
    HR_CHECK(device->CreateBuffer(&ibDesc, &ibData, &m_ib));

    // --- 상수 버퍼 ---------------------------------------------------------
    // 매 프레임 CPU가 행렬을 새로 써넣으므로 DYNAMIC + CPU 쓰기 권한.
    // 이 조합이 Phase 3 스프라이트 배칭에서 정점 버퍼에 그대로 쓰인다.
    D3D11_BUFFER_DESC cbDesc = {};
    cbDesc.ByteWidth      = sizeof(PerObject);
    cbDesc.Usage          = D3D11_USAGE_DYNAMIC;
    cbDesc.BindFlags      = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    HR_CHECK(device->CreateBuffer(&cbDesc, nullptr, &m_cb));
}

void Quad::CreateCheckerTexture(ID3D11Device* device)
{
    // 이미지 로더 없이 체커보드를 코드로 만든다. Phase 2에서 실제 PNG 로딩으로 교체.
    constexpr int kSize = 64;
    constexpr int kCell = 8;

    std::vector<uint32_t> pixels(kSize * kSize);
    for (int y = 0; y < kSize; ++y)
    {
        for (int x = 0; x < kSize; ++x)
        {
            const bool on = ((x / kCell) + (y / kCell)) % 2 == 0;
            // 바이트 순서는 R8G8B8A8_UNORM 기준 ABGR 로 들어간다
            pixels[y * kSize + x] = on ? 0xFF4477DDu : 0xFF223344u;
        }
    }

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width            = kSize;
    desc.Height           = kSize;
    desc.MipLevels        = 1;
    desc.ArraySize        = 1;
    desc.Format           = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage            = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags        = D3D11_BIND_SHADER_RESOURCE;   // ← SRV 로 쓰겠다는 선언

    D3D11_SUBRESOURCE_DATA data = {};
    data.pSysMem     = pixels.data();
    data.SysMemPitch = kSize * sizeof(uint32_t);   // 한 행의 바이트 수

    ComPtr<ID3D11Texture2D> tex;
	HR_CHECK(device->CreateTexture2D(&desc, &data, &tex));
	HR_CHECK(device->CreateShaderResourceView(tex.Get(), nullptr, &m_srv));

	// 샘플러: 텍셀과 픽셀이 1:1이 아닐 때 어떻게 보간할지 정한다.
	// 도트 그래픽이 목표라면 POINT 가 맞다 (LINEAR 로 바꾸면 뭉개지는 걸 볼 수 있다).
	D3D11_SAMPLER_DESC sampDesc = {};
	sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    //sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
	sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
	sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
	HR_CHECK(device->CreateSamplerState(&sampDesc, &m_sampler));
}

void Quad::Draw(ID3D11DeviceContext* ctx, const XMMATRIX& transform)
{
	// 상수 버퍼 갱신.
    // MAP_WRITE_DISCARD = "이전 내용은 버려도 된다" → GPU가 아직 이전 프레임을
    // 쓰고 있어도 드라이버가 새 메모리를 내주므로 CPU가 기다리지 않는다.
    D3D11_MAPPED_SUBRESOURCE mapped = {};
    HR_CHECK(ctx->Map(m_cb.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped));
    {
        auto* cb = static_cast<PerObject*>(mapped.pData);
        // HLSL은 기본적으로 열 우선(column-major). C++ 쪽은 행 우선이므로 전치해서 넘긴다.
        cb->transform = XMMatrixTranspose(transform);
        //cb->transform = transform;
    }
    ctx->Unmap(m_cb.Get(), 0);

    const UINT stride = sizeof(Vertex);
    const UINT offset = 0;

    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->IASetVertexBuffers(0, 1, m_vb.GetAddressOf(), &stride, &offset);
    ctx->IASetIndexBuffer(m_ib.Get(), DXGI_FORMAT_R16_UINT, 0);

    m_shader.Bind(ctx);

    ctx->VSSetConstantBuffers(0, 1, m_cb.GetAddressOf());
    ctx->PSSetShaderResources(0, 1, m_srv.GetAddressOf());
    ctx->PSSetSamplers(0, 1, m_sampler.GetAddressOf());

    ctx->DrawIndexed(6, 0, 0);
}
