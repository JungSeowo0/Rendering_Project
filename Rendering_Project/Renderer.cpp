#include "Renderer.h"

// 링커 설정 대신 코드에서 직접 라이브러리를 거는 방식.
// 프로젝트 속성에 추가해도 됩니다.
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "d3dcompiler.lib")

#ifdef _DEBUG
#include <dxgidebug.h>
#pragma comment(lib, "dxguid.lib")
#endif

// Phase 4에서 사용할 시간 측정용
#include <chrono>

Renderer::~Renderer()
{
	// TODO(Phase 0-6):
	//   종료 직전에 ReportLiveObjects()를 호출해 누수를 확인합니다.
	//   ComPtr 멤버들이 먼저 해제되어야 하므로, 명시적으로 Reset()한 뒤
	//   리포트를 찍어야 결과가 깨끗하게 나옵니다.

	ReleaseBackBufferViews();
	m_swapChain.Reset();
	m_context.Reset();
	m_device.Reset();
	ReportLiveObjects();
}

void Renderer::Initialize(HWND hwnd, int width, int height)
{
	m_width = width;
	m_height = height;

	CreateDeviceAndSwapChain(hwnd, width, height);
	CreateBackBufferViews(width, height);
	SetViewport(width, height);

	// Phase 2+3: 스프라이트 배칭, 텍스처, 카메라 초기화
    m_spriteBatch.Create(m_device.Get());
    m_camera.SetViewport(width, height);
    m_texture.LoadFromFile(m_device.Get(), L"test.png");

	// Phase 5: hero_sheet, fx_sheet 텍스처 로드
	m_heroTexture.LoadFromFile(m_device.Get(), L"hero_sheet.png");
	m_fxTexture.LoadFromFile(m_device.Get(), L"fx_sheet.png");

	LogInfo("Renderer initialized (%dx%d)", width, height);
	m_quad.Create(m_device.Get());

    // Phase 4: 데모 초기화
	m_hwnd = hwnd;
	//m_demo.Init(m_texture.SRV(), m_texture.Width(), m_texture.Height());      // 기존 데모 초기화
	// Phase 5: hero_sheet, fx_sheet 텍스처로 데모 초기화 줄 변경
    DemoTextures dt;                                                
    dt.npc = m_texture.SRV();                                      
    dt.npcW = m_texture.Width();
    dt.npcH = m_texture.Height();
    dt.hero = m_heroTexture.SRV();
    dt.fx = m_fxTexture.SRV();
    m_demo.Init(dt);
}

