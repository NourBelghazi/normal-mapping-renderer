// Draws a textured surface lit by one point light, with or without normal mapping, and the views
// that show the data normal mapping relies on. Each view is a separate entry point.

// Keep in sync with FrameConstants in src/renderer/scene_renderer.cpp.
cbuffer FrameConstants : register(b0)
{
    row_major float4x4 viewProjection;
    float3 cameraPosition;
    float reliefStrength;
    float3 lightPosition;
    float lightIntensity;
    float3 lightColor;
    float ambientIntensity;
};

// Keep in sync with ObjectConstants in src/renderer/scene_renderer.cpp.
cbuffer ObjectConstants : register(b1)
{
    row_major float4x4 world;
    float shininess;
    float specularStrength;
};

Texture2D<float4> baseColorTexture : register(t0);
Texture2D<float4> normalTexture : register(t1);
SamplerState repeatingSampler : register(s0);

struct VertexInput
{
    float3 position : POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD;
    float4 tangent : TANGENT;
};

struct SurfacePoint
{
    float4 clipPosition : SV_Position;
    float3 worldPosition : POSITION;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD;
    float4 tangent : TANGENT;
};

SurfacePoint vertexMain(VertexInput input)
{
    // The world matrix only translates, rotates or scales uniformly, so it also applies to normals.
    const float4 worldPosition = mul(float4(input.position, 1.0), world);

    SurfacePoint output;
    output.clipPosition = mul(worldPosition, viewProjection);
    output.worldPosition = worldPosition.xyz;
    output.normal = normalize(mul(input.normal, (float3x3)world));
    output.uv = input.uv;
    output.tangent = float4(normalize(mul(input.tangent.xyz, (float3x3)world)), input.tangent.w);
    return output;
}

float3 bitangentAt(SurfacePoint surface)
{
    return surface.tangent.w * cross(surface.normal, surface.tangent.xyz);
}

// Scaling x and y before normalizing is how glTF defines the strength of a normal map:
// https://registry.khronos.org/glTF/specs/2.0/glTF-2.0.html#_material_normaltextureinfo_scale
float3 sampleTangentSpaceNormal(float2 uv)
{
    const float3 stored = normalTexture.Sample(repeatingSampler, uv).xyz * 2.0 - 1.0;
    return stored * float3(reliefStrength, reliefStrength, 1.0);
}

// The interpolated basis is used as is, and only the result is normalized: normal maps are baked
// with this exact calculation. http://www.mikktspace.com
float3 mappedNormalAt(SurfacePoint surface)
{
    const float3 tangentSpaceNormal = sampleTangentSpaceNormal(surface.uv);
    return normalize(tangentSpaceNormal.x * surface.tangent.xyz +
                     tangentSpaceNormal.y * bitangentAt(surface) +
                     tangentSpaceNormal.z * surface.normal);
}

// Blinn-Phong: J. Blinn, "Models of Light Reflection for Computer Synthesized Pictures", 1977.
float3 shade(SurfacePoint surface, float3 normal)
{
    const float3 toLight = lightPosition - surface.worldPosition;
    const float3 lightDirection = normalize(toLight);
    const float3 viewDirection = normalize(cameraPosition - surface.worldPosition);
    const float3 halfway = normalize(lightDirection + viewDirection);

    // The light of a point source spreads over a sphere: it fades with the squared distance.
    const float3 irradiance = lightColor * lightIntensity / dot(toLight, toLight);
    const float diffuse = saturate(dot(normal, lightDirection));
    // Multiplying by the diffuse term removes highlights on surfaces turned away from the light.
    const float specular =
        specularStrength * pow(saturate(dot(normal, halfway)), shininess) * diffuse;

    const float3 baseColor = baseColorTexture.Sample(repeatingSampler, surface.uv).rgb;
    return baseColor * ambientIntensity + (baseColor * diffuse + specular) * irradiance;
}

float4 litGeometryNormal(SurfacePoint surface) : SV_Target
{
    return float4(shade(surface, normalize(surface.normal)), 1.0);
}

float4 litMappedNormal(SurfacePoint surface) : SV_Target
{
    return float4(shade(surface, mappedNormalAt(surface)), 1.0);
}

// The render target encodes its input to sRGB. Decoding first cancels that, so that debug values
// reach the screen unchanged. IEC 61966-2-1.
float3 displayUnchanged(float3 value)
{
    return select(value <= 0.04045, value / 12.92, pow((value + 0.055) / 1.055, 2.4));
}

float4 showDirection(float3 direction)
{
    return float4(displayUnchanged(normalize(direction) * 0.5 + 0.5), 1.0);
}

float4 showGeometryNormal(SurfacePoint surface) : SV_Target
{
    return showDirection(surface.normal);
}

float4 showMappedNormal(SurfacePoint surface) : SV_Target
{
    return showDirection(mappedNormalAt(surface));
}

float4 showTangent(SurfacePoint surface) : SV_Target
{
    return showDirection(surface.tangent.xyz);
}

float4 showBitangent(SurfacePoint surface) : SV_Target
{
    return showDirection(bitangentAt(surface));
}

// u in red, v in green.
float4 showUv(SurfacePoint surface) : SV_Target
{
    return float4(displayUnchanged(float3(frac(surface.uv), 0.0)), 1.0);
}
