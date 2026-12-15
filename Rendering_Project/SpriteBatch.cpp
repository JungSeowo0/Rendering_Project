#include "SpriteBatch.h"
#include <algorithm>

using namespace DirectX;

namespace {

struct PerObject
{
    XMMATRIX transform;
};

} // namespace

void SpriteBatch::Create(ID3D11Device* device)
{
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

    // --- 동적 정점 버퍼 ----------------------------------------------------
    // 매 프레임 내용이 통째로 바뀌므로 DYNAMIC + CPU 쓰기.
    // 스프라이트 하나당 정점 4개.
    D3D11_BUFFER_DESC vbDesc = {};
    vbDesc.ByteWidth      = sizeof(Vertex) * kMaxSprites * 4;
    vbDesc.Usage          = D3D11_USAGE_DYNAMIC;
    vbDesc.BindFlags      = D3D11_BIND_VERTEX_BUFFER;
    vbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    HR_CHECK(device->CreateBuffer(&vbDesc, nullptr, &m_vb));

    // --- 인덱스 버퍼 -------------------------------------------------------
    // 쿼드의 인덱스 패턴(0,1,2, 0,2,3)은 스프라이트가 몇 개든 동일하다.
    // 그래서 최대 개수만큼 한 번 만들어 두고 매 프레임 재사용한다.
    {
        std::vector<uint16_t> indices(kMaxSprites * 6);
        for (int i = 0; i < kMaxSprites; ++i)
        {
            const uint16_t v = static_cast<uint16_t>(i * 4);
            indices[i * 6 + 0] = v + 0;
            indices[i * 6 + 1] = v + 1;
            indices[i * 6 + 2] = v + 2;
            indices[i * 6 + 3] = v + 0;
            indices[i * 6 + 4] = v + 2;
            indices[i * 6 + 5] = v + 3;
        }

        D3D11_BUFFER_DESC ibDesc = {};
        ibDesc.ByteWidth = static_cast<UINT>(indices.size() * sizeof(uint16_t));
        ibDesc.Usage     = D3D11_USAGE_IMMUTABLE;
        ibDesc.BindFlags = D3D11_BIND_INDEX_BUFFER;

        D3D11_SUBRESOURCE_DATA ibData = {};
        ibData.pSysMem = indices.data();
        HR_CHECK(device->CreateBuffer(&ibDesc, &ibData, &m_ib));
    }

    // --- 상수 버퍼 ---------------------------------------------------------
    D3D11_BUFFER_DESC cbDesc = {};
    cbDesc.ByteWidth      = sizeof(PerObject);
    cbDesc.Usage          = D3D11_USAGE_DYNAMIC;
    cbDesc.BindFlags      = D3D11_BIND_CONSTANT_BUFFER;
    cbDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    HR_CHECK(device->CreateBuffer(&cbDesc, nullptr, &m_cb));

    // --- 샘플러: 도트 그래픽이므로 POINT ------------------------------------
    D3D11_SAMPLER_DESC sampDesc = {};
    sampDesc.Filter   = D3D11_FILTER_MIN_MAG_MIP_POINT;
    sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_CLAMP;
    sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    HR_CHECK(device->CreateSamplerState(&sampDesc, &m_sampler));

    // --- 알파 블렌딩 -------------------------------------------------------
    // 결과 = src.rgb * src.a + dst.rgb * (1 - src.a)
    D3D11_BLEND_DESC blendDesc = {};
    auto& rt = blendDesc.RenderTarget[0];
    rt.BlendEnable           = TRUE;
    rt.SrcBlend              = D3D11_BLEND_SRC_ALPHA;
    rt.DestBlend             = D3D11_BLEND_INV_SRC_ALPHA;
    rt.BlendOp               = D3D11_BLEND_OP_ADD;
    rt.SrcBlendAlpha         = D3D11_BLEND_ONE;
    rt.DestBlendAlpha        = D3D11_BLEND_INV_SRC_ALPHA;
    rt.BlendOpAlpha          = D3D11_BLEND_OP_ADD;
    rt.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    HR_CHECK(device->CreateBlendState(&blendDesc, &m_blendAlpha));

    // --- 가산 블렌딩 -------------------------------------------------------
    // 결과 = src.rgb * src.a + dst.rgb
    // 검은 배경 위에서는 투명하게, 밝은 곳에서는 더 밝게 보인다. 이펙트용.
    // 알파 채널은 백버퍼에서 쓰이지 않으므로 기존 값을 유지한다.
    {
        D3D11_BLEND_DESC addDesc = {};
        auto& ar = addDesc.RenderTarget[0];
        ar.BlendEnable           = TRUE;
        ar.SrcBlend              = D3D11_BLEND_SRC_ALPHA;
        ar.DestBlend             = D3D11_BLEND_ONE;
        ar.BlendOp               = D3D11_BLEND_OP_ADD;
        ar.SrcBlendAlpha         = D3D11_BLEND_ZERO;
        ar.DestBlendAlpha        = D3D11_BLEND_ONE;
        ar.BlendOpAlpha          = D3D11_BLEND_OP_ADD;
        ar.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        HR_CHECK(device->CreateBlendState(&addDesc, &m_blendAdditive));
    }

    // --- 깊이 테스트 비활성화 ------------------------------------------------
    // 2D 반투명 스프라이트는 깊이 버퍼로 순서를 정할 수 없다.
    // 깊이 테스트가 켜져 있으면 뒤 스프라이트가 아예 그려지지 않아
    // 알파 블렌딩이 성립하지 않기 때문이다. 순서는 CPU 정렬로 해결한다.
    D3D11_DEPTH_STENCIL_DESC dsDesc = {};
    dsDesc.DepthEnable    = FALSE;
    dsDesc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    dsDesc.DepthFunc      = D3D11_COMPARISON_ALWAYS;
    HR_CHECK(device->CreateDepthStencilState(&dsDesc, &m_depthOff));

    m_queue.reserve(kMaxSprites);
    m_verts.reserve(kMaxSprites * 4);

    LogInfo("SpriteBatch created (max %d sprites)", kMaxSprites);
}

