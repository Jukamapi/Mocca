#pragma once

#include <volk.h>

#include <functional>

class Context;
class Window;

class ImGuiManager
{
public:
    ImGuiManager(const Context& context, const Window& window, VkFormat colorFormat, VkFormat depthFormat);
    ~ImGuiManager();

    ImGuiManager(const ImGuiManager&) = delete;
    ImGuiManager& operator=(const ImGuiManager&) = delete;

    ImGuiManager(ImGuiManager&&) = delete;
    ImGuiManager& operator=(ImGuiManager&&) = delete;

    void render(VkCommandBuffer cmd);
    void beginFrame();
    void endFrame();

private:
    VkDevice m_device{VK_NULL_HANDLE};
    VkDescriptorPool m_descriptorPool{VK_NULL_HANDLE};
};
