#pragma once

// ---------------------------------------------------------------------------
// [받아 쓰는 층] Win32 윈도우 래퍼.
// 그래픽스와 무관한 플랫폼 코드입니다. 직접 짤 가치가 낮으니 그대로 쓰세요.
// 단, PumpMessages()가 PeekMessage를 쓰는 이유 하나만은 이해하고 넘어가세요.
// ---------------------------------------------------------------------------

#include "Common.h"
#include <functional>

class Window
{
public:
    Window() = default;
    ~Window();

    Window(const Window&)            = delete;
    Window& operator=(const Window&) = delete;

    bool Create(const wchar_t* title, int width, int height);

    // 쌓인 메시지를 모두 처리한다. 창이 닫혔으면 false를 반환.
    bool PumpMessages();

    HWND Handle() const { return m_hwnd; }
    int  Width()  const { return m_width; }
    int  Height() const { return m_height; }

    // 클라이언트 영역 크기가 확정되면 호출된다.
    // (최소화 상태, 그리고 사용자가 테두리를 드래그하는 중에는 호출하지 않음)
    std::function<void(int width, int height)> OnResize;

private:
    // WndProc은 전역 함수라 this 포인터가 없습니다. CreateWindowEx에 넘긴
    // lpParam을 WM_NCCREATE에서 꺼내 HWND에 묶어두는 것이 표준 우회법입니다.
    static LRESULT CALLBACK WndProcSetup(HWND, UINT, WPARAM, LPARAM);
    static LRESULT CALLBACK WndProcThunk(HWND, UINT, WPARAM, LPARAM);
    LRESULT HandleMessage(HWND, UINT, WPARAM, LPARAM);

    HWND m_hwnd        = nullptr;
    int  m_width       = 0;
    int  m_height      = 0;
    bool m_inSizeMove  = false;   // 테두리 드래그 중인가
    bool m_minimized   = false;
    bool m_shouldClose = false;
};
