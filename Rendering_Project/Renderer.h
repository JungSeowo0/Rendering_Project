#pragma once

// ---------------------------------------------------------------------------
// [직접 짜는 층] D3D11 렌더러.
// 여기부터가 포트폴리오의 본체입니다. 선언과 주석만 있고 구현은 비어 있으니
// Renderer.cpp의 TODO를 직접 채우세요.
// ---------------------------------------------------------------------------

#include "Common.h"
#include "Quad.h"
#include <d3d11.h>
#include <dxgi.h>

// Phase 2+3
#include "SpriteBatch.h"
#include "Camera2D.h"
#include "Texture.h"

// Phase 4
#include "Demo.h"


class Renderer
{
public:
    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&)            = delete;
    Renderer& operator=(const Renderer&) = delete;

    void Initialize(HWND hwnd, int width, int height);
    void Resize(int width, int height);
    void RenderFrame();

private:
    // --- Phase 0에서 채울 함수들 -------------------------------------------
    void CreateDeviceAndSwapChain(HWND hwnd, int width, int height);
    void CreateBackBufferViews(int width, int height);   // RTV + 깊이 버퍼/DSV
    void ReleaseBackBufferViews();
    void SetViewport(int width, int height);

    void ReportLiveObjects();   // 종료 시 누수 확인용

    // --- D3D11 핵심 객체 ----------------------------------------------------
    // Device  : 리소스를 '만드는' 객체 (버퍼, 텍스처, 셰이더, 뷰)
    // Context : 만든 것을 '바인딩하고 그리는' 객체 (상태 설정, 드로우콜)
    // SwapChain: 화면에 내보낼 백버퍼들의 큐
    ComPtr<ID3D11Device>           m_device;
    ComPtr<ID3D11DeviceContext>    m_context;
    ComPtr<IDXGISwapChain>         m_swapChain;

    // 뷰(View)는 "이 텍스처를 이런 용도로 쓰겠다"고 선언하는 핸들입니다.
    // 같은 텍스처가 RTV(그릴 대상)이자 SRV(셰이더 입력)일 수 있습니다.
    ComPtr<ID3D11RenderTargetView> m_backBufferRTV;
    ComPtr<ID3D11Texture2D>        m_depthBuffer;
    ComPtr<ID3D11DepthStencilView> m_depthStencilView;

    int m_width  = 0;
    int m_height = 0;

	Quad m_quad;   // Phase 1에서 사용할 사각형 렌더링용 객체

	SpriteBatch m_spriteBatch;   // Phase 2+3에서 사용할 스프라이트 배칭 객체
	Texture m_texture;       // Phase 2+3에서 사용할 텍스처 객체  
	Camera2D m_camera;     // Phase 2+3에서 사용할 2D 카메라 객체

	Demo m_demo;         // Phase 4에서 사용할 데모 객체
	HWND m_hwnd = nullptr;   // Phase 4에서 사용할 윈도우 핸들
	int m_frameCount = 0;   // Phase 4에서 사용할 프레임 카운터
	double m_frameAccum = 0.0;   // Phase 4에서 사용할 프레임 누적 시간
	long long m_lastFrameTick = 0;   // Phase 4에서 사용할 마지막 프레임 틱
	void UpdateTitle();   

    // Phase 5에서 사용할 Texture 2개
	Texture m_heroTexture;      // Phase 5: hero_sheet
	Texture m_fxTexture;        // Phase 5: fx_sheet
};
