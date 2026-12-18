struct VertexShaderOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
    float3 worldPosition : POSITION0;
    nointerpolation uint materialIndex : MATERIALINDEX0;
    nointerpolation uint leafInfoIndex : LEAFINFOINDEX0;
};