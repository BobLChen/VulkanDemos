#include "../common/modern/Lab.h"
#include "Vulkan/VulkanSwapChain.h"

using namespace modern;

// 分别查询窗口表面和无表面条件下的能力。将查询数量画成双环，
// 再用围栏确认本帧的呈现资源可复用。
class SurfaceQueryDemo final : public Lab
{
public:
    explicit SurfaceQueryDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "149  /  Surface Query", "EXT_surface_maintenance1 / present fence",
              "Formats\0Modes\0Queue depth\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        instanceExtensions.push_back("VK_KHR_get_surface_capabilities2");
        instanceExtensions.push_back("VK_EXT_surface_maintenance1");
        deviceExtensions.push_back("VK_EXT_swapchain_maintenance1");
        configureSwapchain = [this](VkInstance instance, VkPhysicalDevice device, VkSwapchainCreateInfoKHR& info)
        {
            m_Window = info.surface;
#if !PLATFORM_ANDROID
            auto m_Modes = reinterpret_cast<PFN_vkGetPhysicalDeviceSurfacePresentModesKHR>(
                vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSurfacePresentModesKHR"));
            auto query = reinterpret_cast<PFN_vkGetPhysicalDeviceSurfaceCapabilities2KHR>(
                vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSurfaceCapabilities2KHR"));
            uint32 count = 0;
            if (!m_Modes || !query || m_Modes(device, m_Window, &count, nullptr) != VK_SUCCESS)
                return;
            std::vector<VkPresentModeKHR> list(count);
            if (m_Modes(device, m_Window, &count, list.data()) != VK_SUCCESS)
                return;
            for (auto item : list)
            {
                if (item != VK_PRESENT_MODE_FIFO_LATEST_READY_EXT)
                    continue;
                VkSurfacePresentModeEXT modeInfo{VK_STRUCTURE_TYPE_SURFACE_PRESENT_MODE_EXT};
                modeInfo.presentMode = item;
                VkPhysicalDeviceSurfaceInfo2KHR surface{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SURFACE_INFO_2_KHR,
                    &modeInfo};
                surface.surface = m_Window;
                VkSurfaceCapabilities2KHR caps{VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_2_KHR};
                if (query(device, &surface, &caps) != VK_SUCCESS)
                    continue;
                const auto& limits = caps.surfaceCapabilities;
                if (info.minImageCount >= limits.minImageCount &&
                    (!limits.maxImageCount || info.minImageCount <= limits.maxImageCount))
                {
                    info.presentMode = item;
                    m_SelectedLatest = true;
                }
            }
#endif
        };
#if PLATFORM_ANDROID
        instanceExtensions.push_back("VK_GOOGLE_surfaceless_query");
#else
        deviceExtensions.push_back("VK_EXT_present_mode_fifo_latest_ready");
#endif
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
        VkPhysicalDeviceSwapchainMaintenance1FeaturesEXT supportedSwap = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_EXT};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedSwap;
#if !PLATFORM_ANDROID
        VkPhysicalDevicePresentModeFifoLatestReadyFeaturesEXT supportedLatest = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_MODE_FIFO_LATEST_READY_FEATURES_EXT};
        supportedSwap.pNext = &supportedLatest;
#endif
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedSwap.swapchainMaintenance1)
        {
            return "swapchainMaintenance1";
        }
#if !PLATFORM_ANDROID
        if (!supportedLatest.presentModeFifoLatestReady)
        {
            return "presentModeFifoLatestReady";
        }
#endif

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Swap.swapchainMaintenance1 = VK_TRUE;
        m_DeviceFeatures.pNext = &m_Swap;
#if PLATFORM_ANDROID
        m_Swap.pNext = &m_Vulkan13;
#else
        m_Latest.presentModeFifoLatestReady = VK_TRUE;
        m_Swap.pNext = &m_Latest;
        m_Latest.pNext = &m_Vulkan13;
