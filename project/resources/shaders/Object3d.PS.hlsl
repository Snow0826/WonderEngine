#include "Object3d.hlsli"

struct PixelShaderOutput
{
    float4 color : SV_TARGET0;
};

struct Camera
{
    float3 worldPosition;
};

struct DirectionalLight
{
    float4 color;
    float3 direction;
    float intensity;
};

ConstantBuffer<Camera> gCamera : register(b0);
ConstantBuffer<DirectionalLight> gDirectionalLight : register(b1);

cbuffer LightData : register(b2)
{
    uint gPointLightCount;
    uint gSpotLightCount;
};

struct Material
{
    float4 color;
    uint textureHandle;
    uint enableLighting;
    uint enableFlipV;
    uint enableMipmaps;
    float4x4 uvTransform;
    float shininess;
    float3 specular;
    float environmentCoefficient;
};

struct LeafInfo
{
    float uvScaleX;
    float2 tipA;
    float2 tipB;
    float2 upperControlA;
    float2 upperControlB;
    float2 lowerControlA;
    float2 lowerControlB;
    float2 veinA;
    float2 veinB;
    float2 veinControlA;
    float2 veinControlB;
    float minVeinWidth;
    float maxVeinWidth;
    float3 leafColorA;
    float3 leafColorB;
    float3 veinColor;
};

struct PointLight
{
    float4 color;
    float3 position;
    float intensity;
    float radius;
    float decay;
};

struct SpotLight
{
    float4 color;
    float3 position;
    float intensity;
    float3 direction;
    float distance;
    float decay;
    float cosAngle;
    float cosFalloffStart;
};

StructuredBuffer<Material> gMaterial : register(t0);
StructuredBuffer<LeafInfo> gLeaf : register(t1);
StructuredBuffer<PointLight> gPointLight : register(t2);
StructuredBuffer<SpotLight> gSpotLight : register(t3);
TextureCube<float4> gEnvironmentMap : register(t4);
Texture2D<float4> gTextures[] : register(t5);
SamplerState gSampler : register(s0);
SamplerState gSamplerMip0 : register(s1);

float CalculateAttenuation(float3 lightPosition, float3 fragmentPosition, float lightDistance, float decay);

float3 CalculateDirection(float3 lightPosition, float3 fragmentPosition);

float3 ApplyLightCommon(float3 lightDirection, VertexShaderOutput input, float4 textureColor);

PixelShaderOutput main(VertexShaderOutput input)
{
    Material material = gMaterial[input.materialIndex];
    uint textureHandle = material.textureHandle;
    if (material.color.a == 0.0f)
    {
        discard;
    }
    
    PixelShaderOutput output;
    float2 texcoord = input.texcoord;
    if (material.enableFlipV != 0)
    {
        texcoord.y = 1.0f - texcoord.y; // Flip the y-coordinate for texture sampling
    }
    
    float4 transformedUV = mul(float4(texcoord, 0.0f, 1.0f), material.uvTransform);
    float4 textureColor;
    if (material.enableMipmaps != 0)
    {
        textureColor = gTextures[textureHandle].Sample(gSampler, transformedUV.xy);
    }
    else
    {
        textureColor = gTextures[textureHandle].Sample(gSamplerMip0, transformedUV.xy);
    }
    
    output.color.a = material.color.a * textureColor.a;
    if (output.color.a == 0.0f)
    {
        discard;
    }
    
    if (material.enableLighting != 0)
    {
        output.color.rgb = ApplyLightCommon(gDirectionalLight.direction, input, textureColor) * gDirectionalLight.color.rgb * gDirectionalLight.intensity;
        
        for (uint i = 0; i < gPointLightCount; ++i)
        {
            PointLight light = gPointLight[i];
            float3 direction = CalculateDirection(light.position, input.worldPosition);
            float attenuation = CalculateAttenuation(light.position, input.worldPosition, light.radius, light.decay);
            output.color.rgb += ApplyLightCommon(direction, input, textureColor) * light.color.rgb * light.intensity * attenuation;
        }
        
        for (uint j = 0; j < gSpotLightCount; ++j)
        {
            SpotLight light = gSpotLight[j];
            float3 direction = CalculateDirection(light.position, input.worldPosition);
            float attenuation = CalculateAttenuation(light.position, input.worldPosition, light.distance, light.decay);
            float cosAngle = dot(direction, light.direction);
            float falloff = saturate((cosAngle - light.cosAngle) / (light.cosFalloffStart - light.cosAngle));
            output.color.rgb += ApplyLightCommon(direction, input, textureColor) * light.color.rgb * light.intensity * attenuation * falloff;
        }
        
        if (material.environmentCoefficient > 0.0f)
        {
            float3 cameraToPosition = normalize(input.worldPosition - gCamera.worldPosition);
            float3 reflectedVector = reflect(cameraToPosition, normalize(input.normal));
            float4 environmentColor = gEnvironmentMap.Sample(gSampler, reflectedVector);
            output.color.rgb += environmentColor.rgb * material.environmentCoefficient;
        }
    }
    else
    {
        output.color.rgb = material.color.rgb * textureColor.rgb;
    }
    
    return output;
}

float CalculateAttenuation(float3 lightPosition, float3 fragmentPosition, float lightDistance, float decay)
{
    float distance = length(lightPosition - fragmentPosition);
    float attenuation = pow(saturate(-distance / lightDistance + 1.0f), decay);
    return attenuation;
}

float3 CalculateDirection(float3 lightPosition, float3 fragmentPosition)
{
    return normalize(fragmentPosition - lightPosition);
}

float3 ApplyLightCommon(float3 lightDirection, VertexShaderOutput input, float4 textureColor)
{
    Material material = gMaterial[input.materialIndex];
    float NdotL = dot(normalize(input.normal), -lightDirection);
    //float cos = saturate(NdotL); // Lambert
    float cos = pow(NdotL * 0.5f + 0.5f, 2.0f); // Half Lambert
    float3 viewDir = normalize(gCamera.worldPosition - input.worldPosition);
    float3 halfDir = normalize(-lightDirection + viewDir);
    float3 NdotH = dot(normalize(input.normal), halfDir);
    float3 diffuse = material.color.rgb * textureColor.rgb * cos;
    float3 specular = pow(saturate(NdotH), material.shininess) * material.specular;
    return diffuse + specular;
}