void Renderer::CreateDeviceAndSwapChain(HWND hwnd, int width, int height)
{
	// TODO(Phase 0-1): D3D11CreateDeviceAndSwapChain 한 번으로 셋을 모두 만듭니다.
    //
    // 1) DXGI_SWAP_CHAIN_DESC 를 채웁니다. 최소한 아래 항목:
    //      BufferDesc.Width / Height        : width, height
    //      BufferDesc.Format                : DXGI_FORMAT_R8G8B8A8_UNORM
    //      SampleDesc.Count / Quality       : 1 / 0   (MSAA는 나중에)
    //      BufferUsage                      : DXGI_USAGE_RENDER_TARGET_OUTPUT
    //      BufferCount                      : 2
    //      OutputWindow                     : hwnd
    //      Windowed                         : TRUE
    //      SwapEffect                       : DXGI_SWAP_EFFECT_DISCARD
    //
    //    ※ 생각해 볼 것: BufferCount를 1이 아니라 2로 두는 이유는?
    //       (힌트 - 화면에 보여주는 버퍼와 그리는 버퍼가 같으면 어떻게 될까)
    //
    // 2) 생성 플래그:
    //      UINT flags = 0;
    //      #ifdef _DEBUG
    //          flags |= D3D11_CREATE_DEVICE_DEBUG;   // ★ 반드시 켤 것
    //      #endif
    //
    //    디버그 레이어는 앞으로 몇 달간 가장 큰 도움이 됩니다.
    //    잘못 바인딩했거나 포맷이 안 맞으면 출력 창에 이유를 그대로 찍어줍니다.
    //
    // 3) 피처 레벨 배열을 준비합니다. D3D_FEATURE_LEVEL_11_0 하나면 충분.
    //    실제로 선택된 레벨을 받아 LogInfo로 찍어두면 좋습니다.
    //
    // 4) HR_CHECK(D3D11CreateDeviceAndSwapChain(...)) 로 호출합니다.
    //      pAdapter      : nullptr  (기본 어댑터)
    //      DriverType    : D3D_DRIVER_TYPE_HARDWARE
    //      Software      : nullptr
    //      출력 인자      : &m_swapChain, &m_device, &selectedLevel, &m_context
    //
    //    ※ DriverType과 pAdapter는 둘 중 하나만 지정할 수 있습니다.
    //       어댑터를 직접 넘기면 DriverType은 UNKNOWN이어야 합니다.

    // ---------------------------------------------------------------------------------------------------------------------

    // 1) DXGI_SWAP_CHAIN_DESC 를 채웁니다. 최소한 아래 항목:
    //      BufferDesc.Width / Height        : width, height
    //      BufferDesc.Format                : DXGI_FORMAT_R8G8B8A8_UNORM
    //      SampleDesc.Count / Quality       : 1 / 0   (MSAA는 나중에)
    //      BufferUsage                      : DXGI_USAGE_RENDER_TARGET_OUTPUT
    //      BufferCount                      : 2
    //      OutputWindow                     : hwnd
    //      Windowed                         : TRUE
    //      SwapEffect                       : DXGI_SWAP_EFFECT_DISCARD
    //
    //    ※ 생각해 볼 것: BufferCount를 1이 아니라 2로 두는 이유는?
    //       (힌트 - 화면에 보여주는 버퍼와 그리는 버퍼가 같으면 어떻게 될까)
    // ---------------------------------------------------------------------------------------------------------------------
    //      BufferCount가 2로 두는 이유는, 그리는 버퍼 따로/ 화면에 보여주는 버퍼가 따로 있어야 하기 때문에
    DXGI_SWAP_CHAIN_DESC scd = {};
    
    scd.BufferDesc.Width = width;
    scd.BufferDesc.Height = height;
    scd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    scd.SampleDesc.Count = 1;
    scd.SampleDesc.Quality = 0;
    scd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    scd.BufferCount = 2;
    scd.OutputWindow = hwnd;
    scd.Windowed = TRUE;
    scd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    // 2) 생성 플래그:
    //      UINT flags = 0;
    //      #ifdef _DEBUG
    //          flags |= D3D11_CREATE_DEVICE_DEBUG;   // ★ 반드시 켤 것
    //      #endif
    UINT flags = 0;
#ifdef _DEBUG
    flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif // _DEBUG

    // 3) 피처 레벨 배열을 준비합니다.D3D_FEATURE_LEVEL_11_0 하나면 충분.
    //    실제로 선택된 레벨을 받아 LogInfo로 찍어두면 좋습니다.
    // ---------------------------------------------------------------------------------------------------------------------
    // 피처 레벨 배열이라는건 GPU가 어느 세대까지 지원하는가를 설정하는 부분
    // D3D_FEATURE_LEVEL_11_0	DX11 세대. 컴퓨트 셰이더, 테셀레이션
    // D3D_FEATURE_LEVEL_10_1	DX10 세대
    // D3D_FEATURE_LEVEL_9_3	아주 오래된 하드웨어
    // 요즘 PC는 웬만하면 D3D_FEATURE_LEVEL_11_0 설정하면 됨, 그리고 피처레벨을 여러개를 넣어두면 인덱스 순서상 앞에 인덱스부터 실행해봄
    // 만약 아래를 D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1}; 로 했다면, D3D_FEATURE_LEVEL_11_0	시도해보고 
    // 실패하면 D3D_FEATURE_LEVEL_10_1 시도함. 아래 기준으로는 D3D_FEATURE_LEVEL_11_0 시도하고 안된다면 그냥 실패.
    // 여기서 중요한 부분은  D3D_FEATURE_LEVEL_11_0 가 된다고 하드웨어도 D3D_FEATURE_LEVEL_11_0 급은 아닐 수 있음. API 버전과 하드웨어 능력은 별개.
    D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0 };
    D3D_FEATURE_LEVEL selected{};

    // 4) HR_CHECK(D3D11CreateDeviceAndSwapChain(...)) 로 호출합니다.
    //      pAdapter      : nullptr  (기본 어댑터)
    //      DriverType    : D3D_DRIVER_TYPE_HARDWARE
    //      Software      : nullptr
    //      출력 인자      : &m_swapChain, &m_device, &selectedLevel, &m_context
    //
    //    ※ DriverType과 pAdapter는 둘 중 하나만 지정할 수 있습니다.
    //       어댑터를 직접 넘기면 DriverType은 UNKNOWN이어야 합니다.
    // ---------------------------------------------------------------------------------------------------------------------
    // 내가 이 구조를 봤을 때 처음에 궁금했던 것
    // 피처 레벨을 D3D10 API로만 선언했다면 메서드를 D3D11CreateDeviceAndSwapChain()을 쓰면 안되는거 아닌가? D3D10CreateDeviceAndSwapChain()을 써야하는게 아닌가?
    // 그런데 D3D11CreateDeviceAndSwapChain() 메서드가 하위 피처 레벨인 D3D10 API 레벨까지 커버 가능. 그리고 현재 상용하는 PC의 수준은
    // D3D11 API 레벨 쓰는게 가장 알맞다고 함
    // 그리고 실무에서는 아래처럼 쓴다고 하네요
    // if (selected >= D3D_FEATURE_LEVEL_11_0) {
    //     // 컴퓨트 셰이더 기반 경로
    // }
    // else {
    //     // 픽셀 셰이더로 대체하는 경로
    // }

	HR_CHECK(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, levels, ARRAYSIZE(levels), D3D11_SDK_VERSION, &scd, &m_swapChain, &m_device, &selected, &m_context));

	LogInfo("Feature Levels : 0x%X", selected);

    // 프론트버퍼 : 지금 모니터가 읽어서 보여주고 있는 쪽
	// 백버퍼 : GPU가 다음 프레임을 그리고 있는 쪽 
    
	// 여기까지 TODO(Phase 0-1) 종료
	// 여기 기준으로 빌드 했을 때 정상적으로 모두 실행 됐음에도 나왔던 로그
	// DXGI WARNING: IDXGIFactory::CreateSwapChain: Blt-model swap effects (DXGI_SWAP_EFFECT_DISCARD and DXGI_SWAP_EFFECT_SEQUENTIAL) are legacy swap effects that are predominantly superceded by their flip-model counterparts (DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL and DXGI_SWAP_EFFECT_FLIP_DISCARD). 
	// Please consider updating your application to leverage flip-model swap effects to benefit from modern presentation enhancements. 
	// More information is available at http://aka.ms/dxgiflipmodel. [ MISCELLANEOUS WARNING #294: ]
	// 이번에 구현 했던 "DISCARD" 방식은 구형 방식이니 flip 모델을 쓰는 것은 어떠냐는 권고 문구.
	// DISCARD 방식은 Blt 모델. 추천하는 Flip 모델은 FLIP_DSICARD
    // Blt 모델은 scd.BufferCount = 2로 잡은 두 개 중에서,
	// 백버퍼에 그린 픽셀을 프론트버퍼로 복사해주는 방식이고 백버퍼는 계속 백버퍼, 프론트 버퍼는 계속 프론트 버퍼 (DISCARD)
	// Flip 모델은 백버퍼와 프론트버퍼를 서로 바꿔치기(버퍼 포인터만 교체해주는)하는 방식. 즉, 백버퍼에 그린 픽셀을 프론트버퍼로 복사해주는 과정이 없기 때문에 성능 저하가 없음
}

