#include "Lab.h"
#include <algorithm>
#include <cstdio>

#if PLATFORM_ANDROID
#define LAB_LOG(...) android_demo::Log(ANDROID_LOG_INFO, __VA_ARGS__)
#else
#define LAB_LOG(...) std::fprintf(stderr, __VA_ARGS__)
#endif

namespace modern
{
    Lab::Lab(const std::vector<std::string>& args, const char* title, const char* featureName, const char* modes,
        int count)
        : DemoBase(1280, 720, title, args), m_Feature(featureName), m_Choices(modes), m_ChoiceCount(count)
    {
        for (const auto& arg : args)
        {
            m_Verify |= arg == "--verify" || arg == "--exercise" || arg.find("--frames=") == 0;
        }
    }

    bool Lab::Init()
    {
        Setup();
        Prepare();
        m_Ui.Init("assets/fonts/Ubuntu-Regular.ttf");
        ImGui::StyleColorsDark();
        auto& style = ImGui::GetStyle();
        style.WindowRounding = 9;
        style.FrameRounding = 4;
        style.WindowPadding = ImVec2(14, 12);
        style.ItemSpacing = ImVec2(9, 7);
        style.Colors[ImGuiCol_WindowBg] = ImVec4(0.032f, 0.052f, 0.094f, 0.92f);
        style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.09f, 0.19f, 0.29f, 1);
        style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.23f, 0.87f, 0.76f, 1);
        try
        {
            m_Gpu = m_VulkanDevice->GetPhysicalHandle();
            m_Extent = {uint32(m_FrameWidth), uint32(m_FrameHeight)};
            vkCmdBeginRendering = MODERN_DEVICE(vkCmdBeginRendering);
            vkCmdEndRendering = MODERN_DEVICE(vkCmdEndRendering);
            vkCmdPipelineBarrier2 = MODERN_DEVICE(vkCmdPipelineBarrier2);
            vkCmdCopyImageToBuffer2 = MODERN_DEVICE(vkCmdCopyImageToBuffer2);
            m_Canvas = NewImage(VK_FORMAT_R8G8B8A8_UNORM,
                VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
                    VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                    VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT);
            if (m_Verify)
            {
                m_Pixels = NewBuffer(m_Extent.width * m_Extent.height * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
                MODERN_CHECK(m_Pixels->Map());
            }
            m_BlitShader = vk_demo::DVKShader::Create(m_VulkanDevice, true,
                "assets/shaders/44_ComputeRaytracing/Texture.vert.spv",
                "assets/shaders/44_ComputeRaytracing/Texture.frag.spv");
            m_Display = vk_demo::DVKMaterial::Create(m_VulkanDevice, m_RenderPass, m_PipelineCache, m_BlitShader);
            m_Display->pipelineInfo.rasterizationState.cullMode = VK_CULL_MODE_NONE;
            m_Display->PreparePipeline();
            m_Canvas->descriptorInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            m_Display->SetTexture("diffuseMap", m_Canvas);
            Build();
            LAB_LOG("[Modern] feature=%s api=%u.%u\n", m_Feature, VK_VERSION_MAJOR(apiVersion),
                VK_VERSION_MINOR(apiVersion));
            return true;
        }
        catch (const std::exception& error)
        {
            LAB_LOG("[Modern] ERROR %s\n", error.what());
            Exist();
            return false;
        }
    }

    void Lab::Exist()
    {
        BeforeRelease();
        delete m_Display;
        delete m_BlitShader;
        for (auto it = m_Cleanup.rbegin(); it != m_Cleanup.rend(); ++it)
        {
            (*it)();
        }
        m_Cleanup.clear();
        m_Ui.Destroy();
        Release();
    }

    void Lab::Controls(float delta)
    {
        ExerciseOption("Mode", m_Mode, m_ChoiceCount);
        m_Ui.StartFrame(delta);
        ImGui::SetNextWindowPos(ImVec2(18, 18));
        const bool expanded = ImGui::Begin(GetTitle().c_str(), nullptr,
            ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);
        if (expanded)
        {
            ImGui::TextColored(ImVec4(0.4f, 0.93f, 0.82f, 1), "%s", m_Feature);
            ImGui::PushItemWidth(202);
            ImGui::Combo("Mode", &m_Mode, m_Choices);
            ImGui::SliderFloat("Amount", &m_Value, 0.0f, 1.0f);
            ImGui::PopItemWidth();
            Options();
            ImGui::Checkbox("Animate", &m_Running);
            if (!m_Stats.empty())
            {
                ImGui::TextUnformatted(m_Stats.c_str());
            }
            ImageGUIContext::ShowFrameStats();
        }
        ImGui::End();
        m_Ui.EndFrame();
        m_Ui.Update();
    }

    void Lab::Loop(float, float delta)
    {
        int32 index;
        if (!AcquireBackbufferIndex(index))
        {
            return;
        }
        try
        {
            Controls(delta);
            if (m_Running)
            {
                m_Seconds += m_Verify ? 1.0f / 60.0f : std::min(delta, 0.05f);
            }
            const bool inspect = m_Verify && (m_Frame < uint32(m_ChoiceCount) || m_Frame == 5);
            VkCommandBuffer cmd = m_CommandBuffers[index];
            VkCommandBufferBeginInfo start{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
            MODERN_CHECK(vkBeginCommandBuffer(cmd, &start));
            Record(cmd);
            if (inspect)
            {
                // Check the actual lesson output before compositing the overlay.
                TransitionCanvas(cmd, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                VkBufferImageCopy2 region{VK_STRUCTURE_TYPE_BUFFER_IMAGE_COPY_2};
                region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
                region.imageExtent = {m_Extent.width, m_Extent.height, 1};
                VkCopyImageToBufferInfo2 copy{VK_STRUCTURE_TYPE_COPY_IMAGE_TO_BUFFER_INFO_2};
                copy.srcImage = m_Canvas->image;
                copy.srcImageLayout = m_CanvasLayout;
                copy.dstBuffer = m_Pixels->buffer;
                copy.regionCount = 1;
                copy.pRegions = &region;
                vkCmdCopyImageToBuffer2(cmd, &copy);
                Barrier(cmd, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
            }
            TransitionCanvas(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            Composite(cmd, index);
            MODERN_CHECK(vkEndCommandBuffer(cmd));
            Present(index);
            AfterPresent();
            if (inspect && (!Inspect() || !CheckResult()))
            {
                throw std::runtime_error("GPU result check failed");
            }
            ++m_Frame;
        }
        catch (const std::exception& error)
        {
            LAB_LOG("[Modern] ERROR %s\n", error.what());
            Engine::Get()->RequestExit(true);
        }
    }

    bool Lab::Inspect()
    {
        const auto* data = static_cast<const uint32*>(m_Pixels->mapped);
        const uint32 size = m_Extent.width * m_Extent.height;
        uint32 changed = 0;
        uint64 energy = 0;
        for (uint32 i = 0; i < size; ++i)
        {
            const auto pixel = data[i];
            if (((pixel ^ data[0]) & 0x00ffffffu) != 0)
            {
                ++changed;
            }
            energy += (pixel & 255) + ((pixel >> 8) & 255) + ((pixel >> 16) & 255);
        }
        LAB_LOG("[Modern] scene frame=%u mode=%d changed=%u rgb=%llu %s\n", m_Frame, m_Mode, changed,
            static_cast<unsigned long long>(energy), m_Stats.c_str());
        m_ChangedPixels = changed;
        return changed > 16 && energy > 0;
    }

    void Lab::Composite(VkCommandBuffer cmd, int index)
    {
        VkClearValue clear[2] = {};
        clear[1].depthStencil = {1, 0};
        VkRenderPassBeginInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        pass.renderPass = m_RenderPass;
        pass.framebuffer = m_FrameBuffers[index];
        pass.renderArea.extent = m_Extent;
        pass.clearValueCount = 2;
        pass.pClearValues = clear;
        vkCmdBeginRenderPass(cmd, &pass, VK_SUBPASS_CONTENTS_INLINE);
        VkViewport viewport = {0, float(m_Extent.height), float(m_Extent.width), -float(m_Extent.height), 0, 1};
        vkCmdSetViewport(cmd, 0, 1, &viewport);
        vkCmdSetScissor(cmd, 0, 1, &pass.renderArea);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Display->GetPipeline());
        m_Display->BeginFrame();
        m_Display->BindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, 0);
        vk_demo::DVKDefaultRes::fullQuad->meshes[0]->BindDrawCmd(cmd);
        m_Display->EndFrame();
        m_Ui.BindDrawCmd(cmd, m_RenderPass);
        vkCmdEndRenderPass(cmd);
    }

    void Lab::Barrier(VkCommandBuffer cmd, VkPipelineStageFlags2 src, VkAccessFlags2 writes,
        VkPipelineStageFlags2 dst, VkAccessFlags2 reads)
    {
        VkMemoryBarrier2 memory{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        memory.srcStageMask = src;
        memory.srcAccessMask = writes;
        memory.dstStageMask = dst;
        memory.dstAccessMask = reads;
        VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dependency.memoryBarrierCount = 1;
        dependency.pMemoryBarriers = &memory;
        vkCmdPipelineBarrier2(cmd, &dependency);
    }

    void Lab::Transition(VkCommandBuffer cmd, VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout,
        VkImageAspectFlags aspect)
    {
        VkImageMemoryBarrier2 imageBarrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        imageBarrier.srcStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        imageBarrier.srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT;
        imageBarrier.dstStageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT;
        imageBarrier.dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT;
        imageBarrier.oldLayout = oldLayout;
        imageBarrier.newLayout = newLayout;
        imageBarrier.srcQueueFamilyIndex = imageBarrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        imageBarrier.image = image;
        imageBarrier.subresourceRange = {aspect, 0, 1, 0, 1};
        VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dependency.imageMemoryBarrierCount = 1;
        dependency.pImageMemoryBarriers = &imageBarrier;
        vkCmdPipelineBarrier2(cmd, &dependency);
    }

    void Lab::TransitionCanvas(VkCommandBuffer cmd, VkImageLayout layout)
    {
        Transition(cmd, m_Canvas->image, m_CanvasLayout, layout);
        m_CanvasLayout = layout;
    }

    void Lab::Viewport(VkCommandBuffer cmd, uint32 x, uint32 y, uint32 w, uint32 h)
    {
        VkRect2D scissor = {{int32(x), int32(y)}, {w ? w : m_Extent.width, h ? h : m_Extent.height}};
        VkViewport viewport = {float(x), float(y), float(scissor.extent.width), float(scissor.extent.height), 0, 1};
        vkCmdSetViewport(cmd, 0, 1, &viewport);
        vkCmdSetScissor(cmd, 0, 1, &scissor);
    }

}
