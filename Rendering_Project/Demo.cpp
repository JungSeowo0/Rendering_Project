#include "Demo.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>

namespace {

constexpr float kSpeedX     = 420.0f;   // px/s
constexpr float kSpeedDepth = 260.0f;
constexpr float kGravity    = 2200.0f;
constexpr float kJumpSpeed  = 800.0f;
constexpr float kMinX = -600.0f, kMaxX = 600.0f;
constexpr float kMinFloorY = -300.0f, kMaxFloorY = 40.0f;
constexpr size_t kMaxNpcs = 3000;   // 스프라이트 2장(몸+그림자) x 3000 + 이펙트 < kMaxSprites
constexpr size_t kMaxFx   = 500;

// --- hero_sheet.png: 8열 x 3행, 셀 64x96 -----------------------------------
constexpr int   kHeroCols = 8, kHeroRows = 3;
constexpr float kHeroCellW = 64.0f, kHeroCellH = 96.0f;
constexpr Clip  kIdle = { 0, 4, 6.0f,  true };    // 행 0
constexpr Clip  kWalk = { 1, 8, 12.0f, true };    // 행 1
constexpr Clip  kJump = { 2, 2, 0.0f,  false };   // 행 2: 0 = 상승, 1 = 하강 (속도 부호로 직접 선택)

// --- fx_sheet.png: 6열 x 1행, 셀 128x128 -----------------------------------
constexpr int   kFxCols = 6, kFxRows = 1;
constexpr Clip  kFxClip = { 0, 6, 24.0f, false };   // 0.25초에 한 번 재생
constexpr float kFxSize = 160.0f;

bool g_prevDown[256] = {};

bool Down(int vk)
{
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
}

// 이번 프레임에 막 눌렸는가 (누르고 있는 동안 반복되지 않음)
bool Pressed(int vk)
{
    const bool down = Down(vk);
    const bool pressed = down && !g_prevDown[vk];
    g_prevDown[vk] = down;
    return pressed;
}

float Rand01()
{
    return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
}

} // namespace

void Demo::Init(const DemoTextures& tex)
{
    m_npcTex  = tex.npc;
    m_heroTex = tex.hero;
    m_fxTex   = tex.fx;

    // 높이를 128px로 고정하고 가로는 원본 비율을 따른다
    m_drawH = 128.0f;
    m_drawW = m_drawH * static_cast<float>(tex.npcW) / static_cast<float>(tex.npcH);
    m_heroW = m_drawH * kHeroCellW / kHeroCellH;

    std::srand(1234);   // 매번 같은 배치가 나오도록 시드를 고정
    AddNpcs(40);

    m_lastTick = std::chrono::steady_clock::now().time_since_epoch().count();
}

void Demo::AddNpcs(int count)
{
    for (int i = 0; i < count && m_npcs.size() < kMaxNpcs; ++i)
    {
        Npc n;
        n.x      = kMinX + Rand01() * (kMaxX - kMinX);
        n.floorY = kMinFloorY + Rand01() * (kMaxFloorY - kMinFloorY);
        n.phase  = Rand01() * 6.2831853f;
        n.tint   = 0.55f + Rand01() * 0.45f;
        n.alt    = Rand01() < 0.5f;
        m_npcs.push_back(n);
    }
}

void Demo::SpawnFx(float x, float y)
{
    if (m_fx.size() >= kMaxFx)
        return;
    m_fx.push_back({ x, y, 0.0f });
}