void Renderer::CreateBackBufferViews(int width, int height)
{
    // TODO(Phase 0-2): 렌더 타깃 뷰(RTV)
    // 1) 스왑체인에서 백버퍼 텍스처를 얻습니다.
    //      ComPtr<ID3D11Texture2D> backBuffer;
    //      HR_CHECK(m_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer)));
    ComPtr<ID3D11Texture2D> backBuffer;
    HR_CHECK(m_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer)));

    // 2) 그 텍스처에 대한 RTV를 만듭니다.
    //      HR_CHECK(m_device->CreateRenderTargetView(
    //          backBuffer.Get(), nullptr, &m_backBufferRTV));
	HR_CHECK(m_device->CreateRenderTargetView(backBuffer.Get(), nullptr, &m_backBufferRTV));
    //    ※ backBuffer는 로컬 ComPtr이라 함수를 나가면 참조가 하나 줄지만,
    //      RTV가 내부적으로 참조를 들고 있으므로 텍스처는 살아 있습니다.
    //      이 참조 카운트 모델이 D3D11 리소스 관리의 핵심입니다.
    // ---------------------------------------------------------------------------------------------------------------------
    // Comptr<>은 참조 카운트를 확인하여 Release를 자동으로 즉 위에서 말한대로 참조를 하나 줄이지만
    // RTV가 텍스쳐 참조를 들고 있기 때문에 텍스처는 살아있다. 로 이해 완료
    // 여기서 몰랐던 것 : Comptr<> 클래스

    // TODO(Phase 0-3): 깊이/스텐실 버퍼와 DSV
    // 1) D3D11_TEXTURE2D_DESC 로 깊이 버퍼 텍스처를 만듭니다.
    //      Width / Height   : width, height
    //      MipLevels        : 1
    //      ArraySize        : 1
    //      Format           : DXGI_FORMAT_D24_UNORM_S8_UINT
    //      SampleDesc       : 백버퍼와 반드시 동일해야 함 (1 / 0)
    //      Usage            : D3D11_USAGE_DEFAULT
    //      BindFlags        : D3D11_BIND_DEPTH_STENCIL
    //
    //    → m_device->CreateTexture2D(&desc, nullptr, &m_depthBuffer)
    //
    // 2) m_device->CreateDepthStencilView(m_depthBuffer.Get(), nullptr, &m_depthStencilView)
    //
    //    ※ Phase 0에서는 깊이 버퍼를 쓰지 않아도 화면이 나옵니다. 그래도 지금
    //      만들어 두세요. Phase 1에서 큐브를 그리는 순간 바로 필요해집니다.
    D3D11_TEXTURE2D_DESC depthDesc = {};
    depthDesc.Width = width;
    depthDesc.Height = height;
    depthDesc.MipLevels = 1;
    depthDesc.ArraySize = 1;
    depthDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
    depthDesc.SampleDesc.Count = 1;
    depthDesc.SampleDesc.Quality = 0;
    depthDesc.Usage = D3D11_USAGE_DEFAULT;
    // BindFlags 없이 만든 텍스처로 DSV 생성 시 E_INVALIDARG(0x80070057).
    // 용도는 리소스 생성 시점에 선언되어야 하며 이후에 바꿀 수 없다
    depthDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;           // Result: 주석 해봤더니 빌드는 되는데 윈도우가 바로 꺼짐 DEVLOG.md 참고
    HR_CHECK(m_device->CreateTexture2D(&depthDesc, nullptr, &m_depthBuffer));
    HR_CHECK(m_device->CreateDepthStencilView(m_depthBuffer.Get(), nullptr, &m_depthStencilView));
}

