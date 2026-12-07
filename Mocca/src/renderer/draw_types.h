#pragma once

#include <volk.h>
#include <glm/mat4x4.hpp>

#include <vector>

struct MaterialInstance;

struct GPUDrawPushConstants
{
    glm::mat4 worldMatrix;
    VkDeviceAddress vertexBuffer;
};

struct Bounds
{
    glm::vec3 origin;
    float sphereRadius;
    glm::vec3 extents;
};

struct RenderObject
{
    uint32_t indexCount{0};
    uint32_t firstIndex{0};
    VkBuffer indexBuffer{VK_NULL_HANDLE};

    MaterialInstance* material{nullptr};
    Bounds bounds;
    glm::mat4 transform{1.0f};
    VkDeviceAddress vertexBufferAddress{0};
};

struct DrawContext
{
    std::vector<RenderObject> opaqueSurfaces;
    std::vector<RenderObject> transparentSurfaces;

    void clear()
    {
        opaqueSurfaces.clear();
        transparentSurfaces.clear();
    }
};

struct alignas(16) GlobalRenderData
{
    glm::mat4 view;
    glm::mat4 proj;
    glm::mat4 viewproj;
    glm::vec4 cameraPosition;
    glm::vec4 ambientColor;
    glm::vec4 sunlightDirection;
    glm::vec4 sunlightColor;
};
static_assert(sizeof(GlobalRenderData) == 256, "GlobalRenderData must match the std140 scene data");

struct SceneLightingSettings
{
    glm::vec3 ambientColor{1.0f};
    float ambientIntensity{0.2f};

    glm::vec3 sunlightDirection{0.5f, 1.0f, 0.5f};
    glm::vec3 sunlightColor{1.0f};
    float sunlightIntensity{1.5f};
};