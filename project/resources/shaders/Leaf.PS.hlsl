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
    uint enableLighting;
    uint enableFlipV;
    float4x4 uvTransform;
    float shininess;
    float3 specular;
    float environmentCoefficient;
};

struct TextureData
{
    uint textureHandle;
    uint enableMipmaps;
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
StructuredBuffer<TextureData> gTextureData : register(t1);
StructuredBuffer<PointLight> gPointLight : register(t2);
StructuredBuffer<SpotLight> gSpotLight : register(t3);
TextureCube<float4> gEnvironmentMap : register(t4);
Texture2D<float4> gTextures[] : register(t5);
SamplerState gSampler : register(s0);
SamplerState gSamplerMip0 : register(s1);

float2 Bezier(float2 p0, float2 p1, float2 p2, float2 p3, float t);

float DistanceToSegment(float2 position, float2 a, float2 b);

float CalculateAttenuation(float3 lightPosition, float3 fragmentPosition, float lightDistance, float decay);

float3 CalculateDirection(float3 lightPosition, float3 fragmentPosition);

float3 ApplyLightCommon(float3 lightDirection, VertexShaderOutput input, float3 textureColor, float3 leafColor);

PixelShaderOutput main(VertexShaderOutput input)
{
    uint instanceIndex = input.instanceIndex;
    if (gMaterial[instanceIndex].color.a == 0.0f)
    {
        discard;
    }
    
    PixelShaderOutput output;
    float2 texcoord = input.texcoord - float2(0.5f, 0.5f);
    texcoord.x *= 0.72f;
    texcoord += float2(0.5f, 0.5f);
    
    const float2 tipA = float2(0.08f, 0.5f);
    const float2 tipB = float2(0.92f, 0.5f);
    const float2 upperControlA = float2(0.30f, 0.10f);
    const float2 upperControlB = float2(0.70f, 0.10f);
    const float2 lowerControlA = float2(0.30f, 0.90f);
    const float2 lowerControlB = float2(0.70f, 0.90f);
    
    float distanceToEdge = 1.0f;
    float upperY = 0.5f;
    float lowerY = 0.5f;
    float closestX = 1.0f;
    float2 previousUpper = tipA;
    float2 previousLower = tipA;
    [unroll]
    for (int i = 1; i <= 32; ++i)
    {
        float t = (float) i / 32.0f;
        float2 upper = Bezier(tipA, upperControlA, upperControlB, tipB, t);
        float2 lower = Bezier(tipA, lowerControlA, lowerControlB, tipB, t);
        distanceToEdge = min(distanceToEdge, DistanceToSegment(texcoord, previousUpper, upper));
        distanceToEdge = min(distanceToEdge, DistanceToSegment(texcoord, previousLower, lower));
        previousUpper = upper;
        previousLower = lower;
        
        float xError = abs(upper.x - texcoord.x);
        if (xError < closestX)
        {
            closestX = xError;
            upperY = upper.y;
            lowerY = lower.y;
        }
    }
    
    bool inside = texcoord.x >= tipA.x && texcoord.x <= tipB.x && texcoord.y >= upperY && texcoord.y <= lowerY;
    float signedDistance = inside ? distanceToEdge : -distanceToEdge;
    float antialias = max(fwidth(signedDistance), 1.0e-4f);
    float coverage = smoothstep(-antialias, antialias, signedDistance);
    float veinX = Bezier(float2(tipA.x, 0.5f), float2(0.34f, 0.47f), float2(0.66f, 0.53f), float2(tipB.x, 0.5f), saturate((texcoord.x - tipA.x) / (tipB.x - tipA.x))).y;
    float veinWidth = lerp(0.012f, 0.003f, abs(texcoord.x - 0.5f) * 2.0f);
    float vein = (1.0f - smoothstep(veinWidth, veinWidth + antialias, abs(texcoord.y - veinX))) * coverage;
    float3 leafColor = lerp(float3(0.1f, 0.42f, 0.12f), float3(0.24f, 0.68f, 0.2f), saturate(texcoord.y));
    leafColor = lerp(leafColor, float3(0.58f, 0.78f, 0.3f), vein * 0.65f);
    
    if (gMaterial[instanceIndex].enableFlipV != 0)
    {
        texcoord.y = 1.0f - texcoord.y; // Flip the y-coordinate for texture sampling
    }
    
    float4 transformedUV = mul(float4(texcoord, 0.0f, 1.0f), gMaterial[instanceIndex].uvTransform);
    float4 textureColor;
    if (gTextureData[instanceIndex].enableMipmaps != 0)
    {
        textureColor = gTextures[gTextureData[instanceIndex].textureHandle].Sample(gSampler, transformedUV.xy);
    }
    else
    {
        textureColor = gTextures[gTextureData[instanceIndex].textureHandle].Sample(gSamplerMip0, transformedUV.xy);
    }
    
    output.color.a = gMaterial[instanceIndex].color.a * textureColor.a * coverage;
    if (output.color.a == 0.0f)
    {
        discard;
    }
    
    if (gMaterial[instanceIndex].enableLighting != 0)
    {
        output.color.rgb = ApplyLightCommon(gDirectionalLight.direction, input, textureColor.rgb, leafColor) * gDirectionalLight.color.rgb * gDirectionalLight.intensity;
        
        for (uint i = 0; i < gPointLightCount; ++i)
        {
            PointLight light = gPointLight[i];
            float3 direction = CalculateDirection(light.position, input.worldPosition);
            float attenuation = CalculateAttenuation(light.position, input.worldPosition, light.radius, light.decay);
            output.color.rgb += ApplyLightCommon(direction, input, textureColor.rgb, leafColor) * light.color.rgb * light.intensity * attenuation;
        }
        
        for (uint j = 0; j < gSpotLightCount; ++j)
        {
            SpotLight light = gSpotLight[j];
            float3 direction = CalculateDirection(light.position, input.worldPosition);
            float attenuation = CalculateAttenuation(light.position, input.worldPosition, light.distance, light.decay);
            float cosAngle = dot(direction, light.direction);
            float falloff = saturate((cosAngle - light.cosAngle) / (light.cosFalloffStart - light.cosAngle));
            output.color.rgb += ApplyLightCommon(direction, input, textureColor.rgb, leafColor) * light.color.rgb * light.intensity * attenuation * falloff;
        }
        
        if (gMaterial[instanceIndex].environmentCoefficient > 0.0f)
        {
            float3 cameraToPosition = normalize(input.worldPosition - gCamera.worldPosition);
            float3 reflectedVector = reflect(cameraToPosition, normalize(input.normal));
            float4 environmentColor = gEnvironmentMap.Sample(gSampler, reflectedVector);
            output.color.rgb += environmentColor.rgb * gMaterial[instanceIndex].environmentCoefficient;
        }
    }
    else
    {
        output.color.rgb = gMaterial[instanceIndex].color.rgb * textureColor.rgb;
    }
    
    return output;
}

float2 Bezier(float2 p0, float2 p1, float2 p2, float2 p3, float t)
{
    float s = 1.0f - t;
    return s * s * s * p0
        + 3.0f * s * s * t * p1
        + 3.0f * s * t * t * p2
        + t * t * t * p3;
}

float DistanceToSegment(float2 position, float2 a, float2 b)
{
    float2 ab = b - a;
    float2 ap = position - a;
    float t = saturate(dot(ap, ab) / dot(ab, ab));
    float2 closestPoint = a + t * ab;
    return length(position - closestPoint);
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

float3 ApplyLightCommon(float3 lightDirection, VertexShaderOutput input, float3 textureColor, float3 leafColor)
{
    float NdotL = dot(normalize(input.normal), -lightDirection);
    //float cos = saturate(NdotL); // Lambert
    float cos = pow(NdotL * 0.5f + 0.5f, 2.0f); // Half Lambert
    float3 viewDir = normalize(gCamera.worldPosition - input.worldPosition);
    float3 halfDir = normalize(-lightDirection + viewDir);
    float3 NdotH = dot(normalize(input.normal), halfDir);
    float3 diffuse = gMaterial[input.instanceIndex].color.rgb * textureColor * leafColor * cos;
    float3 specular = pow(saturate(NdotH), gMaterial[input.instanceIndex].shininess) * gMaterial[input.instanceIndex].specular;
    return diffuse + specular;
}