void Renderer::ReleaseBackBufferViews()
{
    // TODO(Phase 0-4): 리사이즈 전에 호출됩니다.
    //
    //   m_backBufferRTV.Reset();
    //   m_depthStencilView.Reset();
    //   m_depthBuffer.Reset();
    //
    // ★ 여기가 리사이즈 구현에서 가장 자주 틀리는 지점입니다.
    //   ResizeBuffers는 백버퍼를 참조하는 뷰가 하나라도 살아 있으면 실패합니다.
    //   그런데 Context에 바인딩된 상태로도 참조가 남습니다.
    //   그래서 뷰를 Reset하기 전에 바인딩부터 풀어야 합니다:
    //
    //   ID3D11RenderTargetView* nullRTV[] = { nullptr };
    //   m_context->OMSetRenderTargets(1, nullRTV, nullptr);
    //   m_context->Flush();
    //
    //   이 세 줄을 빼먹으면 "E_INVALIDARG"가 뜨는데 원인을 찾기 아주 어렵습니다.

    // 꼭꼭 바인딩 풀기
    if (m_context)
    {
        ID3D11RenderTargetView* nullRTV[] = { nullptr };
        m_context->OMSetRenderTargets(1, nullRTV, nullptr);
        m_context->Flush();
    }
    m_backBufferRTV.Reset();
    m_depthStencilView.Reset();
    m_depthBuffer.Reset();
}

