#include "Demo/DemoBase.h"
#include "../common/ClassicPanel.h"
#include "Demo/ImageGUIContext.h"
#include <cmath>
#include <cstdio>

// Use the same device, swapchain and ImGui renderer as the later samples.
class HelloImGuiDemo : public DemoBase
{
public:
    explicit HelloImGuiDemo(const std::vector<std::string>& cmdLine)
        : DemoBase(1280, 720, "HelloIMGUI", cmdLine)
    {
    }

    bool Init() override
    {
        Setup();
        Prepare();
        m_GUI.Init("assets/fonts/Ubuntu-Regular.ttf");
        classic::Theme();
        return true;
    }

    void Loop(float time, float delta) override
    {
        int32 index;
        if (!AcquireBackbufferIndex(index)) {
            return;
        }

        m_GUI.StartFrame(delta);
        DrawGauge(time);
        DrawControls();
        m_GUI.EndFrame();
        m_GUI.Update();

        // The clear color and the ImGui draw list can both change every frame.
        RecordFrame(index);
        Present(index);
    }

    void Exist() override
    {
        m_GUI.Destroy();
        Release();
    }

private:
    void DrawGauge(float time)
    {
        const ImVec2 size = ImGui::GetIO().DisplaySize;
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(size);
        ImGui::Begin("##Progress", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoInputs |
            ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);
        auto* draw = ImGui::GetWindowDrawList();
        const ImVec2 center(size.x * 0.59f, size.y * 0.5f);
        const float radius = size.y * 0.295f;
        const float tau = 6.2831853f;
        const auto polar = [center, radius](float a, float r) {
            return ImVec2(center.x + radius * r * std::sin(a), center.y - radius * r * std::cos(a));
        };
        for (int i = 10; i > 0; --i)
            draw->AddCircleFilled(center, radius * (1.0f + i * 0.032f), IM_COL32(30, 117, 143, 6), 120);
        draw->AddCircleFilled(center, radius, IM_COL32(7, 21, 40, 240), 144);
        draw->AddCircle(center, radius * 1.03f, IM_COL32(91, 163, 195, 96), 144);
        for (int i = 0; i < 120; ++i) {
            float a = tau * float(i) / 120.0f;
            ImU32 ink = i < m_Progress * 120 ? IM_COL32(58, 222, 198, 255) : IM_COL32(39, 69, 98, 255);
            draw->AddLine(polar(a, i % 10 == 0 ? 0.78f : 0.84f), polar(a, 0.94f), ink, 3.0f);
        }
        for (int j = 0; j < 4; ++j) {
            auto point = [&](float a) {
                float r = 0.57f + 0.021f * j + 0.085f * m_Progress * std::sin(5.0f * a + time + j * 0.5f);
                return polar(a, r + 0.035f * std::cos(3.0f * a - 1.3f * time));
            };
            for (int i = 0; i < 144; ++i)
                draw->AddLine(point(tau * i / 144), point(tau * (i + 1) / 144), IM_COL32(68, 174, 232, 70 + 42 * j), 1.5f);
        }
        draw->AddCircleFilled(polar(m_Progress * tau, 0.90f), 7.0f, IM_COL32(255, 188, 80, 255), 24);
        char percent[16];
        std::snprintf(percent, sizeof(percent), "%.0f%%", m_Progress * 100.0f);
        float scale = size.y * 0.084f / ImGui::GetFontSize();
        ImVec2 label = ImGui::CalcTextSize(percent);
        draw->AddText(ImGui::GetFont(), ImGui::GetFontSize() * scale,
            ImVec2(center.x - label.x * scale * 0.5f, center.y - label.y * scale * 0.5f),
            IM_COL32(225, 247, 255, 255), percent);
        ImGui::End();
    }

    void DrawControls()
    {
        if (m_ShowDemo) {
            ImGui::ShowDemoWindow(&m_ShowDemo);
        }

        classic::Begin("01   /   Hello ImGui");
        ImGui::Checkbox("Demo Window", &m_ShowDemo);
        ImGui::Checkbox("Another Window", &m_ShowAnother);
        ExerciseOption("Another Window", m_ShowAnother);
        ImGui::SliderFloat("Progress", &m_Progress, 0.0f, 1.0f);
        ImGui::ProgressBar(m_Progress);
        ImGui::ColorEdit3("Clear color", m_ClearColor);
        if (ImGui::Button("Count")) {
            ++m_Clicks;
        }
        ImGui::SameLine();
        ImGui::Text("Clicks: %u", m_Clicks);
        classic::Stats();
        ImGui::End();

        if (m_ShowAnother)
        {
            ImGui::Begin("Another Window", &m_ShowAnother);
            ImGui::Text("Hello from another window!");
            if (ImGui::Button("Close Me")) {
                m_ShowAnother = false;
            }
            ImGui::End();
        }
    }

    void RecordFrame(int32 index)
    {
        VkCommandBuffer command = m_CommandBuffers[index];
        VkCommandBufferBeginInfo begin = {};
        begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        VERIFYVULKANRESULT(vkBeginCommandBuffer(command, &begin));

        VkClearValue clear[2] = {};
        clear[0].color = { { m_ClearColor[0], m_ClearColor[1], m_ClearColor[2], 1.0f } };
        clear[1].depthStencil = { 1.0f, 0 };

        VkRenderPassBeginInfo pass = {};
        pass.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        pass.renderPass = m_RenderPass;
        pass.framebuffer = m_FrameBuffers[index];
        pass.renderArea.extent = { static_cast<uint32>(m_SwapChain->GetWidth()), static_cast<uint32>(m_SwapChain->GetHeight()) };
        pass.clearValueCount = 2;
        pass.pClearValues = clear;
        vkCmdBeginRenderPass(command, &pass, VK_SUBPASS_CONTENTS_INLINE);
        m_GUI.BindDrawCmd(command, m_RenderPass);
        vkCmdEndRenderPass(command);
        VERIFYVULKANRESULT(vkEndCommandBuffer(command));
    }

    ImageGUIContext m_GUI;
    bool m_ShowDemo = false;
    bool m_ShowAnother = false;
    float m_Progress = 0.72f;
    float m_ClearColor[3] = { 0.019f, 0.043f, 0.088f };
    uint32 m_Clicks = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<HelloImGuiDemo>(cmdLine);
}