void SpriteBatch::Begin(const XMMATRIX& viewProj)
{
    m_viewProj = viewProj;
    m_queue.clear();
    m_stats = {};
}

void SpriteBatch::Draw(const SpriteDraw& sprite)
{
    if (static_cast<int>(m_queue.size()) >= kMaxSprites)
        return;   // 넘치면 조용히 버린다 (프레임을 터뜨리지 않기 위해)

    m_queue.push_back(sprite);
}

void SpriteBatch::End(ID3D11DeviceContext* ctx)
{
    m_stats.spriteCount = static_cast<int>(m_queue.size());
    if (m_queue.empty())
        return;

    // --- 정렬 --------------------------------------------------------------
    // layer가 우선, 같은 레이어 안에서는 sortY가 큰 것(= 화면 위쪽, 멀리 있는 것)
    // 부터 그린다. 뒤에 그린 것이 앞에 보인다.
    //
    // stable_sort를 쓰는 이유: 같은 깊이에 있는 스프라이트들의 순서가 프레임마다
    // 뒤바뀌면 깜빡임이 생긴다.
    std::stable_sort(m_queue.begin(), m_queue.end(),
        [](const SpriteDraw& a, const SpriteDraw& b)
        {
            if (a.layer != b.layer) return a.layer < b.layer;
            return a.sortY > b.sortY;       // 기존: sortY가 큰 것부터 그림 (화면 위쪽)
            //return a.sortY < b.sortY;       // 실험: 기준이 정반대로 동작
        });

    // --- 상태 설정 ---------------------------------------------------------
    D3D11_MAPPED_SUBRESOURCE mapped = {};
    HR_CHECK(ctx->Map(m_cb.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped));
    static_cast<PerObject*>(mapped.pData)->transform = XMMatrixTranspose(m_viewProj);
    ctx->Unmap(m_cb.Get(), 0);

    // 블렌드 상태는 배치 단위로 바꾼다. 시작은 항상 Alpha.
    const float blendFactor[4] = { 0, 0, 0, 0 };
    ID3D11BlendState* const blendStates[2] = { m_blendAlpha.Get(), m_blendAdditive.Get() };
    BlendMode currentBlend = BlendMode::Alpha;
    ctx->OMSetBlendState(blendStates[0], blendFactor, 0xFFFFFFFF);
    ctx->OMSetDepthStencilState(m_depthOff.Get(), 0);

    m_shader.Bind(ctx);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->IASetIndexBuffer(m_ib.Get(), DXGI_FORMAT_R16_UINT, 0);
    ctx->VSSetConstantBuffers(0, 1, m_cb.GetAddressOf());
    ctx->PSSetSamplers(0, 1, m_sampler.GetAddressOf());

    // --- 정점 생성 + 배치 묶기 ----------------------------------------------
    m_verts.clear();

    ID3D11ShaderResourceView* currentTex = nullptr;
    int spritesInBatch = 0;

    for (const SpriteDraw& s : m_queue)
    {
        // 텍스처 또는 블렌드 모드가 바뀌면 지금까지 모은 것을 발행하고 새 배치를 시작한다.
        // 배칭을 끄면 스프라이트마다 발행한다 (비교용).
        const bool needFlush =
            (currentTex && (s.texture != currentTex || s.blend != currentBlend)) ||
            (!m_batchingEnabled && spritesInBatch > 0);

        if (needFlush)
        {
            Flush(ctx, currentTex, m_verts.data(), spritesInBatch);
            m_verts.clear();
            spritesInBatch = 0;
        }

        // 이전 배치는 위에서 이미 이전 블렌드 상태로 발행되었으므로 이제 바꿔도 안전하다.
        if (s.blend != currentBlend)
        {
            ctx->OMSetBlendState(blendStates[static_cast<int>(s.blend)], blendFactor, 0xFFFFFFFF);
            currentBlend = s.blend;
        }

        currentTex = s.texture;

        const float hw = s.width  * 0.5f;
        const float hh = s.height * 0.5f;

        const float l = s.x - hw;
        const float r = s.x + hw;
        const float t = s.renderY + hh;
        const float b = s.renderY - hh;

        // flipX는 UV를 뒤집어 처리한다. 정점 위치를 뒤집으면 와인딩이 바뀌어
        // 백페이스 컬링에 걸릴 수 있다.
        const float u0 = s.flipX ? s.u1 : s.u0;
        const float u1 = s.flipX ? s.u0 : s.u1;

        m_verts.push_back({ { l, t, 0.0f }, { u0, s.v0 }, s.color });
        m_verts.push_back({ { r, t, 0.0f }, { u1, s.v0 }, s.color });
        m_verts.push_back({ { r, b, 0.0f }, { u1, s.v1 }, s.color });
        m_verts.push_back({ { l, b, 0.0f }, { u0, s.v1 }, s.color });

        ++spritesInBatch;
    }

    if (spritesInBatch > 0)
        Flush(ctx, currentTex, m_verts.data(), spritesInBatch);
}

