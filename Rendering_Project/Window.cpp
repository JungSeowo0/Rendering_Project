#include "Window.h"

namespace {
constexpr const wchar_t* kClassName = L"D3D11RendererWindowClass";
}

Window::~Window()
{
    if (m_hwnd)
    {
        DestroyWindow(m_hwnd);
        m_hwnd = nullptr;
    }
    UnregisterClassW(kClassName, GetModuleHandleW(nullptr));
}

bool Window::Create(const wchar_t* title, int width, int height)
{
    HINSTANCE hInstance = GetModuleHandleW(nullptr);

    WNDCLASSEXW wc{};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc   = &Window::WndProcSetup;
    wc.hInstance     = hInstance;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = kClassName;

    if (!RegisterClassExW(&wc))
    {
        LogError("RegisterClassExW failed (%lu)", GetLastError());
        return false;
    }

    // 요청한 크기는 '클라이언트 영역' 기준입니다. 테두리와 타이틀바를 더해
    // 실제 창 크기를 역산해야 의도한 해상도의 백버퍼를 얻습니다.
    const DWORD style   = WS_OVERLAPPEDWINDOW;
    RECT rect{ 0, 0, width, height };
    AdjustWindowRect(&rect, style, FALSE);

    m_hwnd = CreateWindowExW(
        0, kClassName, title, style,
        CW_USEDEFAULT, CW_USEDEFAULT,
        rect.right - rect.left, rect.bottom - rect.top,
        nullptr, nullptr, hInstance,
        this);                      // ← WM_NCCREATE에서 꺼낼 this 포인터

    if (!m_hwnd)
    {
        LogError("CreateWindowExW failed (%lu)", GetLastError());
        return false;
    }

    m_width  = width;
    m_height = height;

    ShowWindow(m_hwnd, SW_SHOW);
    LogInfo("Window created: %dx%d", width, height);
    return true;
}

bool Window::PumpMessages()
{
    // GetMessage가 아니라 PeekMessage입니다.
    // GetMessage는 메시지가 올 때까지 블로킹하므로, 사용자가 아무 입력도 하지
    // 않으면 렌더링이 멈춰버립니다. 게임 루프는 메시지가 없어도 계속 돌아야
    // 하므로 "있으면 처리하고 없으면 바로 반환"하는 PeekMessage를 씁니다.
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        if (msg.message == WM_QUIT)
            m_shouldClose = true;

        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return !m_shouldClose;
}

LRESULT CALLBACK Window::WndProcSetup(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    if (msg == WM_NCCREATE)
    {
        auto* cs   = reinterpret_cast<CREATESTRUCTW*>(lp);
        auto* self = static_cast<Window*>(cs->lpCreateParams);

        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        SetWindowLongPtrW(hwnd, GWLP_WNDPROC,  reinterpret_cast<LONG_PTR>(&Window::WndProcThunk));

        return self->HandleMessage(hwnd, msg, wp, lp);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT CALLBACK Window::WndProcThunk(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    auto* self = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    return self->HandleMessage(hwnd, msg, wp, lp);
}

LRESULT Window::HandleMessage(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_CLOSE:
        m_shouldClose = true;
        return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;

    case WM_KEYDOWN:
        if (wp == VK_ESCAPE)
            m_shouldClose = true;
        return 0;

    // 테두리 드래그가 시작/종료될 때. 드래그 중에는 WM_SIZE가 폭포수처럼
    // 쏟아지는데, 그때마다 스왑체인을 재생성하면 매우 느려집니다.
    // 드래그가 끝난 시점에 한 번만 리사이즈합니다.
    case WM_ENTERSIZEMOVE:
        m_inSizeMove = true;
        return 0;

    case WM_EXITSIZEMOVE:
        m_inSizeMove = false;
        if (OnResize && m_width > 0 && m_height > 0)
            OnResize(m_width, m_height);
        return 0;

    case WM_SIZE:
    {
        m_width  = LOWORD(lp);
        m_height = HIWORD(lp);

        if (wp == SIZE_MINIMIZED)
        {
            m_minimized = true;
            return 0;
        }
        m_minimized = false;

        // 드래그 중이 아니라면(최대화 버튼, 프로그램적 리사이즈 등) 즉시 반영
        if (!m_inSizeMove && OnResize && m_width > 0 && m_height > 0)
            OnResize(m_width, m_height);

        return 0;
    }

    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}