#endif
        return nullptr;
    }

    virtual void Build() override
    {
        auto list = MODERN_INSTANCE(vkGetPhysicalDeviceSurfaceFormatsKHR);
        auto options = MODERN_INSTANCE(vkGetPhysicalDeviceSurfacePresentModesKHR);
        MODERN_CHECK(list(m_Gpu, m_Window, &m_Formats, nullptr));
        MODERN_CHECK(options(m_Gpu, m_Window, &m_Modes, nullptr));
#if PLATFORM_ANDROID
        MODERN_CHECK(list(m_Gpu, VK_NULL_HANDLE, &m_AnyFormats, nullptr));
        MODERN_CHECK(options(m_Gpu, VK_NULL_HANDLE, &m_AnyModes, nullptr));
#else
        std::vector<VkPresentModeKHR> entries(m_Modes);
        MODERN_CHECK(options(m_Gpu, m_Window, &m_Modes, entries.data()));
        for (auto item : entries)
        {
            m_HasLatest |= item == VK_PRESENT_MODE_FIFO_LATEST_READY_EXT;
        }
#endif
        VkSurfacePresentModeEXT query{VK_STRUCTURE_TYPE_SURFACE_PRESENT_MODE_EXT};
        query.presentMode = VK_PRESENT_MODE_FIFO_KHR;
        VkPhysicalDeviceSurfaceInfo2KHR surface{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SURFACE_INFO_2_KHR, &query};
        surface.surface = m_Window;
        VkSurfacePresentModeCompatibilityEXT allowed{VK_STRUCTURE_TYPE_SURFACE_PRESENT_MODE_COMPATIBILITY_EXT};
        VkSurfaceCapabilities2KHR caps{VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_2_KHR, &allowed};
        MODERN_CHECK(MODERN_INSTANCE(vkGetPhysicalDeviceSurfaceCapabilities2KHR)(m_Gpu, &surface, &caps));
        m_Minimum = caps.surfaceCapabilities.minImageCount;
        m_Compatible = allowed.presentModeCount;
        VkFenceCreateInfo info{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        MODERN_CHECK(vkCreateFence(m_Device, &info, nullptr, &m_Fence));
        Defer(
            [this]()
            {
                vkDestroyFence(m_Device, m_Fence, nullptr);
            });
        m_Present.swapchainCount = 1;
        m_Present.pFences = &m_Fence;
        m_Layout = Layout();

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("149_SurfaceQuery/Bars.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        GetVulkanRHI()->GetSwapChain()->SetPresentInfo(&m_Present);
        const uint32 a = m_Mode == 0 ? m_Formats : m_Mode == 1 ? m_Modes : m_Minimum;
        const uint32 b = m_Mode == 0 ? m_AnyFormats : m_Mode == 1 ? m_AnyModes : m_Compatible;
        m_Stats = m_Mode == 2 ? "FIFO min / compatible " : "Window / surfaceless ";
        m_Stats += std::to_string(a) + " / " + (b ? std::to_string(b) : "n/a");
#if !PLATFORM_ANDROID
        if (m_Mode == 1)
        {
            m_Stats += m_SelectedLatest ? " / latest active" : m_HasLatest ? " / latest listed" : " / no latest";
        }
#endif
        auto p = Params();
        p.data[0] = float(a);
        p.data[1] = float(b);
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
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDraw(cmd, 3, 1, 0, 0);
        vkCmdEndRendering(cmd);
    }

    virtual void AfterPresent() override
    {
        MODERN_CHECK(vkWaitForFences(m_Device, 1, &m_Fence, VK_TRUE, 2000000000ull));
        MODERN_CHECK(vkResetFences(m_Device, 1, &m_Fence));
    }

    virtual bool CheckResult() override
    {
        return m_Formats && m_Modes && m_Minimum && m_Compatible;
    }

private:
    VkPhysicalDeviceSwapchainMaintenance1FeaturesEXT m_Swap{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_EXT};
#if !PLATFORM_ANDROID
    VkPhysicalDevicePresentModeFifoLatestReadyFeaturesEXT m_Latest{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_MODE_FIFO_LATEST_READY_FEATURES_EXT};
#endif
    VkSurfaceKHR                    m_Window{};
    VkFence                         m_Fence = VK_NULL_HANDLE;
    VkSwapchainPresentFenceInfoEXT  m_Present{VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_FENCE_INFO_EXT};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    uint32                          m_Formats = 0;
    uint32                          m_Modes = 0;
    uint32                          m_Minimum = 0;
    uint32                          m_Compatible = 0;
    uint32                          m_AnyFormats = 0;
    uint32                          m_AnyModes = 0;
    bool                            m_HasLatest = false;
    bool                            m_SelectedLatest = false;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<SurfaceQueryDemo>(cmdLine);
}