void Demo::Update(SpriteBatch& batch)
{
    // --- 경과 시간 ----------------------------------------------------------
    const long long now = std::chrono::steady_clock::now().time_since_epoch().count();
    float dt = static_cast<float>(now - m_lastTick) * 1e-9f;   // steady_clock은 보통 나노초 단위
    m_lastTick = now;
    dt = std::min(dt, 0.1f);   // 창을 끌다 멈췄다 돌아와도 캐릭터가 순간이동하지 않게
    m_time += dt;

    // --- 이동 ---------------------------------------------------------------
    const int dirX = (Down(VK_RIGHT) ? 1 : 0) - (Down(VK_LEFT) ? 1 : 0);
    const int dirY = (Down(VK_UP)    ? 1 : 0) - (Down(VK_DOWN) ? 1 : 0);

    m_px     += dirX * kSpeedX * dt;
    m_floorY += dirY * kSpeedDepth * dt;
    m_px     = std::clamp(m_px, kMinX, kMaxX);
    m_floorY = std::clamp(m_floorY, kMinFloorY, kMaxFloorY);

    if (dirX != 0)
        m_flipX = (dirX < 0);

    // --- 점프: 높이(m_jumpH)만 바뀌고 m_floorY는 그대로다 ----------------------
    if (Pressed(VK_SPACE) && !m_airborne)
    {
        m_airborne = true;
        m_vy = kJumpSpeed;
    }
    if (m_airborne)
    {
        m_vy    -= kGravity * dt;
        m_jumpH += m_vy * dt;
        if (m_jumpH <= 0.0f)
        {
            m_jumpH = 0.0f;
            m_vy = 0.0f;
            m_airborne = false;
        }
    }

    // --- 플레이어 애니메이션 상태 --------------------------------------------
    // 동작이 바뀌는 순간 시간을 0으로 되돌려 새 동작이 첫 프레임부터 시작하게 한다.
    {
        const bool moving = (dirX != 0 || dirY != 0);
        const PlayerAnim next = m_airborne ? PlayerAnim::Jump
                              : moving     ? PlayerAnim::Walk
                                           : PlayerAnim::Idle;
        if (next != m_anim)
        {
            m_anim = next;
            m_animTime = 0.0f;
        }
        m_animTime += dt;
    }

    // --- 이펙트 --------------------------------------------------------------
    const float bodyMidY = m_floorY + m_drawH * 0.5f + m_jumpH;
    if (Pressed('Z'))
        SpawnFx(m_px, bodyMidY);
    if (Pressed('X'))
    {
        for (int i = 0; i < 20; ++i)
            SpawnFx(m_px + (Rand01() - 0.5f) * 300.0f, bodyMidY + (Rand01() - 0.5f) * 200.0f);
    }
    if (Pressed('M'))
        m_fxBlend = (m_fxBlend == BlendMode::Additive) ? BlendMode::Alpha : BlendMode::Additive;

    for (Fx& f : m_fx)
        f.age += dt;
    m_fx.erase(std::remove_if(m_fx.begin(), m_fx.end(),
                              [](const Fx& f) { return ClipFinished(kFxClip, f.age); }),
               m_fx.end());

    // --- 토글 ---------------------------------------------------------------
    if (Pressed('B'))
    {
        m_batching = !m_batching;
        batch.SetBatchingEnabled(m_batching);
    }
    if (Pressed('V'))
        m_vsync = !m_vsync;
    if (Pressed('T'))
        m_mixTextures = !m_mixTextures;

    // 두 키를 모두 호출해야 눌림 상태가 정확히 갱신된다 (||로 이으면 한쪽이 건너뛰어짐)
    const bool plus  = Pressed(VK_OEM_PLUS)  | Pressed(VK_ADD);
    const bool minus = Pressed(VK_OEM_MINUS) | Pressed(VK_SUBTRACT);

    if (plus)
        AddNpcs(100);
    if (minus)
    {
        const size_t remove = std::min<size_t>(100, m_npcs.size());
        m_npcs.resize(m_npcs.size() - remove);
    }
}

