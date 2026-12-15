#include "Shader.h"
#include <d3dcompiler.h>

namespace {

// HLSL 한 덩어리를 컴파일한다. 실패하면 컴파일러가 돌려준 에러 메시지를
// 출력 창에 그대로 찍는다 (이게 없으면 셰이더 디버깅이 매우 괴롭다).
ComPtr<ID3DBlob> CompileStage(const wchar_t* path, const char* entry, const char* target)
{
    UINT flags = D3DCOMPILE_ENABLE_STRICTNESS;
#ifdef _DEBUG
    flags |= D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#endif

    ComPtr<ID3DBlob> code;
    ComPtr<ID3DBlob> errors;

    HRESULT hr = D3DCompileFromFile(
        path, nullptr,
        D3D_COMPILE_STANDARD_FILE_INCLUDE,   // #include 를 파일 기준으로 해석
        entry, target, flags, 0,
        &code, &errors);

    if (errors)
        LogError("Shader [%s]:\n%s", entry, static_cast<const char*>(errors->GetBufferPointer()));

    if (FAILED(hr))
        throw std::runtime_error("Shader compile failed. See output window.");

    return code;
}

} // namespace

void Shader::CreateFromFile(ID3D11Device* device,
                            const wchar_t* path,
                            const char* vsEntry,
                            const char* psEntry,
                            const D3D11_INPUT_ELEMENT_DESC* layout,
                            UINT layoutCount)
{
    ComPtr<ID3DBlob> vsCode = CompileStage(path, vsEntry, "vs_5_0");
    ComPtr<ID3DBlob> psCode = CompileStage(path, psEntry, "ps_5_0");

    HR_CHECK(device->CreateVertexShader(
        vsCode->GetBufferPointer(), vsCode->GetBufferSize(), nullptr, &m_vs));

    HR_CHECK(device->CreatePixelShader(
        psCode->GetBufferPointer(), psCode->GetBufferSize(), nullptr, &m_ps));

    // 입력 레이아웃은 "정점 버퍼의 바이트 배치"와 "정점 셰이더의 입력 구조체"를
    // 연결하는 표다. 그래서 생성할 때 VS 바이트코드가 필요하다 ― D3D가 둘이
    // 맞는지 검증한다. 안 맞으면 여기서 바로 실패한다.
    HR_CHECK(device->CreateInputLayout(
        layout, layoutCount,
        vsCode->GetBufferPointer(), vsCode->GetBufferSize(),
        &m_inputLayout));

    LogInfo("Shader compiled: %S", path);
}

void Shader::Bind(ID3D11DeviceContext* ctx)
{
    ctx->IASetInputLayout(m_inputLayout.Get());
    ctx->VSSetShader(m_vs.Get(), nullptr, 0);
    ctx->PSSetShader(m_ps.Get(), nullptr, 0);
}