void SpriteBatch::Flush(ID3D11DeviceContext* ctx,
                        ID3D11ShaderResourceView* texture,
                        const Vertex* verts, int spriteCount)
{
    if (!texture || spriteCount <= 0)
        return;

    // ★ MAP_WRITE_DISCARD
    // GPU는 CPU보다 한참 뒤처져 실행된다. 이전 프레임의 드로우콜이 아직
    // 이 버퍼를 읽는 중일 수 있는데, 그 자리에 덮어쓰려 하면 CPU가 GPU를
    // 기다려야 한다(스톨).
    // DISCARD는 "이전 내용은 필요 없다"는 선언이라, 드라이버가 즉시 새 메모리를
    // 내주고 이전 메모리는 GPU가 다 쓴 뒤 알아서 회수한다. 그래서 대기가 없다.
    D3D11_MAPPED_SUBRESOURCE mapped = {};
    HR_CHECK(ctx->Map(m_vb.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped));
    memcpy(mapped.pData, verts, sizeof(Vertex) * spriteCount * 4);
    ctx->Unmap(m_vb.Get(), 0);

    const UINT stride = sizeof(Vertex);
    const UINT offset = 0;
    ctx->IASetVertexBuffers(0, 1, m_vb.GetAddressOf(), &stride, &offset);
    ctx->PSSetShaderResources(0, 1, &texture);

    ctx->DrawIndexed(spriteCount * 6, 0, 0);

    ++m_stats.drawCalls;
}
