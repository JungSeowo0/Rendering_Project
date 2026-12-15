#pragma once

// ---------------------------------------------------------------------------
// [받아 쓰는 층] 프로젝트 전역 유틸리티.
//   - ComPtr 별칭
//   - HRESULT 체크 매크로
//   - 간단 로깅
// 그래픽스 로직이 아니라 보일러플레이트입니다. 읽고 이해만 하고 넘어가세요.
// ---------------------------------------------------------------------------

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <wrl/client.h>

#include <cstdio>
#include <cstdarg>
#include <stdexcept>
#include <string>

// COM 객체 수명 관리. Release()를 직접 부르지 않기 위해 전부 이걸로 감쌉니다.
template <typename T>
using ComPtr = Microsoft::WRL::ComPtr<T>;

namespace detail {

inline void LogV(const char* level, const char* fmt, va_list args)
{
    char body[1024];
    vsnprintf(body, sizeof(body), fmt, args);

    char line[1200];
    snprintf(line, sizeof(line), "[%s] %s\n", level, body);

    OutputDebugStringA(line);   // Visual Studio 출력 창
    fputs(line, stderr);
}

inline void ThrowIfFailed(HRESULT hr, const char* expr, const char* file, int line)
{
    if (SUCCEEDED(hr))
        return;

    char msg[1024];
    snprintf(msg, sizeof(msg),
             "HRESULT 0x%08X\n  expr : %s\n  at   : %s(%d)",
             static_cast<unsigned>(hr), expr, file, line);

    OutputDebugStringA(msg);
    OutputDebugStringA("\n");
    throw std::runtime_error(msg);
}

} // namespace detail

inline void LogInfo(const char* fmt, ...)
{
    va_list args; va_start(args, fmt);
    detail::LogV("INFO", fmt, args);
    va_end(args);
}

inline void LogError(const char* fmt, ...)
{
    va_list args; va_start(args, fmt);
    detail::LogV("ERROR", fmt, args);
    va_end(args);
}

// D3D11 호출은 거의 전부 HRESULT를 반환합니다. 매번 if로 검사하면 코드가
// 지저분해지므로 매크로로 감쌉니다. 실패하면 어떤 호출이 어디서 깨졌는지
// 출력 창에 남기고 예외를 던집니다.
#define HR_CHECK(expr) ::detail::ThrowIfFailed((expr), #expr, __FILE__, __LINE__)
