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
constexpr size_t kMaxNpcs = 3000;   // 스프라이트 2장(몸+그림자) x 3000 < kMaxSprites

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

void Demo::Init(ID3D11ShaderResourceView* texture, int texW, int texH)
{
    m_texture = texture;

    // 높이를 128px로 고정하고 가로는 원본 비율을 따른다
    m_drawH = 128.0f;
    m_drawW = m_drawH * static_cast<float>(texW) / static_cast<float>(texH);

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
        m_npcs.push_back(n);
    }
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

    // --- 토글 ---------------------------------------------------------------
    if (Pressed('B'))
    {
        m_batching = !m_batching;
        batch.SetBatchingEnabled(m_batching);
    }
    if (Pressed('V'))
        m_vsync = !m_vsync;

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
    // 레이어: 1 = 그림자, 2 = 캐릭터.
    // 그림자가 항상 모든 캐릭터보다 아래에 깔리도록 레이어로 분리한다.
    auto drawActor = [&](float x, float floorY, float jumpH, bool flip,
                         float bob, const DirectX::XMFLOAT4& color)
    {
        // 그림자: 같은 텍스처를 납작하게 눌러 검게 칠한다. 점프하면 작고 옅어진다.
        const float air = std::min(jumpH / 160.0f, 1.0f);

        SpriteDraw shadow = {};
        shadow.texture = m_texture;
        shadow.x       = x;
        shadow.renderY = floorY;
        shadow.sortY   = floorY;
        shadow.width   = m_drawW * (0.9f - 0.3f * air);
        shadow.height  = m_drawH * 0.18f;
        shadow.color   = { 0.0f, 0.0f, 0.0f, 0.40f - 0.20f * air };
        shadow.flipX   = flip;
        shadow.layer   = 1;
        batch.Draw(shadow);

        // 몸: 화면 Y는 점프 높이만큼 올리고, 정렬 기준은 바닥 위치로 둔다.
        SpriteDraw body = {};
        body.texture = m_texture;
        body.x       = x;
        body.renderY = floorY + m_drawH * 0.5f + jumpH + bob;   // 발이 floorY에 닿도록
        body.sortY   = floorY;          // 점프해도 변하지 않는다
        //body.sortY   = body.renderY;    // 실험용도 (점프하는 순간 캐릭터의 앞/뒤 순서가 뒤집힘 올라간 높이만큼 더 뒤에 있는 물체 취급 sortY를 바닥 위치로 분리한 이유)
        body.width   = m_drawW;
        body.height  = m_drawH;
        body.color   = color;
        body.flipX   = flip;
        body.layer   = 2;
        batch.Draw(body);
    };

    for (size_t i = 0; i < m_npcs.size(); ++i)
    {
        const Npc& n = m_npcs[i];
        const float bob = std::sin(m_time * 2.0f + n.phase) * 3.0f;
        drawActor(n.x, n.floorY, 0.0f, false, bob, { 0.45f * n.tint, 0.65f * n.tint, n.tint, 1.0f });
    }

    drawActor(m_px, m_floorY, m_jumpH, m_flipX, 0.0f, { 1.0f, 1.0f, 1.0f, 1.0f });
}
