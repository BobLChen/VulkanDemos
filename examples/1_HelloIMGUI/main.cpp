#include "Demo/DemoBase.h"
#include "Demo/ImageGUIContext.h"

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
        ImGui::StyleColorsDark();
        return true;
    }

    void Loop(float time, float delta) override
    {
        int32 index;
        if (!AcquireBackbufferIndex(index)) {
            return;
        }

        m_GUI.StartFrame(delta);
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
    void DrawControls()
    {
        if (m_ShowDemo) {
            ImGui::ShowDemoWindow(&m_ShowDemo);
        }

        ImGui::SetNextWindowPos(ImVec2(30, 30), ImGuiCond_FirstUseEver);
        ImGui::Begin("Hello, world!", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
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
        ImageGUIContext::ShowFrameStats();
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
    bool m_ShowDemo = true;
    bool m_ShowAnother = false;
    float m_Progress = 0.0f;
    float m_ClearColor[3] = { 0.45f, 0.55f, 0.60f };
    uint32 m_Clicks = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<HelloImGuiDemo>(cmdLine);
}
