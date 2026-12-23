#include "../common/modern/Lab.h"

using namespace modern;

// 跟踪第 0 帧的两个任务。计算写完发出值 1，
// 复制在 COPY 阶段等待值 1，完成时发出值 2。
class TimelineSubmissionDemo final : public Lab
{
public:
    explicit TimelineSubmissionDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "74  /  Timeline Submission", "vkQueueSubmit2 / vkCmdCopyBuffer2",
              "Radial analyser\0Equalizer\0Stereo waveform\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan13Features supportedVulkan13 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedVulkan12;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan12.timelineSemaphore)
        {
            return "timelineSemaphore";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan12.timelineSemaphore = VK_TRUE;
        return nullptr;
    }

    static constexpr uint32 bytes = 128 * 4 * sizeof(float);

    virtual void Build() override
    {
        CreateTimelineAndCommands();
        CreateSpectrumBuffers();
        CreatePipelines();
    }

    void CreateTimelineAndCommands()
    {
        VkSemaphoreTypeCreateInfo timeline{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
        timeline.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
        VkSemaphoreCreateInfo info{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        info.pNext = &timeline;
        MODERN_CHECK(vkCreateSemaphore(m_Device, &info, nullptr, &m_Ready));
        Defer(
            [this]()
            {
                vkDestroySemaphore(m_Device, m_Ready, nullptr);
            });
        VkCommandBufferAllocateInfo commands{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        commands.commandPool = m_CommandPool;
        commands.commandBufferCount = 2;
        MODERN_CHECK(vkAllocateCommandBuffers(m_Device, &commands, m_Jobs));
        Defer(
            [this]()
            {
                vkFreeCommandBuffers(m_Device, m_CommandPool, 2, m_Jobs);
            });
    }

    void CreateSpectrumBuffers()
    {
        m_Source = NewBuffer(bytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
        m_Samples = NewBuffer(bytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        auto sets = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1,
            VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
        m_Produce = Allocate(sets, {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
        m_Consume = Allocate(sets, {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
        WriteBuffer(m_Produce, 0, m_Source);
        WriteBuffer(m_Consume, 0, m_Samples);
        m_Layout = Layout({sets});
    }

    void CreatePipelines()
    {
        VkComputePipelineCreateInfo computeInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        computeInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        computeInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        computeInfo.stage.module = Module("74_TimelineSubmission/Spectrum.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        computeInfo.stage.pName = "main";
        computeInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &computeInfo, nullptr, &m_Analyse));
        Own(m_Analyse);

        GraphicsPipelineState drawState;
        drawState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        drawState.stages[1].module = Module("74_TimelineSubmission/Scope.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        drawState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &drawState.pipeline, nullptr, &m_Draw));
        Own(m_Draw);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        RecordSpectrum();
        RecordCopy();
        SubmitJobs();
        DrawSpectrum(cmd);
    }

    void RecordSpectrum()
    {
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        MODERN_CHECK(vkBeginCommandBuffer(m_Jobs[0], &begin));

        vkCmdBindPipeline(m_Jobs[0], VK_PIPELINE_BIND_POINT_COMPUTE, m_Analyse);
        vkCmdBindDescriptorSets(m_Jobs[0], VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Produce, 0, nullptr);
        const Push analyseParams = Params();
        vkCmdPushConstants(m_Jobs[0], m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(analyseParams), &analyseParams);
        vkCmdDispatch(m_Jobs[0], 2, 1, 1);

        MODERN_CHECK(vkEndCommandBuffer(m_Jobs[0]));
    }

    void RecordCopy()
    {
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        MODERN_CHECK(vkBeginCommandBuffer(m_Jobs[1], &begin));
        VkBufferCopy2 region{VK_STRUCTURE_TYPE_BUFFER_COPY_2};
        region.size = bytes;
        VkCopyBufferInfo2 copy{VK_STRUCTURE_TYPE_COPY_BUFFER_INFO_2};
        copy.srcBuffer = m_Source->buffer;
        copy.dstBuffer = m_Samples->buffer;
        copy.regionCount = 1;
        copy.pRegions = &region;
        auto vkCmdCopyBuffer2 = DeviceProc<PFN_vkCmdCopyBuffer2>("vkCmdCopyBuffer2");
        vkCmdCopyBuffer2(m_Jobs[1], &copy);

        VkMemoryBarrier2 copiedSamples = {VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        copiedSamples.srcStageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
        copiedSamples.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        copiedSamples.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        copiedSamples.dstAccessMask = VK_ACCESS_2_SHADER_STORAGE_READ_BIT;
        VkDependencyInfo fragmentRead = {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        fragmentRead.memoryBarrierCount = 1;
        fragmentRead.pMemoryBarriers = &copiedSamples;
        vkCmdPipelineBarrier2(m_Jobs[1], &fragmentRead);

        MODERN_CHECK(vkEndCommandBuffer(m_Jobs[1]));
    }

    void SubmitJobs()
    {
        // 信号量保证计算先于复制。复制到片元读取的可见性由 RecordCopy 里的屏障保证。
        VkSubmitInfo2 submit[2] = {};
        VkCommandBufferSubmitInfo buffers[2] = {};
        VkSemaphoreSubmitInfo signals[2] = {};
        for (uint32 i = 0; i < 2; ++i)
        {
            buffers[i].sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
            buffers[i].commandBuffer = m_Jobs[i];
            signals[i].sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
            signals[i].semaphore = m_Ready;
            signals[i].value = uint64_t(m_Frame) * 2 + i + 1;
            signals[i].stageMask = i == 0 ? VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT : VK_PIPELINE_STAGE_2_COPY_BIT;
            submit[i].sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
            submit[i].commandBufferInfoCount = 1;
            submit[i].pCommandBufferInfos = &buffers[i];
            submit[i].signalSemaphoreInfoCount = 1;
            submit[i].pSignalSemaphoreInfos = &signals[i];
        }
        auto wait = signals[0];
        wait.stageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
        submit[1].waitSemaphoreInfoCount = 1;
        submit[1].pWaitSemaphoreInfos = &wait;
        auto vkQueueSubmit2 = DeviceProc<PFN_vkQueueSubmit2>("vkQueueSubmit2");
        MODERN_CHECK(vkQueueSubmit2(m_GfxQueue, 2, submit, VK_NULL_HANDLE));
    }

    void DrawSpectrum(VkCommandBuffer cmd)
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo colorTarget = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        colorTarget.imageView = m_Canvas->imageView;
        colorTarget.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorTarget.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorTarget.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorTarget.clearValue.color = {{0.013f, 0.024f, 0.053f, 1.0f}};

        VkRenderingInfo rendering = {VK_STRUCTURE_TYPE_RENDERING_INFO};
        rendering.renderArea.extent = m_Extent;
        rendering.layerCount = 1;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachments = &colorTarget;
        vkCmdBeginRendering(cmd, &rendering);
        Viewport(cmd);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Draw);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Layout, 0, 1, &m_Consume, 0, nullptr);
        const Push drawParams = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(drawParams), &drawParams);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
    }

    virtual void AfterPresent() override
    {
        auto vkGetSemaphoreCounterValue = DeviceProc<PFN_vkGetSemaphoreCounterValue>("vkGetSemaphoreCounterValue");
        MODERN_CHECK(vkGetSemaphoreCounterValue(m_Device, m_Ready, &m_Completed));
        m_Stats = "Timeline  " + std::to_string(m_Completed - 1) + "  ->  " + std::to_string(m_Completed);
    }

    virtual bool CheckResult() override
    {
        return m_Completed == 2 * uint64_t(m_Frame + 1);
    }

private:
    VkSemaphore                     m_Ready = VK_NULL_HANDLE;
    VkCommandBuffer                 m_Jobs[2] = {};
    VkDescriptorSet                 m_Produce = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Consume = VK_NULL_HANDLE;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Analyse = VK_NULL_HANDLE;
    VkPipeline                      m_Draw = VK_NULL_HANDLE;
    Buffer*                         m_Source = nullptr;
    Buffer*                         m_Samples = nullptr;
    uint64_t                        m_Completed = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<TimelineSubmissionDemo>(cmdLine);
}
