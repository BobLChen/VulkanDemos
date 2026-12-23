#include "../common/modern/Lab.h"
#include "Vulkan/VulkanSwapChain.h"

using namespace modern;

// 用同一帧编号串起唤醒、模拟、提交和呈现标记。读取驱动反馈时注意哪些帧已产生完整报告。
class LatencyMarkersDemo final : public Lab
{
public:
    explicit LatencyMarkersDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "127  /  Latency Markers", "VK_NV_low_latency2 / NV_present_metering",
              "Regular\0Low latency\0Meter pair\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_present_id");
        deviceExtensions.push_back("VK_NV_low_latency");
        deviceExtensions.push_back("VK_NV_low_latency2");
        deviceExtensions.push_back("VK_NV_present_metering");
        configureSwapchain = [this](VkInstance, VkPhysicalDevice, VkSwapchainCreateInfoKHR& info)
        {
            m_Config.latencyModeEnable = VK_TRUE;
            m_Config.pNext = info.pNext;
            info.pNext = &m_Config;
        };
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
        VkPhysicalDevicePresentIdFeaturesKHR supportedIdFeature = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR};
        VkPhysicalDevicePresentMeteringFeaturesNV supportedMeter = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_METERING_FEATURES_NV};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedIdFeature;
        supportedIdFeature.pNext = &supportedMeter;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan12.timelineSemaphore)
        {
            return "timelineSemaphore";
        }
        if (!supportedIdFeature.presentId)
        {
            return "presentId";
        }
        if (!supportedMeter.presentMetering)
        {
            return "presentMetering";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan12.timelineSemaphore = VK_TRUE;
        m_IdFeature.presentId = VK_TRUE;
        m_Meter.presentMetering = VK_TRUE;

        m_DeviceFeatures.pNext = &m_IdFeature;
        m_IdFeature.pNext = &m_Meter;
        m_Meter.pNext = &m_Vulkan13;
        return nullptr;
    }

    void Mark(VkLatencyMarkerNV marker)
    {
        VkSetLatencyMarkerInfoNV info{VK_STRUCTURE_TYPE_SET_LATENCY_MARKER_INFO_NV};
        info.presentID = m_Serial;
        info.marker = marker;
        MODERN_DEVICE(vkSetLatencyMarkerNV)(m_Device, m_Swap, &info);
    }

    virtual void Build() override
    {
        m_Swap = GetVulkanRHI()->GetSwapChain()->GetInstanceHandle();
        VkSemaphoreTypeCreateInfo type{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
        type.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
        VkSemaphoreCreateInfo create{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO, &type};
        MODERN_CHECK(vkCreateSemaphore(m_Device, &create, nullptr, &m_Wake));
        Defer(
            [this]()
            {
                vkDestroySemaphore(m_Device, m_Wake, nullptr);
            });
        m_Id.swapchainCount = 1;
        m_Id.pPresentIds = &m_Serial;
        m_Batch.numFramesPerBatch = 2;
        m_Layout = Layout();

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("127_LatencyMarkers/Orbit.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        ++m_Serial;
        if (m_Mode != m_Previous)
        {
            VkLatencySleepModeInfoNV set{VK_STRUCTURE_TYPE_LATENCY_SLEEP_MODE_INFO_NV};
            set.lowLatencyMode = m_Mode == 1;
            MODERN_CHECK(MODERN_DEVICE(vkSetLatencySleepModeNV)(m_Device, m_Swap, &set));
            m_Previous = m_Mode;
        }
        if (m_Mode == 1)
        {
            VkLatencySleepInfoNV sleep{VK_STRUCTURE_TYPE_LATENCY_SLEEP_INFO_NV};
            sleep.signalSemaphore = m_Wake;
            sleep.value = m_Serial;
            MODERN_CHECK(MODERN_DEVICE(vkLatencySleepNV)(m_Device, m_Swap, &sleep));
            VkSemaphoreWaitInfo wait{VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO};
            wait.semaphoreCount = 1;
            wait.pSemaphores = &m_Wake;
            wait.pValues = &m_Serial;
            MODERN_CHECK(MODERN_DEVICE(vkWaitSemaphores)(m_Device, &wait, 2000000000ull));
        }
        Mark(VK_LATENCY_MARKER_SIMULATION_START_NV);
        m_Id.pNext = nullptr;
        if (m_Mode == 2 && m_Serial >= m_NextBatch)
        {
            m_Batch.presentConfigFeedback = 0;
            m_Id.pNext = &m_Batch;
            m_NextBatch = m_Serial + m_Batch.numFramesPerBatch;
        }
        GetVulkanRHI()->GetSwapChain()->SetPresentInfo(&m_Id);
        Mark(VK_LATENCY_MARKER_SIMULATION_END_NV);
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

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
        Mark(VK_LATENCY_MARKER_RENDERSUBMIT_START_NV);
    }

    virtual void AfterPresent() override
    {
        Mark(VK_LATENCY_MARKER_RENDERSUBMIT_END_NV);
        VkGetLatencyMarkerInfoNV info{VK_STRUCTURE_TYPE_GET_LATENCY_MARKER_INFO_NV};
        auto timings = MODERN_DEVICE(vkGetLatencyTimingsNV);
        timings(m_Device, m_Swap, &info);
        std::vector<VkLatencyTimingsFrameReportNV> records(info.timingCount,
            {VK_STRUCTURE_TYPE_LATENCY_TIMINGS_FRAME_REPORT_NV});
        if (!records.empty())
        {
            info.pTimings = records.data();
            timings(m_Device, m_Swap, &info);
        }
        m_Stats = "Frame " + std::to_string(m_Serial) + " / reports " + std::to_string(info.timingCount);
        if (m_Mode == 0)
        {
            VkBool32 legacy = VK_FALSE;
            MODERN_DEVICE(vkGetSleepStatusLegacyNV)(m_Device, &legacy);
            m_Stats += legacy ? " / legacy on" : " / legacy off";
        }
        if (m_Mode == 2)
        {
            m_Stats += " / status " + std::to_string(m_Batch.presentConfigFeedback);
        }
    }

private:
    VkPhysicalDevicePresentIdFeaturesKHR m_IdFeature{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR};
    VkPhysicalDevicePresentMeteringFeaturesNV m_Meter{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_METERING_FEATURES_NV};
    VkSwapchainLatencyCreateInfoNV  m_Config{VK_STRUCTURE_TYPE_SWAPCHAIN_LATENCY_CREATE_INFO_NV};
    VkSetPresentConfigNV            m_Batch{VK_STRUCTURE_TYPE_SET_PRESENT_CONFIG_NV};
    VkPresentIdKHR                  m_Id{VK_STRUCTURE_TYPE_PRESENT_ID_KHR};
    VkSwapchainKHR                  m_Swap = VK_NULL_HANDLE;
    VkSemaphore                     m_Wake = VK_NULL_HANDLE;
    uint64_t                        m_Serial = 0;
    uint64_t                        m_NextBatch = 1;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    int                             m_Previous = -1;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<LatencyMarkersDemo>(cmdLine);
}
