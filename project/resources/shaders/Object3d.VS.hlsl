#include "Object3d.hlsli"

ConstantBuffer<PerView> gPerView : register(b0);

cbuffer InstanceOffset : register(b1)
{
    uint gInstanceOffset;
};

StructuredBuffer<uint> gInstanceIndices : register(t0);
StructuredBuffer<InstanceData> gInstanceData : register(t1);

VertexShaderOutput main(VertexShaderInput input, uint instanceId : SV_InstanceID)
{
    VertexShaderOutput output;
    uint instanceIndex = gInstanceIndices[gInstanceOffset + instanceId];
    InstanceData instanceData = gInstanceData[instanceIndex];
    float4x4 scaleMatrix = {
        instanceData.scale.x, 0.0f, 0.0f, 0.0f,
        0.0f, instanceData.scale.y, 0.0f, 0.0f,
        0.0f, 0.0f, instanceData.scale.z, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };
    
    float xx = instanceData.rotate.x * instanceData.rotate.x;
    float yy = instanceData.rotate.y * instanceData.rotate.y;
    float zz = instanceData.rotate.z * instanceData.rotate.z;
    float ww = instanceData.rotate.w * instanceData.rotate.w;
    float xy = instanceData.rotate.x * instanceData.rotate.y;
    float xz = instanceData.rotate.x * instanceData.rotate.z;
    float yz = instanceData.rotate.y * instanceData.rotate.z;
    float wx = instanceData.rotate.w * instanceData.rotate.x;
    float wy = instanceData.rotate.w * instanceData.rotate.y;
    float wz = instanceData.rotate.w * instanceData.rotate.z;
    float4x4 rotateMatrix =
    {
        ww + xx - yy - zz, 2.0f * (xy + wz), 2.0f * (xz - wy), 0.0f,
        2.0f * (xy - wz), ww - xx + yy - zz, 2.0f * (yz + wx), 0.0f,
        2.0f * (xz + wy), 2.0f * (yz - wx), ww - xx - yy + zz, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };
    
    float4x4 translateMatrix =
    {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        instanceData.translate.x, instanceData.translate.y, instanceData.translate.z, 1.0f
    };
    
    float4x4 worldMatrix = mul(mul(scaleMatrix, rotateMatrix), translateMatrix);
    if (instanceData.enableBillboard)
    {
        worldMatrix = mul(mul(mul(scaleMatrix, rotateMatrix), gPerView.billboard), translateMatrix);
    }
    
    float4 worldPosition = mul(input.position, worldMatrix);
    output.position = mul(worldPosition, mul(gPerView.view, gPerView.projection));
    output.texcoord = input.texcoord;
    output.normal = normalize(mul(input.normal, (float3x3) instanceData.worldInverseTranspose));
    output.worldPosition = worldPosition.xyz;
    output.instanceIndex = instanceIndex;
    return output;
}