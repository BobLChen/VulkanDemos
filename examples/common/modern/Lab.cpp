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
    Lab::Lab(const std::vector<std::string>& args, const char* title, const char* featureName,
             const char* modes, int count)
        : DemoBase(1280, 720, title, args), feature(featureName), choices(modes), choiceCount(count)
    {
        for (const auto& arg : args) {
            verify |= arg == "--verify" || arg == "--exercise" || arg.find("--frames=") == 0;
        }
        physicalDeviceFeatures = &profile.root;
        vulkanProfile = &profile;
    }

    bool Lab::Init()
    {
        Setup();
        Prepare();
        ui.Init("assets/fonts/Ubuntu-Regular.ttf");
        ImGui::StyleColorsDark();
        auto& style = ImGui::GetStyle();
        style.WindowRounding = 9;
        style.FrameRounding = 4;
        style.WindowPadding = ImVec2(14, 12);
        style.ItemSpacing = ImVec2(9, 7);
        style.Colors[ImGuiCol_WindowBg] = ImVec4(0.032f, 0.052f, 0.094f, 0.92f);
        style.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.09f, 0.19f, 0.29f, 1);
        style.Colors[ImGuiCol_SliderGrab] = ImVec4(0.23f, 0.87f, 0.76f, 1);
        try {
            gpu = m_VulkanDevice->GetPhysicalHandle();
            extent = {uint32(m_FrameWidth), uint32(m_FrameHeight)};
            beginRendering = MODERN_DEVICE(vkCmdBeginRendering);
            endRendering = MODERN_DEVICE(vkCmdEndRendering);
            pipelineBarrier2 = MODERN_DEVICE(vkCmdPipelineBarrier2);
            copyImageToBuffer2 = MODERN_DEVICE(vkCmdCopyImageToBuffer2);
            canvas = NewImage(VK_FORMAT_R8G8B8A8_UNORM, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
                VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT |
                VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT);
            if (verify) {
                pixels = NewBuffer(extent.width * extent.height * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
                MODERN_CHECK(pixels->Map());
            }
            blitShader = vk_demo::DVKShader::Create(m_VulkanDevice, true,
                "assets/shaders/44_ComputeRaytracing/Texture.vert.spv",
                "assets/shaders/44_ComputeRaytracing/Texture.frag.spv");
            display = vk_demo::DVKMaterial::Create(m_VulkanDevice, m_RenderPass, m_PipelineCache, blitShader);
            display->pipelineInfo.rasterizationState.cullMode = VK_CULL_MODE_NONE;
            display->PreparePipeline();
            canvas->descriptorInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            display->SetTexture("diffuseMap", canvas);
            Build();
            LAB_LOG("[Modern] feature=%s api=%u.%u\n", feature, VK_VERSION_MAJOR(profile.apiVersion),
                    VK_VERSION_MINOR(profile.apiVersion));
            return true;
        } catch (const std::exception& error) {
            LAB_LOG("[Modern] ERROR %s\n", error.what());
            Exist();
            return false;
        }
    }

    void Lab::Exist()
    {
        BeforeRelease();
        delete display;
        delete blitShader;
        for (auto it = cleanup.rbegin(); it != cleanup.rend(); ++it) (*it)();
        cleanup.clear();
        ui.Destroy();
        Release();
    }

    void Lab::Controls(float delta)
    {
        ExerciseOption("Mode", mode, choiceCount);
        ui.StartFrame(delta);
        ImGui::SetNextWindowPos(ImVec2(18, 18));
        const bool expanded = ImGui::Begin(GetTitle().c_str(), nullptr,
            ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);
        if (expanded) {
            ImGui::TextColored(ImVec4(0.4f, 0.93f, 0.82f, 1), "%s", feature);
            ImGui::PushItemWidth(202);
            ImGui::Combo("Mode", &mode, choices);
            ImGui::SliderFloat("Amount", &value, 0.0f, 1.0f);
            ImGui::PopItemWidth();
            Options();
            ImGui::Checkbox("Animate", &running);
            if (!stats.empty()) ImGui::TextUnformatted(stats.c_str());
            ImageGUIContext::ShowFrameStats();
        }
        ImGui::End();
        ui.EndFrame();
        ui.Update();
    }

    void Lab::Loop(float, float delta)
    {
        int32 index;
        if (!AcquireBackbufferIndex(index)) return;
        try {
            Controls(delta);
            if (running) seconds += verify ? 1.0f / 60.0f : std::min(delta, 0.05f);
            const bool inspect = verify && (frame < uint32(choiceCount) || frame == 5);
            VkCommandBuffer cmd = m_CommandBuffers[index];
            VkCommandBufferBeginInfo start{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
            MODERN_CHECK(vkBeginCommandBuffer(cmd, &start));
            Record(cmd);
            if (inspect) {
                // Check the actual lesson output before compositing the overlay.
                Canvas(cmd, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                VkBufferImageCopy2 region{VK_STRUCTURE_TYPE_BUFFER_IMAGE_COPY_2};
                region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
                region.imageExtent = {extent.width, extent.height, 1};
                VkCopyImageToBufferInfo2 copy{VK_STRUCTURE_TYPE_COPY_IMAGE_TO_BUFFER_INFO_2};
                copy.srcImage = canvas->image;
                copy.srcImageLayout = canvasLayout;
                copy.dstBuffer = pixels->buffer;
                copy.regionCount = 1;
                copy.pRegions = &region;
                copyImageToBuffer2(cmd, &copy);
                Barrier(cmd, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                        VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
            }
            Canvas(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            Composite(cmd, index);
            MODERN_CHECK(vkEndCommandBuffer(cmd));
            Present(index);
            AfterPresent();
            if (inspect && (!Inspect() || !CheckResult())) throw std::runtime_error("GPU result check failed");
            ++frame;
        } catch (const std::exception& error) {
            LAB_LOG("[Modern] ERROR %s\n", error.what());
            Engine::Get()->RequestExit(true);
        }
    }

    bool Lab::Inspect()
    {
        const auto* data = static_cast<const uint32*>(pixels->mapped);
        const uint32 size = extent.width * extent.height;
        uint32 changed = 0;
        uint64 energy = 0;
        for (uint32 i = 0; i < size; ++i) {
            const auto pixel = data[i];
            if (((pixel ^ data[0]) & 0x00ffffffu) != 0) ++changed;
            energy += (pixel & 255) + ((pixel >> 8) & 255) + ((pixel >> 16) & 255);
        }
        LAB_LOG("[Modern] scene frame=%u mode=%d changed=%u rgb=%llu %s\n", frame, mode, changed,
                static_cast<unsigned long long>(energy), stats.c_str());
        changedPixels = changed;
        return changed > 16 && energy > 0;
    }

    void Lab::Composite(VkCommandBuffer cmd, int index)
    {
        VkClearValue clear[2] = {};
        clear[1].depthStencil = {1, 0};
        VkRenderPassBeginInfo pass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        pass.renderPass = m_RenderPass;
        pass.framebuffer = m_FrameBuffers[index];
        pass.renderArea.extent = extent;
        pass.clearValueCount = 2;
        pass.pClearValues = clear;
        vkCmdBeginRenderPass(cmd, &pass, VK_SUBPASS_CONTENTS_INLINE);
        VkViewport viewport = {0, float(extent.height), float(extent.width), -float(extent.height), 0, 1};
        vkCmdSetViewport(cmd, 0, 1, &viewport);
        vkCmdSetScissor(cmd, 0, 1, &pass.renderArea);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, display->GetPipeline());
        display->BeginFrame();
        display->BindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, 0);
        vk_demo::DVKDefaultRes::fullQuad->meshes[0]->BindDrawCmd(cmd);
        display->EndFrame();
        ui.BindDrawCmd(cmd, m_RenderPass);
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
        pipelineBarrier2(cmd, &dependency);
    }

    void Lab::Transition(VkCommandBuffer cmd, VkImage image, VkImageLayout oldLayout,
                         VkImageLayout newLayout, VkImageAspectFlags aspect)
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
        pipelineBarrier2(cmd, &dependency);
    }

    void Lab::Canvas(VkCommandBuffer cmd, VkImageLayout layout)
    {
        Transition(cmd, canvas->image, canvasLayout, layout);
        canvasLayout = layout;
    }

    void Lab::Viewport(VkCommandBuffer cmd, uint32 x, uint32 y, uint32 w, uint32 h)
    {
        VkRect2D scissor = {{int32(x), int32(y)}, {w ? w : extent.width, h ? h : extent.height}};
        VkViewport viewport = {float(x), float(y), float(scissor.extent.width), float(scissor.extent.height), 0, 1};
        vkCmdSetViewport(cmd, 0, 1, &viewport);
        vkCmdSetScissor(cmd, 0, 1, &scissor);
    }

    void Lab::Begin(VkCommandBuffer cmd, VkClearColorValue clear, VkAttachmentLoadOp load)
    {
        Canvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo color{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        color.imageView = canvas->imageView;
        color.imageLayout = canvasLayout;
        color.loadOp = load;
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        color.clearValue.color = clear;
        VkRenderingInfo render{VK_STRUCTURE_TYPE_RENDERING_INFO};
        render.renderArea.extent = extent;
        render.layerCount = 1;
        render.colorAttachmentCount = 1;
        render.pColorAttachments = &color;
        beginRendering(cmd, &render);
        Viewport(cmd);
    }

    void Lab::End(VkCommandBuffer cmd)
    {
        endRendering(cmd);
    }
}
