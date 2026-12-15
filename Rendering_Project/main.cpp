// ---------------------------------------------------------------------------
// [받아 쓰는 층] 엔트리 포인트와 메인 루프.
// Window와 Renderer를 묶기만 합니다.
// ---------------------------------------------------------------------------

#include "Common.h"
#include "Window.h"
#include "Renderer.h"

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
    try
    {
        Window window;
        if (!window.Create(L"D3D11 Renderer - Phase 0", 1280, 720))
            return -1;

        Renderer renderer;
        renderer.Initialize(window.Handle(), window.Width(), window.Height());

        // 창 크기가 바뀌면 렌더러에 전달
        window.OnResize = [&renderer](int w, int h) { renderer.Resize(w, h); };

        while (window.PumpMessages())
        {
            renderer.RenderFrame();
        }

        LogInfo("Exiting normally.");
        return 0;
    }
    catch (const std::exception& e)
    {
        LogError("Fatal: %s", e.what());
        MessageBoxA(nullptr, e.what(), "Fatal Error", MB_OK | MB_ICONERROR);
        return -1;
    }
}
