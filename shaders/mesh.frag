#version 450

#extension GL_GOOGLE_include_directive : require
#include "input_structures.glsl"

layout (location = 0) in vec3 inNormal;
layout (location = 1) in vec4 inColor;
layout (location = 2) in vec2 inUV;
layout (location = 3) in vec3 inWorldPosition;

layout (location = 0) out vec4 outFragColor;

const float PI = 3.14159265359;

vec3 srgbToLinear(vec3 color)
{
    bvec3 cutoff = lessThanEqual(color, vec3(0.04045));
    vec3 lower = color / 12.92;
    vec3 upper = pow((color + 0.055) / 1.055, vec3(2.4));
    return mix(upper, lower, cutoff);
}

vec3 linearToSrgb(vec3 color)
{
    color = max(color, vec3(0.0));
    bvec3 cutoff = lessThanEqual(color, vec3(0.0031308));
    vec3 lower = color * 12.92;
    vec3 upper = 1.055 * pow(color, vec3(1.0 / 2.4)) - 0.055;
    return mix(upper, lower, cutoff);
}

float distributionGGX(float nDotH, float roughness)
{
    float alpha = roughness * roughness;
    float alphaSquared = alpha * alpha;
    float denominator = nDotH * nDotH * (alphaSquared - 1.0) + 1.0;
    return alphaSquared / max(PI * denominator * denominator, 0.000001);
}

float geometrySchlickGGX(float nDotDirection, float roughness)
{
    float k = (roughness + 1.0) * (roughness + 1.0) / 8.0;
    return nDotDirection / max(nDotDirection * (1.0 - k) + k, 0.000001);
}

vec3 fresnelSchlick(float cosine, vec3 f0)
{
    return f0 + (1.0 - f0) * pow(1.0 - cosine, 5.0);
}

void main()
{
    vec4 baseColorSample = texture(colorTex, inUV);
    vec3 albedo = inColor.rgb * srgbToLinear(baseColorSample.rgb);
    float alpha = inColor.a * baseColorSample.a;

    vec4 metalRoughSample = texture(metalRoughTex, inUV);
    float metallic = clamp(metalRoughSample.b * materialData.metal_rough_factors.x, 0.0, 1.0);
    float roughness = clamp(metalRoughSample.g * materialData.metal_rough_factors.y, 0.045, 1.0);

    vec3 normal = normalize(inNormal);
    vec3 viewDirection = normalize(sceneData.cameraPosition.xyz - inWorldPosition);
    vec3 lightDirection = normalize(sceneData.sunlightDirection.xyz);
    vec3 halfVector = viewDirection + lightDirection;
    vec3 halfDirection = dot(halfVector, halfVector) > 0.000001 ? normalize(halfVector) : normal;

    float nDotL = max(dot(normal, lightDirection), 0.0);
    float nDotV = max(dot(normal, viewDirection), 0.0);
    float nDotH = max(dot(normal, halfDirection), 0.0);
    float vDotH = max(dot(viewDirection, halfDirection), 0.0);

    vec3 f0 = mix(vec3(0.04), albedo, metallic);
    vec3 fresnel = fresnelSchlick(vDotH, f0);
    float distribution = distributionGGX(nDotH, roughness);
    float geometry = geometrySchlickGGX(nDotV, roughness) * geometrySchlickGGX(nDotL, roughness);
    vec3 specular = distribution * geometry * fresnel / max(4.0 * nDotV * nDotL, 0.0001);

    vec3 diffuseWeight = (1.0 - fresnel) * (1.0 - metallic);
    vec3 diffuse = diffuseWeight * albedo / PI;
    vec3 directLight = (diffuse + specular) * sceneData.sunlightColor.rgb * sceneData.sunlightColor.w * nDotL;
    vec3 ambient = sceneData.ambientColor.rgb * (albedo * (1.0 - metallic) + fresnelSchlick(nDotV, f0) * (1.0 - 0.75 * roughness));

    vec3 color = directLight + ambient;
    color = color / (color + vec3(1.0));
    outFragColor = vec4(linearToSrgb(color), alpha);
}