void Renderer::SetViewport(int width, int height)
{
	// TODO(Phase 0-5): D3D11_VIEWPORT 를 채우고 RSSetViewports 호출.
	//      TopLeftX / Y : 0
	//      Width/Height : (float)width, (float)height
	//      MinDepth     : 0.0f
	//      MaxDepth     : 1.0f
	//
	// 생각해 볼 것: 뷰포트를 설정하지 않으면 화면에 아무것도 안 나옵니다.
	// 기본값이 0x0이기 때문입니다. 클리어는 되는데 그린 게 안 보인다면 가장 먼저 의심할 곳

	D3D11_VIEWPORT vp = {};
	vp.TopLeftX = 0.0f;
	vp.TopLeftY = 0.0f;
	vp.Width = static_cast<float>(width);
	vp.Height = static_cast<float>(height);
	vp.MinDepth = 0.0f;
	vp.MaxDepth = 1.0f;

	m_context->RSSetViewports(1, &vp);
}

void Renderer::Resize(int width, int height)
{
	if (!m_swapChain || width <= 0 || height <= 0)
		return;
	if (width == m_width && height == m_height)
		return;

	m_width = width;
	m_height = height;

	// TODO(Phase 0-6): 리사이즈 순서
	//   1) ReleaseBackBufferViews();
	//   2) HR_CHECK(m_swapChain->ResizeBuffers(0, width, height,
	//                                          DXGI_FORMAT_UNKNOWN, 0));
	//      → 0 / DXGI_FORMAT_UNKNOWN 은 "기존 설정 유지"를 뜻합니다.
	//   3) CreateBackBufferViews(width, height);
	//   4) SetViewport(width, height);

	LogInfo("Resized to %dx%d", width, height);

	ReleaseBackBufferViews();
	HR_CHECK(m_swapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0));
	CreateBackBufferViews(width, height);
	SetViewport(width, height);
    // Phase 0-7 하기전에는 아직 RenderFrame() 메서드가 비워져있어서
    // 매 프레임 뭘 그리진않고 Present도 안하기 때문에 창에 남아있는건 백버퍼 잔상임 그래서 Resize를 통해서 렌더링이 Resize에 맞게 되는게 아니라
    // 백버퍼 잔상이 있는거라 Resize 크기에 맞춰지지않고 점점 더 작아지는거
	m_camera.SetViewport(width, height);   // Phase 2+3에서 카메라도 리사이즈
}

