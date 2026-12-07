#include "test_feature.h"

#include "renderer/renderer.h"
#include "resource/loader.h"
#include "resource/vulkan/descriptor_writer.h"

TestFeature::TestFeature(Renderer& renderer)
    : m_device(renderer.getContext().getLogicalDevice().getHandle()),
      m_drawExtent(renderer.getExtent())
{

    auto binding0 = DescriptorLayout::binding(0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_SHADER_STAGE_COMPUTE_BIT);
    VkDescriptorSetLayoutBinding bindings[] = {binding0};

    m_descriptorLayout = DescriptorLayout(m_device, bindings, nullptr, 0);

    DescriptorAllocator::PoolSizeRatio ratios[] = {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1.0f}};

    int numSets{10};
    m_descriptorAllocator = DescriptorAllocator(m_device, numSets, ratios);

    auto gradientShader = loadShader("gradient_color.comp.spv");
    auto skyShader = loadShader("sky.comp.spv");

    auto& pipelineManager = renderer.getPipelineManager();

    m_skyPipeline = &pipelineManager.createComputePipeline("sky", m_descriptorLayout, skyShader);
    m_gradientPipeline = &pipelineManager.createComputePipeline("gradient", m_descriptorLayout, gradientShader);

    // gradient first --------------------------------------------
    ComputeEffect gradient;
    gradient.pipeline = m_gradientPipeline;
    gradient.name = "gradient";
    gradient.data = {};

    gradient.data.data1 = glm::vec4(1, 0, 0, 1);
    gradient.data.data2 = glm::vec4(0, 0, 1, 1);

    m_backgroundEffects.push_back(gradient);


    // sky ------------------------------------------------
    ComputeEffect sky;
    sky.pipeline = m_skyPipeline;
    sky.name = "sky";
    sky.data = {};

    sky.data.data1 = glm::vec4(0.1, 0.2, 0.4, 0.97);

    m_backgroundEffects.push_back(sky);
}

void TestFeature::onRender(VkCommandBuffer cmd, VkImageView drawImageView, uint32_t frameIndex)
{

    // TODO MOCCA: very inneficient with this "if" and allocating on hotpath
    if(frameIndex >= m_descriptorSets.size())
    {
        size_t oldSize = m_descriptorSets.size();
        m_descriptorSets.resize(frameIndex + 1, VK_NULL_HANDLE);

        for(size_t i = oldSize; i < m_descriptorSets.size(); i++)
        {
            m_descriptorSets[i] = m_descriptorAllocator.allocate(m_descriptorLayout.getHandle());
        }
    }

    VkDescriptorSet currentSet = m_descriptorSets[frameIndex];

    DescriptorWriter writer(m_device);
    writer.writeImage(0, drawImageView, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE)
        .updateSet(currentSet);

    const ComputeEffect& activeEffect = m_backgroundEffects[m_currentBackgroundEffect];

    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, activeEffect.pipeline->getHandle());

    vkCmdBindDescriptorSets(
        cmd,
        VK_PIPELINE_BIND_POINT_COMPUTE,
        activeEffect.pipeline->getLayout(),
        0,
        1,
        &currentSet,
        0,
        nullptr
    );

    vkCmdPushConstants(
        cmd,
        activeEffect.pipeline->getLayout(),
        VK_SHADER_STAGE_COMPUTE_BIT,
        0,
        sizeof(ComputePushConstants),
        &m_backgroundEffects[m_currentBackgroundEffect].data
    );

    vkCmdDispatch(cmd, std::ceil(m_drawExtent.width / 16.0), std::ceil(m_drawExtent.height / 16.0), 1);
}

void TestFeature::drawControls()
{
    ComputeEffect& selected = m_backgroundEffects[m_currentBackgroundEffect];

    ImGui::Text("Selected effect: %s", selected.name);
    ImGui::SliderInt("Effect", &m_currentBackgroundEffect, 0, static_cast<int>(m_backgroundEffects.size()) - 1);

    ImGui::InputFloat4("data1", &selected.data.data1.x);
    ImGui::InputFloat4("data2", &selected.data.data2.x);
    ImGui::InputFloat4("data3", &selected.data.data3.x);
    ImGui::InputFloat4("data4", &selected.data.data4.x);
}

void TestFeature::onResize(uint32_t width, uint32_t height)
{
    m_drawExtent = {width, height};
}

RenderPassType TestFeature::getType() const
{
    return RenderPassType::Compute;
}