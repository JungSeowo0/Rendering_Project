#pragma once

#include "Common.h"
#include <d3d11.h>

// HLSL 파일 하나에서 정점 셰이더와 픽셀 셰이더를 함께 컴파일하고,
// 입력 레이아웃까지 묶어서 들고 있는다.
class Shader
{
public:
    // path       : .hlsl 파일 경로 (실행 파일 기준 상대 경로)
    // vsEntry    : 정점 셰이더 진입 함수명
    // psEntry    : 픽셀 셰이더 진입 함수명
    // layout     : 정점 구조체의 메모리 배치를 D3D에 알려주는 배열
    void CreateFromFile(ID3D11Device* device,
                        const wchar_t* path,
                        const char* vsEntry,
                        const char* psEntry,
                        const D3D11_INPUT_ELEMENT_DESC* layout,
                        UINT layoutCount);

    void Bind(ID3D11DeviceContext* ctx);

private:
    ComPtr<ID3D11VertexShader> m_vs;
    ComPtr<ID3D11PixelShader>  m_ps;
    ComPtr<ID3D11InputLayout>  m_inputLayout;
};
