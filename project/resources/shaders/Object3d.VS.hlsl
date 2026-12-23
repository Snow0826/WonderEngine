#include "Object3d.hlsli"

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
    uint transformIndex;
    uint parentTransformIndex;
    uint materialIndex;
    uint leafInfoIndex;
};

struct Transform
{
    float3 scale;
    float4 rotate;
    float3 translate;
    uint enableBillboard;
};

ConstantBuffer<PerView> gPerView : register(b0);

cbuffer InstanceOffset : register(b1)
{
    uint gInstanceOffset;
};

StructuredBuffer<uint> gInstanceIndices : register(t0);
StructuredBuffer<InstanceData> gInstanceData : register(t1);
StructuredBuffer<Transform> gTransforms : register(t2);

float4x4 MakeScaleMatrix(float3 scale);

float4x4 MakeRotateMatrix(float4 rotate);

float4x4 MakeTranslateMatrix(float3 translate);

VertexShaderOutput main(VertexShaderInput input, uint instanceId : SV_InstanceID)
{
    VertexShaderOutput output;
    uint instanceIndex = gInstanceIndices[gInstanceOffset + instanceId];
    uint transformIndex = gInstanceData[instanceIndex].transformIndex;
    uint materialIndex = gInstanceData[instanceIndex].materialIndex;
    uint leafInfoIndex = gInstanceData[instanceIndex].leafInfoIndex;
    Transform transform = gTransforms[transformIndex];
    float4x4 scaleMatrix = MakeScaleMatrix(transform.scale);
    float4x4 rotateMatrix = MakeRotateMatrix(transform.rotate);
    float4x4 translateMatrix = MakeTranslateMatrix(transform.translate);
    float4x4 worldMatrix = mul(mul(scaleMatrix, rotateMatrix), translateMatrix);
    if (transform.enableBillboard)
    {
        worldMatrix = mul(mul(mul(scaleMatrix, rotateMatrix), gPerView.billboard), translateMatrix);
    }
    
    uint parentTransformIndex = gInstanceData[instanceIndex].parentTransformIndex;
    if (parentTransformIndex != uint(-1))
    {
        Transform parentTransform = gTransforms[parentTransformIndex];
        float4x4 parentScaleMatrix = MakeScaleMatrix(parentTransform.scale);
        float4x4 parentRotateMatrix = MakeRotateMatrix(parentTransform.rotate);
        float4x4 parentTranslateMatrix = MakeTranslateMatrix(parentTransform.translate);
        float4x4 parentWorldMatrix = mul(mul(parentScaleMatrix, parentRotateMatrix), parentTranslateMatrix);
        worldMatrix = mul(worldMatrix, parentWorldMatrix);
    }
    
    float4 worldPosition = mul(input.position, worldMatrix);
    output.position = mul(worldPosition, mul(gPerView.view, gPerView.projection));
    output.texcoord = input.texcoord;
    output.normal = normalize(mul(input.normal, (float3x3) worldMatrix));
    output.worldPosition = worldPosition.xyz;
    output.materialIndex = materialIndex;
    output.leafInfoIndex = leafInfoIndex;
    return output;
}

float4x4 MakeScaleMatrix(float3 scale)
{
    float4x4 scaleMatrix =
    {
        scale.x, 0.0f, 0.0f, 0.0f,
        0.0f, scale.y, 0.0f, 0.0f,
        0.0f, 0.0f, scale.z, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };
    return scaleMatrix;
}

float4x4 MakeRotateMatrix(float4 rotate)
{
    float xx = rotate.x * rotate.x;
    float yy = rotate.y * rotate.y;
    float zz = rotate.z * rotate.z;
    float ww = rotate.w * rotate.w;
    float xy = rotate.x * rotate.y;
    float xz = rotate.x * rotate.z;
    float yz = rotate.y * rotate.z;
    float wx = rotate.w * rotate.x;
    float wy = rotate.w * rotate.y;
    float wz = rotate.w * rotate.z;
    float4x4 rotateMatrix =
    {
        ww + xx - yy - zz, 2.0f * (xy + wz), 2.0f * (xz - wy), 0.0f,
        2.0f * (xy - wz), ww - xx + yy - zz, 2.0f * (yz + wx), 0.0f,
        2.0f * (xz + wy), 2.0f * (yz - wx), ww - xx - yy + zz, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };
    return rotateMatrix;
}

float4x4 MakeTranslateMatrix(float3 translate)
{
    float4x4 translateMatrix =
    {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        translate.x, translate.y, translate.z, 1.0f
    };
    return translateMatrix;
}