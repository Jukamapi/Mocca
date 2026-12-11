#include "sandbox_app.h"

#include "core/input.h"
#include "experiments/mesh_feature.h"
#include "experiments/test_feature.h"
#include "experiments/triangle_feature.h"
#include "renderer/renderer.h"
#include "resource/asset_manager.h"
#include "scene/scene.h"


#include <imgui.h>
#include <imgui_impl_sdl2.h>
#include <imgui_impl_vulkan.h>

SandboxApp::SandboxApp(uint32_t width, uint32_t height, const std::string& title)
    : Application(width, height, title)
{
}

void SandboxApp::onInit()
{

    std::vector<std::shared_ptr<ModelAsset>> models = {
        // m_assetManager->loadModel("DamagedHelmet.glb"),
        m_assetManager->loadModel("AntiqueCamera.glb"),
        // m_assetManager->loadModel("BoomBox.glb"),
        // m_assetManager->loadModel("DragonAttenuation.glb"),
    };

    int i = 0;
    for(auto& model : models)
    {
        auto node = m_scene->instantiate(model);
        m_scene->addRootNode(std::format("{} {}", "model", i), node);
        i++;
    }


    m_scene->getCamera().position = glm::vec3(1.0f, 0.0f, 0.0f);
    m_cameraController = std::make_unique<CameraController>(m_scene->getCamera());


    m_renderer->pushFeature(std::make_unique<TestFeature>(*m_renderer));

    // m_renderer->pushFeature(std::make_unique<TriangleFeature>(*m_renderer));

    m_renderer->pushFeature(std::make_unique<MeshFeature>(*m_renderer, *m_assetManager, *m_scene));
}

void SandboxApp::onTick(float deltaTime)
{
    m_cameraController->update(deltaTime);

    if(m_autoRotate)
    {
        m_rotationTime += deltaTime;

        for(auto& node : m_scene->getAllRootNodes())
        {
            glm::mat4 translation = glm::translate(glm::mat4(1.0f), glm::vec3(2.5f, 0.0f, 0.0f));
            glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), m_rotationTime, glm::vec3(0.0f, 1.0f, 0.0f));

            node->setLocalTransform(translation * rotation);
        }
    }
}

void SandboxApp::onImgui()
{
    ImGui::SetNextWindowBgAlpha(1.0f);

    ImGui::Begin("Renderer");
    if(ImGui::BeginTabBar("RendererTabs"))
    {
        if(ImGui::BeginTabItem("Stats"))
        {
            const ImGuiIO& io = ImGui::GetIO();
            ImGui::Text("FPS: %.1f", io.Framerate);
            ImGui::Text("Frame time: %.2f ms", io.Framerate > 0.0f ? 1000.0f / io.Framerate : 0.0f);

            ImGui::Checkbox("Rotate model", &m_autoRotate);

            ImGui::Separator();
            ImGui::TextUnformatted("Camera controls");
            ImGui::BulletText("Hold RMB and move mouse: look");
            ImGui::BulletText("WASD: move");
            ImGui::BulletText("Space / Ctrl: move vertically");
            ImGui::EndTabItem();
        }

        if(ImGui::BeginTabItem("Lighting"))
        {
            auto& lighting = m_scene->getLightingSettings();

            ImGui::ColorEdit3("Ambient color", &lighting.ambientColor.x);
            ImGui::SliderFloat("Ambient intensity", &lighting.ambientIntensity, 0.0f, 2.0f);

            ImGui::DragFloat3("Sun direction", &lighting.sunlightDirection.x, 0.01f, -1.0f, 1.0f);
            ImGui::ColorEdit3("Sun color", &lighting.sunlightColor.x);
            ImGui::SliderFloat("Sun intensity", &lighting.sunlightIntensity, 0.0f, 10.0f);

            if(ImGui::Button("Reset lighting"))
                lighting = SceneLightingSettings{};

            ImGui::EndTabItem();
        }

        if(ImGui::BeginTabItem("Camera"))
        {
            const glm::vec3 position = m_scene->getCamera().position;
            ImGui::Text("Position: %.2f, %.2f, %.2f", position.x, position.y, position.z);
            ImGui::EndTabItem();
        }

        if(ImGui::BeginTabItem("Features"))
        {
            for(const auto& feature : m_renderer->getFeatures())
            {
                ImGui::PushID(feature.get());

                if(!feature->isToggleable())
                {
                    ImGui::Text("%s (always enabled)", feature->getName());
                }
                else
                {
                    bool enabled = feature->isEnabled();
                    if(ImGui::Checkbox(feature->getName(), &enabled))
                        feature->setEnabled(enabled);
                }

                ImGui::PopID();
            }

            ImGui::EndTabItem();
        }

        if(ImGui::BeginTabItem("Background"))
        {
            if(auto* background = m_renderer->getFeature<TestFeature>())
            {
                ImGui::Text("Status: %s", background->isEnabled() ? "enabled" : "disabled");
                background->drawControls();
            }

            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }
    ImGui::End();
}

void SandboxApp::onInput()
{
    if(Input::isKeyPressed(Key::Escape))
    {
        close();
    }
}