void Renderer::RenderFrame()
{
    // TODO(Phase 0-7): 한 프레임의 최소 형태
    //
    //   1) 렌더 타깃 바인딩
    //        m_context->OMSetRenderTargets(1, m_backBufferRTV.GetAddressOf(),
    //                                      m_depthStencilView.Get());
    //
    //   2) 클리어
    //        const float clear[4] = { 0.1f, 0.2f, 0.4f, 1.0f };
    //        m_context->ClearRenderTargetView(m_backBufferRTV.Get(), clear);
    //        m_context->ClearDepthStencilView(m_depthStencilView.Get(),
    //                                         D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL,
    //                                         1.0f, 0);
    //
    //   3) (Phase 1부터) 여기에 드로우콜이 들어갑니다.
    //
    //   4) 화면에 내보내기
	//        m_swapChain->Present(1, 0);
	//        → 첫 인자가 SyncInterval. 1이면 수직동기화 ON, 0이면 OFF.
	//
	// ※ 생각해 볼 것: 매 프레임 ClearRenderTargetView를 꼭 해야 할까요?
	//   안 하면 어떤 일이 생기는지 직접 지워보고 확인해 보세요.
	//   (SwapEffect를 DISCARD로 둔 것과 연결되는 이야기입니다)

	if (!m_backBufferRTV) return;

	m_context->OMSetRenderTargets(1, m_backBufferRTV.GetAddressOf(), m_depthStencilView.Get());

	const float clear[4] = { 0.1f, 0.2f, 0.4f, 1.0f };
	m_context->ClearRenderTargetView(m_backBufferRTV.Get(), clear);
	m_context->ClearDepthStencilView(m_depthStencilView.Get(),
		D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);

	// Phase 1부터 여기에 드로우콜
	//m_quad.Draw(m_context.Get(), DirectX::XMMatrixIdentity());

	// Phase 4: 데모 업데이트
    m_demo.Update(m_spriteBatch);

	// Phase 2+3: 스프라이트 배칭 위에 Quad 호출 대체
    m_spriteBatch.Begin(m_camera.ViewProjection());
	m_demo.Draw(m_spriteBatch);

	// Phase 4 진행하면서 Phase2+3 단일 스프라이트 띄우는 부분은 주석
	/*SpriteDraw s = {};
	s.texture = m_texture.SRV();
	s.width = static_cast<float>(m_texture.Width());
	s.height = static_cast<float>(m_texture.Height());
	m_spriteBatch.Draw(s);*/
	m_spriteBatch.End(m_context.Get());

	UpdateTitle();   // Phase 4: FPS 표시
	//m_swapChain->Present(1, 0);
	m_swapChain->Present(m_demo.Vsync() ? 1 : 0, 0);        // Phase 4: VSync 옵션
}

void Renderer::ReportLiveObjects()
{
#ifdef _DEBUG
	// TODO(Phase 0-8): 종료 시 살아남은 COM 객체를 출력합니다.
	/*ComPtr<IDXGIDebug1> dxgiDebug;
	if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(&dxgiDebug))))
		dxgiDebug->ReportLiveObjects(DXGI_DEBUG_ALL,
			DXGI_DEBUG_RLO_FLAGS(DXGI_DEBUG_RLO_SUMMARY | DXGI_DEBUG_RLO_IGNORE_INTERNAL));*/
	// 출력 창에 남는 객체 목록이 뜹니다. Device 하나만 남는 건 정상입니다.
	// 그 외에 뭔가 쌓여 있다면 ComPtr로 감싸지 않은 리소스가 있다는 뜻입니다.

	// dxgidebug.h는 포함되어 있으나 IDXGIDebug1 심볼이 해석되지 않아 보류.
	// 누수 점검은 디버그 레이어의 종료 시 출력으로 대체.
#endif
}

void Renderer::UpdateTitle()
{
    const long long now = std::chrono::steady_clock::now().time_since_epoch().count();
    if (m_lastFrameTick != 0)
        m_frameAccum += static_cast<double>(now - m_lastFrameTick) * 1e-9;
    m_lastFrameTick = now;
    ++m_frameCount;

    if (m_frameAccum < 0.5)
        return;

    const double ms = m_frameAccum / m_frameCount * 1000.0;
    const auto& st = m_spriteBatch.LastStats();

    wchar_t title[256];
    swprintf_s(title,
        L"NPC %d | Sprites %d | DrawCalls %d | Batching %s | VSync %s | %.2f ms (%.0f fps)",
		m_demo.ActorCount() - 1,                // NPC 수 추가
        st.spriteCount, st.drawCalls,
        m_demo.Batching() ? L"ON" : L"OFF",
        m_demo.Vsync() ? L"ON" : L"OFF",
        ms, 1000.0 / ms);
    SetWindowTextW(m_hwnd, title);

    m_frameCount = 0;
    m_frameAccum = 0.0;
}