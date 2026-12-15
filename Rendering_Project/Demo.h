#pragma once

#include "SpriteBatch.h"
#include "Animation.h"
#include <vector>

// Demo가 쓰는 텍스처 묶음. 소유권은 Renderer에 있고 Demo는 빌려 쓴다.
struct DemoTextures
{
    ID3D11ShaderResourceView* npc = nullptr;    // test.png (단일 이미지)
    int npcW = 0;
    int npcH = 0;
    ID3D11ShaderResourceView* hero = nullptr;   // hero_sheet.png (8열 x 3행, 셀 64x96)
    ID3D11ShaderResourceView* fx = nullptr;     // fx_sheet.png (6열 x 1행, 셀 128x128)
};

// 벨트스크롤 데모 씬.
//
// 바닥 평면 위의 캐릭터를 X축(좌우)과 깊이축(화면 위아래)으로 움직이고,
// 점프하면 높이만 올라간다. 깊이(sortY)는 바닥 위치(floorY)로 고정하고
// 화면에 그려지는 위치(renderY)만 점프 높이만큼 올려서, 점프 중에도
// 앞뒤 순서가 바뀌지 않게 한다.
//
// Phase 5: 플레이어는 스프라이트 시트 프레임 애니메이션(대기/걷기/점프),
// 이펙트는 가산 블렌딩 시트 애니메이션이다.
//
// 조작
//   방향키   이동 (좌우 / 깊이)
//   Space    점프
//   Z        이펙트 1개 (플레이어 위치)
//   X        이펙트 20개 (겹칠수록 밝아지는 가산 블렌딩 확인용)
//   M        이펙트 블렌딩 전환 (Additive <-> Alpha)
//   T        NPC 텍스처 섞기 ON/OFF (정렬 때문에 배치가 끊기는 것을 확인)
//   B        배칭 ON/OFF   (드로우콜 수가 창 제목에 표시된다)
//   V        수직동기화 ON/OFF (OFF여야 프레임 타임 비교가 의미 있다)
//   +  / -   NPC 100개 추가 / 제거 (스트레스 테스트)
class Demo
{
public:
    void Init(const DemoTextures& tex);
    void Update(SpriteBatch& batch);
    void Draw(SpriteBatch& batch) const;

    bool Vsync()    const { return m_vsync; }
    bool Batching() const { return m_batching; }
    int  ActorCount() const { return static_cast<int>(m_npcs.size()) + 1; }

    bool MixTextures() const { return m_mixTextures; }
    bool FxAdditive()  const { return m_fxBlend == BlendMode::Additive; }

private:
    struct Npc
    {
        float x;
        float floorY;
        float phase;
        float tint;
        bool  alt;      // T 모드에서 hero 시트를 쓰는 NPC인가
    };

    struct Fx
    {
        float x;
        float y;        // 화면 Y (renderY)
        float age;      // 재생 시작 후 경과 시간(초)
    };

    enum class PlayerAnim { Idle, Walk, Jump };

    void AddNpcs(int count);
    void SpawnFx(float x, float y);

    // 텍스처 (소유하지 않음)
    ID3D11ShaderResourceView* m_npcTex  = nullptr;
    ID3D11ShaderResourceView* m_heroTex = nullptr;
    ID3D11ShaderResourceView* m_fxTex   = nullptr;

    float m_drawW = 0.0f;       // NPC(test.png) 그리기 크기
    float m_drawH = 0.0f;       // 모든 캐릭터 공통 높이
    float m_heroW = 0.0f;       // hero 시트 셀 비율에 맞춘 너비

    // 플레이어
    float m_px = 0.0f;
    float m_floorY = -150.0f;   // 바닥 위치 = 정렬 기준
    float m_jumpH = 0.0f;       // 점프 높이 (0이면 지면)
    float m_vy = 0.0f;
    bool  m_airborne = false;
    bool  m_flipX = false;

    PlayerAnim m_anim = PlayerAnim::Idle;
    float      m_animTime = 0.0f;   // 현재 동작이 시작된 뒤 경과 시간

    std::vector<Npc> m_npcs;
    std::vector<Fx>  m_fx;

    BlendMode m_fxBlend = BlendMode::Additive;
    bool  m_mixTextures = false;

    float m_time = 0.0f;
    bool  m_batching = true;
    bool  m_vsync = true;

    long long m_lastTick = 0;
};
