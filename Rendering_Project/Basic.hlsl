// Phase 1: 텍스처를 입힌 쿼드를 그리는 최소 셰이더.
// Phase 2에서 직교 투영 카메라가 들어오면 gTransform 에 뷰-프로젝션 행렬이 실린다.

cbuffer PerObject : register(b0)
{
    float4x4 gTransform;   // 지금은 단위행렬. 정점을 그대로 통과시킨다.
};

Texture2D    gTexture : register(t0);
SamplerState gSampler : register(s0);

struct VSInput
{
    float3 pos   : POSITION;
    float2 uv    : TEXCOORD;
    float4 color : COLOR;
};

struct PSInput
{
    float4 pos   : SV_POSITION;   // SV_ 접두사는 시스템 값. 래스터라이저가 쓴다.
    float2 uv    : TEXCOORD;
    float4 color : COLOR;
};

PSInput VSMain(VSInput input)
{
    PSInput output;
    output.pos   = mul(float4(input.pos, 1.0f), gTransform);
    output.uv    = input.uv;
    output.color = input.color;
    return output;
}

float4 PSMain(PSInput input) : SV_TARGET
{
    return gTexture.Sample(gSampler, input.uv) * input.color;
}
