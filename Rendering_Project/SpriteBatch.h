#pragma once

#include "Common.h"
#include "Shader.h"

#include <d3d11.h>
#include <DirectXMath.h>
#include <vector>

// 블렌딩 방식.
//   Alpha    : 결과 = src.rgb * src.a + dst.rgb * (1 - src.a)   일반 반투명
//   Additive : 결과 = src.rgb * src.a + dst.rgb                  빛/불꽃/폭발 (겹칠수록 밝아짐)
// 블렌드 상태가 바뀌면 배치가 끊긴다 (텍스처가 바뀔 때와 같다).
enum class BlendMode : int
{
    Alpha = 0,
    Additive = 1,
};

// 한 장의 스프라이트를 그리기 위한 정보.
//
// ★ renderY 와 sortY 가 분리되어 있는 것이 이 구조체의 핵심이다.
//   벨트스크롤 액션에서 캐릭터가 점프하면 화면상 높이(renderY)는 올라가지만
//   깊이(sortY)는 바닥에 머물러야 한다. 둘을 하나로 묶으면 점프한 캐릭터가
//   갑자기 뒤쪽 오브젝트에 가려지는 현상이 생긴다.
struct SpriteDraw
{
    ID3D11ShaderResourceView* texture = nullptr;

    float x = 0.0f;          // 월드 X (중심 기준)
    float renderY = 0.0f;    // 화면에 그려질 Y
    float sortY = 0.0f;      // 정렬에 쓸 Y (= 발 위치). 작을수록 앞에 그린다.

    float width  = 0.0f;
    float height = 0.0f;

    // 아틀라스에서 잘라낼 영역 (0..1 정규화 UV)
    float u0 = 0.0f, v0 = 0.0f, u1 = 1.0f, v1 = 1.0f;

    DirectX::XMFLOAT4 color = { 1, 1, 1, 1 };
    bool flipX = false;

    int layer = 0;           // 레이어가 다르면 sortY보다 우선한다 (배경/바닥/캐릭터/UI)

    BlendMode blend = BlendMode::Alpha;
};

// 스프라이트를 모아 두었다가 End()에서 한꺼번에 그린다.
//
// 동작:
//   1. Draw()로 쌓는다 (GPU에 아무것도 보내지 않음)
//   2. End()에서 layer → sortY 순으로 정렬
//   3. 인접한 같은 텍스처 + 같은 블렌드 모드끼리 묶어 하나의 DrawIndexed로 발행
//
// 정렬과 배칭은 서로 충돌한다. 정렬하면 텍스처가 섞이고, 텍스처로 묶으면
// 순서가 깨진다. 여기서는 "정렬을 지키되 인접한 것만 묶는" 쪽을 택했다.
// 아틀라스로 텍스처 수를 줄일수록 배치가 길어진다.
class SpriteBatch
{
public:
    struct Stats
    {
        int spriteCount = 0;
        int drawCalls   = 0;
    };

    void Create(ID3D11Device* device);

    void Begin(const DirectX::XMMATRIX& viewProj);
    void Draw(const SpriteDraw& sprite);
    void End(ID3D11DeviceContext* ctx);

    void SetBatchingEnabled(bool enabled) { m_batchingEnabled = enabled; }
    bool BatchingEnabled() const          { return m_batchingEnabled; }

    const Stats& LastStats() const { return m_stats; }

    static constexpr int kMaxSprites = 8192;

private:
    struct Vertex
    {
        DirectX::XMFLOAT3 pos;
        DirectX::XMFLOAT2 uv;
        DirectX::XMFLOAT4 color;
    };

    void Flush(ID3D11DeviceContext* ctx,
               ID3D11ShaderResourceView* texture,
               const Vertex* verts, int spriteCount);

    Shader                     m_shader;
    ComPtr<ID3D11Buffer>       m_vb;      // DYNAMIC. 매 프레임 CPU가 채운다.
    ComPtr<ID3D11Buffer>       m_ib;      // IMMUTABLE. 쿼드 인덱스 패턴은 고정이다.
    ComPtr<ID3D11Buffer>       m_cb;
    ComPtr<ID3D11SamplerState> m_sampler;
    ComPtr<ID3D11BlendState>   m_blendAlpha;
    ComPtr<ID3D11BlendState>   m_blendAdditive;
    ComPtr<ID3D11DepthStencilState> m_depthOff;

    std::vector<SpriteDraw>    m_queue;
    std::vector<Vertex>        m_verts;
    DirectX::XMMATRIX          m_viewProj = DirectX::XMMatrixIdentity();

    bool  m_batchingEnabled = true;
    Stats m_stats;
};