void Demo::Draw(SpriteBatch& batch) const
{
    // 한 캐릭터가 어떤 텍스처의 어느 영역을 어떤 크기로 그리는가.
    struct Look
    {
        ID3D11ShaderResourceView* tex;
        FrameUV uv;
        float w;
        float h;
    };

    // 레이어: 1 = 그림자, 2 = 캐릭터, 3 = 이펙트.
    // 그림자가 항상 모든 캐릭터보다 아래에, 이펙트가 항상 위에 오도록 레이어로 분리한다.
    auto drawActor = [&](const Look& look, float x, float floorY, float jumpH, bool flip,
                         float bob, const DirectX::XMFLOAT4& color)
    {
        // 그림자: 단일 이미지(test.png)를 납작하게 눌러 검게 칠한다. 점프하면 작고 옅어진다.
        // 모든 그림자가 같은 텍스처를 쓰므로 한 배치로 묶인다.
        const float air = std::min(jumpH / 160.0f, 1.0f);

        SpriteDraw shadow = {};
        shadow.texture = m_npcTex;
        shadow.x       = x;
        shadow.renderY = floorY;
        shadow.sortY   = floorY;
        shadow.width   = look.w * (0.9f - 0.3f * air);
        shadow.height  = look.h * 0.18f;
        shadow.color   = { 0.0f, 0.0f, 0.0f, 0.40f - 0.20f * air };
        shadow.flipX   = flip;
        shadow.layer   = 1;
        batch.Draw(shadow);

        // 몸: 화면 Y는 점프 높이만큼 올리고, 정렬 기준은 바닥 위치로 둔다.
        SpriteDraw body = {};
        body.texture = look.tex;
        body.x       = x;
        body.renderY = floorY + look.h * 0.5f + jumpH + bob;   // 발이 floorY에 닿도록
        body.sortY   = floorY;          // 점프해도 변하지 않는다
        //body.sortY   = body.renderY;    // 실험용도 (점프하는 순간 캐릭터의 앞/뒤 순서가 뒤집힘 올라간 높이만큼 더 뒤에 있는 물체 취급 sortY를 바닥 위치로 분리한 이유)
        body.width   = look.w;
        body.height  = look.h;
        body.u0 = look.uv.u0;  body.v0 = look.uv.v0;
        body.u1 = look.uv.u1;  body.v1 = look.uv.v1;
        body.color   = color;
        body.flipX   = flip;
        body.layer   = 2;
        batch.Draw(body);
    };

    // --- NPC -----------------------------------------------------------------
    // 기본: 전부 test.png (텍스처 1종 -> 캐릭터 레이어가 한 배치).
    // T 모드: 절반이 hero 시트를 쓴다. sortY 순서로 그리면 두 텍스처가 뒤섞여
    //         배치가 수없이 끊긴다. "정렬과 배칭의 충돌"을 눈으로 보는 용도.
    for (size_t i = 0; i < m_npcs.size(); ++i)
    {
        const Npc& n = m_npcs[i];
        const float bob = std::sin(m_time * 2.0f + n.phase) * 3.0f;
        const DirectX::XMFLOAT4 tint = { 0.45f * n.tint, 0.65f * n.tint, n.tint, 1.0f };

        Look look = { m_npcTex, { 0.0f, 0.0f, 1.0f, 1.0f }, m_drawW, m_drawH };
        if (m_mixTextures && n.alt)
        {
            const int frame = ClipFrame(kIdle, m_time + n.phase);
            look = { m_heroTex, SheetFrameUV(kHeroCols, kHeroRows, frame, kIdle.row), m_heroW, m_drawH };
        }
        drawActor(look, n.x, n.floorY, 0.0f, false, bob, tint);
    }

    // --- 플레이어 (hero 시트 프레임 애니메이션) ----------------------------------
    int row = kIdle.row;
    int frame = 0;
    switch (m_anim)
    {
    case PlayerAnim::Idle:
        row = kIdle.row;  frame = ClipFrame(kIdle, m_animTime);  break;
    case PlayerAnim::Walk:
        row = kWalk.row;  frame = ClipFrame(kWalk, m_animTime);  break;
    case PlayerAnim::Jump:
        row = kJump.row;  frame = (m_vy > 0.0f) ? 0 : 1;         break;   // 상승 / 하강
    }
    const Look heroLook = { m_heroTex, SheetFrameUV(kHeroCols, kHeroRows, frame, row), m_heroW, m_drawH };
    drawActor(heroLook, m_px, m_floorY, m_jumpH, m_flipX, 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f });

    // --- 이펙트 (레이어 3, 가산 블렌딩) -----------------------------------------
    for (const Fx& f : m_fx)
    {
        const FrameUV uv = SheetFrameUV(kFxCols, kFxRows, ClipFrame(kFxClip, f.age), kFxClip.row);

        SpriteDraw s = {};
        s.texture = m_fxTex;
        s.x       = f.x;
        s.renderY = f.y;
        s.sortY   = 0.0f;
        s.width   = kFxSize;
        s.height  = kFxSize;
        s.u0 = uv.u0;  s.v0 = uv.v0;
        s.u1 = uv.u1;  s.v1 = uv.v1;
        s.layer   = 3;
        s.blend   = m_fxBlend;
        batch.Draw(s);
    }
}
