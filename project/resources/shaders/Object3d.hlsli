struct VertexShaderOutput
{
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
    float3 worldPosition : POSITION0;
    nointerpolation uint instanceIndex : INSTANCEINDEX0;
};

struct VertexShaderInput
{
    float4 position : POSITION0;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
};

struct PerView
{
    float4x4 view;
    float4x4 projection;
    float4x4 billboard;
};

struct InstanceData
{
    float3 scale;
    float4 rotate;
    float3 translate;
    float4x4 worldInverseTranspose;
    uint enableBillboard;
};