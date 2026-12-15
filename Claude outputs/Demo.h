#pragma once

#include "SpriteBatch.h"
#include <vector>

// 벨트스크롤 데모 씬.
//
// 바닥 평면 위의 캐릭터를 X축(좌우)과 깊이축(화면 위아래)으로 움직이고,
// 점프하면 높이만 올라간다. 깊이(sortY)는 바닥 위치(floorY)로 고정하고
// 화면에 그려지는 위치(renderY)만 점프 높이만큼 올려서, 점프 중에도
// 앞뒤 순서가 바뀌지 않게 한다.
//
// 조작
//   방향키   이동 (좌우 / 깊이)
//   Space    점프
//   B        배칭 ON/OFF   (드로우콜 수가 창 제목에 표시된다)
//   V        수직동기화 ON/OFF (OFF여야 프레임 타임 비교가 의미 있다)
//   +  / -   NPC 100개 추가 / 제거 (스트레스 테스트)
class Demo
{
public:
    void Init(ID3D11ShaderResourceView* texture, int texW, int texH);
    void Update(SpriteBatch& batch);
    void Draw(SpriteBatch& batch) const;

    bool Vsync()    const { return m_vsync; }
    bool Batching() const { return m_batching; }
    int  ActorCount() const { return static_cast<int>(m_npcs.size()) + 1; }

private:
    struct Npc
    {
        float x;
        float floorY;
        float phase;
        float tint;
    };

    void AddNpcs(int count);

    ID3D11ShaderResourceView* m_texture = nullptr;
    float m_drawW = 0.0f;
    float m_drawH = 0.0f;

    // 플레이어
    float m_px = 0.0f;
    float m_floorY = -150.0f;   // 바닥 위치 = 정렬 기준
    float m_jumpH = 0.0f;       // 점프 높이 (0이면 지면)
    float m_vy = 0.0f;
    bool  m_airborne = false;
    bool  m_flipX = false;

    std::vector<Npc> m_npcs;

    float m_time = 0.0f;
    bool  m_batching = true;
    bool  m_vsync = true;

    long long m_lastTick = 0;
};
