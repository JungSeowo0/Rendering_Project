#pragma once

#include <DirectXMath.h>

// 2D 직교 투영 카메라.
//
// 월드 좌표를 "픽셀 단위"로 다룬다. 화면 중앙이 카메라 위치이고,
// X는 오른쪽, Y는 위쪽이 양수다.
//
// 벨트스크롤에서는 이 Y가 화면상의 높이이면서 동시에 '깊이'로도 쓰인다.
// 단, 점프하면 둘이 어긋나므로 Sprite 쪽에서 renderY와 sortY를 분리한다.
class Camera2D
{
public:
    void SetViewport(int width, int height)
    {
        m_viewW = static_cast<float>(width);
        m_viewH = static_cast<float>(height);
    }

    void SetPosition(float x, float y) { m_x = x; m_y = y; }
    void Move(float dx, float dy)      { m_x += dx; m_y += dy; }

    float X() const { return m_x; }
    float Y() const { return m_y; }

    // 뷰 x 프로젝션. 스프라이트 정점은 월드 좌표 그대로 넣고,
    // 이 행렬 하나로 NDC까지 변환한다.
    DirectX::XMMATRIX ViewProjection() const
    {
        using namespace DirectX;

        // 카메라를 원점으로 끌어오는 변환
        const XMMATRIX view = XMMatrixTranslation(-m_x, -m_y, 0.0f);

        // 픽셀 단위 → NDC(-1..1). 깊이는 0..1 범위를 쓴다.
        const XMMATRIX proj = XMMatrixOrthographicLH(m_viewW, m_viewH, 0.0f, 1.0f);

        return view * proj;
    }

private:
    float m_x = 0.0f;
    float m_y = 0.0f;
    float m_viewW = 1280.0f;
    float m_viewH = 720.0f;
};
