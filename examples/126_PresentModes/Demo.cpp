#include "../common/modern/Lab.h"
#include "Vulkan/VulkanSwapChain.h"
#include <algorithm>

using namespace modern;

// 先查询基准模式允许的切换范围，再按交换链图像数量筛选。逐帧选择必须落在创建时声明的集合内。
class PresentModesDemo final : public Lab
{
public:
    explicit PresentModesDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "126  /  Present Modes", "Swapchain maintenance / FIFO latest ready / timing",
              "FIFO\0Latest ready\0Low queueing\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        instanceExtensions.push_back("VK_KHR_get_surface_capabilities2");
        instanceExtensions.push_back("VK_KHR_surface_maintenance1");
        deviceExtensions.push_back("VK_KHR_calibrated_timestamps");
        deviceExtensions.push_back("VK_KHR_present_id2");
        deviceExtensions.push_back("VK_EXT_present_timing");
        deviceExtensions.push_back("VK_KHR_present_mode_fifo_latest_ready");
        deviceExtensions.push_back("VK_KHR_swapchain_maintenance1");
        configureSwapchain = [this](VkInstance instance, VkPhysicalDevice device, VkSwapchainCreateInfoKHR& info)
        {
            Choose(instance, device, info);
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
        VkPhysicalDevicePresentId2FeaturesKHR supportedPresent = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_2_FEATURES_KHR};
        VkPhysicalDevicePresentTimingFeaturesEXT supportedTiming = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_TIMING_FEATURES_EXT};
        VkPhysicalDevicePresentModeFifoLatestReadyFeaturesKHR supportedFifo = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_MODE_FIFO_LATEST_READY_FEATURES_KHR};
        VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR supportedSwap = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedPresent;
        supportedPresent.pNext = &supportedTiming;
        supportedTiming.pNext = &supportedFifo;
        supportedFifo.pNext = &supportedSwap;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedPresent.presentId2)
        {
            return "presentId2";
        }
        if (!supportedTiming.presentTiming)
        {
            return "presentTiming";
        }
        if (!supportedFifo.presentModeFifoLatestReady)
        {
            return "presentModeFifoLatestReady";
        }
        if (!supportedSwap.swapchainMaintenance1)
        {
            return "swapchainMaintenance1";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Present.presentId2 = VK_TRUE;
        m_Timing.presentTiming = VK_TRUE;
        m_Fifo.presentModeFifoLatestReady = VK_TRUE;
        m_Swap.swapchainMaintenance1 = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Present;
        m_Present.pNext = &m_Timing;
        m_Timing.pNext = &m_Fifo;
        m_Fifo.pNext = &m_Swap;
        m_Swap.pNext = &m_Vulkan13;
        return nullptr;
    }

    void Choose(VkInstance instance, VkPhysicalDevice device, VkSwapchainCreateInfoKHR& info)
    {
        auto query = reinterpret_cast<PFN_vkGetPhysicalDeviceSurfaceCapabilities2KHR>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSurfaceCapabilities2KHR"));
        if (!query)
        {
            return;
        }
        VkSurfacePresentModeKHR modeInfo{VK_STRUCTURE_TYPE_SURFACE_PRESENT_MODE_KHR};
        modeInfo.presentMode = VK_PRESENT_MODE_FIFO_KHR;
        VkPhysicalDeviceSurfaceInfo2KHR surface{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SURFACE_INFO_2_KHR, &modeInfo};
        surface.surface = info.surface;
        VkPresentTimingSurfaceCapabilitiesEXT time{VK_STRUCTURE_TYPE_PRESENT_TIMING_SURFACE_CAPABILITIES_EXT};
        VkSurfaceCapabilitiesPresentId2KHR id{VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_PRESENT_ID_2_KHR, &time};
        VkSurfacePresentModeCompatibilityKHR modes{VK_STRUCTURE_TYPE_SURFACE_PRESENT_MODE_COMPATIBILITY_KHR, &id};
        VkSurfaceCapabilities2KHR caps{VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_2_KHR, &modes};
        if (query(device, &surface, &caps) != VK_SUCCESS || !modes.presentModeCount)
        {
            return;
        }
        std::vector<VkPresentModeKHR> compatible(modes.presentModeCount);
        modes.pPresentModes = compatible.data();
        if (query(device, &surface, &caps) != VK_SUCCESS)
        {
            return;
        }
        m_Clock = time.presentTimingSupported && id.presentId2Supported;
        if (m_Clock)
        {
            info.flags |= VK_SWAPCHAIN_CREATE_PRESENT_TIMING_BIT_EXT | VK_SWAPCHAIN_CREATE_PRESENT_ID_2_BIT_KHR;
        }
        caps.pNext = nullptr;
        m_Allowed.clear();
        for (auto candidate : compatible)
        {
            if (candidate != VK_PRESENT_MODE_FIFO_KHR && candidate != VK_PRESENT_MODE_FIFO_LATEST_READY_KHR &&
                candidate != VK_PRESENT_MODE_IMMEDIATE_KHR && candidate != VK_PRESENT_MODE_MAILBOX_KHR)
            {
                continue;
            }
            modeInfo.presentMode = candidate;
            if (query(device, &surface, &caps) != VK_SUCCESS)
            {
                continue;
            }
            auto limits = caps.surfaceCapabilities;
            if (limits.minImageCount > info.minImageCount ||
                (limits.maxImageCount && limits.maxImageCount < info.minImageCount))
            {
                continue;
            }
            m_Allowed.push_back(candidate);
        }
        if (!Supports(VK_PRESENT_MODE_FIFO_KHR))
        {
            return;
        }
        info.presentMode = VK_PRESENT_MODE_FIFO_KHR;
        m_Enabled.presentModeCount = uint32(m_Allowed.size());
        m_Enabled.pPresentModes = m_Allowed.data();
        m_Enabled.pNext = info.pNext;
        info.pNext = &m_Enabled;
    }

    bool Supports(VkPresentModeKHR candidate) const
    {
        return std::find(m_Allowed.begin(), m_Allowed.end(), candidate) != m_Allowed.end();
    }

    virtual void Build() override
    {
        if (!m_Enabled.presentModeCount)
        {
            throw std::runtime_error("No compatible FIFO modes");
        }
        if (m_Clock)
        {
            VkSwapchainTimingPropertiesEXT refresh{VK_STRUCTURE_TYPE_SWAPCHAIN_TIMING_PROPERTIES_EXT};
            MODERN_CHECK(MODERN_DEVICE(vkGetSwapchainTimingPropertiesEXT)(m_Device,
                GetVulkanRHI()->GetSwapChain()->GetInstanceHandle(), &refresh, nullptr));
            m_Interval = refresh.refreshDuration;
        }
        m_Selection.swapchainCount = 1;
        m_Selection.pPresentModes = &m_Active;
        m_Layout = Layout();

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("126_PresentModes/Frames.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        m_Active = VK_PRESENT_MODE_FIFO_KHR;
        std::string label = "FIFO";
        if (m_Mode == 1 && Supports(VK_PRESENT_MODE_FIFO_LATEST_READY_KHR))
        {
            m_Active = VK_PRESENT_MODE_FIFO_LATEST_READY_KHR;
            label = "FIFO latest";
        }
        else if (m_Mode == 2)
        {
            if (Supports(VK_PRESENT_MODE_MAILBOX_KHR))
            {
                m_Active = VK_PRESENT_MODE_MAILBOX_KHR;
                label = "Mailbox";
            }
            else if (Supports(VK_PRESENT_MODE_IMMEDIATE_KHR))
            {
                m_Active = VK_PRESENT_MODE_IMMEDIATE_KHR;
                label = "Immediate";
            }
        }
        if (m_Mode != 0 && m_Active == VK_PRESENT_MODE_FIFO_KHR)
        {
            label = "FIFO fallback";
        }
        m_Stats = label + " / " + std::to_string(m_Allowed.size()) + " modes";
        m_Stats += m_Interval ? " / " + std::to_string(m_Interval / 1000) + " us" : " / no duration";
        GetVulkanRHI()->GetSwapChain()->SetPresentInfo(&m_Selection);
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
    }

private:
    VkPhysicalDevicePresentId2FeaturesKHR m_Present{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_2_FEATURES_KHR};
    VkPhysicalDevicePresentTimingFeaturesEXT m_Timing{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_TIMING_FEATURES_EXT};
    VkPhysicalDevicePresentModeFifoLatestReadyFeaturesKHR m_Fifo{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_MODE_FIFO_LATEST_READY_FEATURES_KHR};
    VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR m_Swap{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkSwapchainPresentModesCreateInfoKHR m_Enabled{VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_MODES_CREATE_INFO_KHR};
    VkSwapchainPresentModeInfoKHR   m_Selection{VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_MODE_INFO_KHR};
    std::vector<VkPresentModeKHR>   m_Allowed;
    VkPresentModeKHR                m_Active = VK_PRESENT_MODE_FIFO_KHR;
    bool                            m_Clock = false;
    uint64_t                        m_Interval = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<PresentModesDemo>(cmdLine);
}
