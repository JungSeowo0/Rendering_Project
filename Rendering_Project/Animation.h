#pragma once

// 균일한 격자(열 x 행) 스프라이트 시트에서 프레임을 고르는 헬퍼.
//
// 시트의 한 행(row)이 하나의 동작(대기, 걷기, 점프...)이고,
// 같은 행의 칸(col)을 왼쪽부터 순서대로 재생한다.
// 이 프로젝트에서는 "시간 -> 프레임 번호 -> UV 사각형" 변환이 전부다.
// 텍스처는 바뀌지 않고 SpriteDraw의 u0/v0/u1/v1만 바뀐다.

struct FrameUV
{
    float u0, v0, u1, v1;
};

// 한 동작을 재생하는 방법.
struct Clip
{
    int   row;          // 시트에서의 행
    int   frameCount;   // 사용하는 칸 수
    float fps;          // 초당 프레임
    bool  loop;         // false면 마지막 프레임에서 멈춘다
};

inline FrameUV SheetFrameUV(int cols, int rows, int col, int row)
{
    return {
        static_cast<float>(col)     / static_cast<float>(cols),
        static_cast<float>(row)     / static_cast<float>(rows),
        static_cast<float>(col + 1) / static_cast<float>(cols),
        static_cast<float>(row + 1) / static_cast<float>(rows),
    };
}

// 경과 시간(초)에 해당하는 프레임 번호.
inline int ClipFrame(const Clip& clip, float seconds)
{
    const int f = static_cast<int>(seconds * clip.fps);
    if (clip.loop)
        return f % clip.frameCount;
    return f < clip.frameCount ? f : clip.frameCount - 1;
}

// loop가 아닌 클립이 끝까지 재생되었는가 (이펙트 제거 판단용).
inline bool ClipFinished(const Clip& clip, float seconds)
{
    return !clip.loop && static_cast<int>(seconds * clip.fps) >= clip.frameCount;
}
