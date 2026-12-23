#include "../common/modern/Lab.h"
#include "Vulkan/VulkanSwapChain.h"

using namespace modern;

// 围栏与呈现编号解决不同的等待问题。跟踪本帧的编号进入呈现链、等待返回以及围栏复用。
class PresentWaitDemo final : public Lab
{
public:
    explicit PresentWaitDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "125  /  Present Wait", "Present ID / wait 1 + 2 / swapchain maintenance",
              "Fence\0Present wait\0Present wait 2\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        instanceExtensions.push_back("VK_KHR_get_surface_capabilities2");
        instanceExtensions.push_back("VK_KHR_surface_maintenance1");
        instanceExtensions.push_back("VK_KHR_portability_enumeration");
        instanceFlags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
        deviceExtensions.push_back("VK_KHR_present_id");
        deviceExtensions.push_back("VK_KHR_present_wait");
        deviceExtensions.push_back("VK_KHR_present_id2");
        deviceExtensions.push_back("VK_KHR_present_wait2");
        deviceExtensions.push_back("VK_KHR_swapchain_maintenance1");
        configureSwapchain = [this](VkInstance instance, VkPhysicalDevice device, VkSwapchainCreateInfoKHR& info)
        {
            auto query = reinterpret_cast<PFN_vkGetPhysicalDeviceSurfaceCapabilities2KHR>(
                vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceSurfaceCapabilities2KHR"));
            if (!query)
            {
                return;
            }
            VkPhysicalDeviceSurfaceInfo2KHR surface{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SURFACE_INFO_2_KHR};
            surface.surface = info.surface;
            VkSurfaceCapabilitiesPresentWait2KHR b{VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_PRESENT_WAIT_2_KHR};
            VkSurfaceCapabilitiesPresentId2KHR a{VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_PRESENT_ID_2_KHR, &b};
            VkSurfaceCapabilities2KHR props{VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_2_KHR, &a};
            m_Version2 =
                query(device, &surface, &props) == VK_SUCCESS && a.presentId2Supported && b.presentWait2Supported;
            if (m_Version2)
            {
                info.flags |= VK_SWAPCHAIN_CREATE_PRESENT_ID_2_BIT_KHR | VK_SWAPCHAIN_CREATE_PRESENT_WAIT_2_BIT_KHR;
            }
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
        VkPhysicalDevicePresentIdFeaturesKHR supportedPresent = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR};
        VkPhysicalDevicePresentWaitFeaturesKHR supportedWait = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_FEATURES_KHR};
        VkPhysicalDevicePresentId2FeaturesKHR supportedPresent2 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_2_FEATURES_KHR};
        VkPhysicalDevicePresentWait2FeaturesKHR supportedWait2 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_2_FEATURES_KHR};
        VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR supportedSwap = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedPresent;
        supportedPresent.pNext = &supportedWait;
        supportedWait.pNext = &supportedPresent2;
        supportedPresent2.pNext = &supportedWait2;
        supportedWait2.pNext = &supportedSwap;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedPresent.presentId)
        {
            return "presentId";
        }
        if (!supportedWait.presentWait)
        {
            return "presentWait";
        }
        if (!supportedPresent2.presentId2)
        {
            return "presentId2";
        }
        if (!supportedWait2.presentWait2)
        {
            return "presentWait2";
        }
        if (!supportedSwap.swapchainMaintenance1)
        {
            return "swapchainMaintenance1";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Present.presentId = VK_TRUE;
        m_Wait.presentWait = VK_TRUE;
        m_Present2.presentId2 = VK_TRUE;
        m_Wait2.presentWait2 = VK_TRUE;
        m_Swap.swapchainMaintenance1 = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Present;
        m_Present.pNext = &m_Wait;
        m_Wait.pNext = &m_Present2;
        m_Present2.pNext = &m_Wait2;
        m_Wait2.pNext = &m_Swap;
        m_Swap.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        VkFenceCreateInfo create{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        MODERN_CHECK(vkCreateFence(m_Device, &create, nullptr, &m_Complete));
        Defer(
            [this]()
            {
                vkDestroyFence(m_Device, m_Complete, nullptr);
            });
        m_Id.swapchainCount = m_Id2.swapchainCount = m_Fence.swapchainCount = 1;
        m_Id.pPresentIds = m_Id2.pPresentIds = &m_Serial;
        m_Fence.pFences = &m_Complete;
        m_Layout = Layout();

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("125_PresentWait/Sweep.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        ++m_Serial;
        const bool second = m_Mode == 2 && m_Version2;
        m_Fence.pNext = second ? static_cast<const void*>(&m_Id2) : static_cast<const void*>(&m_Id);
        GetVulkanRHI()->GetSwapChain()->SetPresentInfo(&m_Fence);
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

    virtual void AfterPresent() override
    {
        const auto chain = GetVulkanRHI()->GetSwapChain()->GetInstanceHandle();
        constexpr uint64_t limit = 2000000000ull;
        MODERN_CHECK(vkWaitForFences(m_Device, 1, &m_Complete, VK_TRUE, limit));
        MODERN_CHECK(vkResetFences(m_Device, 1, &m_Complete));
        const bool second = m_Mode == 2 && m_Version2;
        if (second)
        {
            VkPresentWait2InfoKHR info{VK_STRUCTURE_TYPE_PRESENT_WAIT_2_INFO_KHR};
            info.presentId = m_Serial;
            info.timeout = limit;
            MODERN_CHECK(MODERN_DEVICE(vkWaitForPresent2KHR)(m_Device, chain, &info));
        }
        else if (m_Mode != 0)
        {
            MODERN_CHECK(MODERN_DEVICE(vkWaitForPresentKHR)(m_Device, chain, m_Serial, limit));
        }
        m_Stats = "ID " + std::to_string(m_Serial) +
                  (m_Mode == 0     ? " / fence"
                      : second     ? " / wait 2"
                      : m_Version2 ? " / wait 1"
                                   : " / wait 1 only");
        m_Confirmed = true;
    }

    virtual bool CheckResult() override
    {
        return m_Confirmed && m_Serial == m_Frame + 1;
    }

private:
    VkPhysicalDevicePresentIdFeaturesKHR m_Present{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR};
    VkPhysicalDevicePresentWaitFeaturesKHR m_Wait{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_FEATURES_KHR};
    VkPhysicalDevicePresentId2FeaturesKHR m_Present2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_2_FEATURES_KHR};
    VkPhysicalDevicePresentWait2FeaturesKHR m_Wait2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_2_FEATURES_KHR};
    VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR m_Swap{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR};
    bool                            m_Version2 = false;
    uint64_t                        m_Serial = 0;
    VkFence                         m_Complete = VK_NULL_HANDLE;
    VkPresentIdKHR                  m_Id{VK_STRUCTURE_TYPE_PRESENT_ID_KHR};
    VkPresentId2KHR                 m_Id2{VK_STRUCTURE_TYPE_PRESENT_ID_2_KHR};
    VkSwapchainPresentFenceInfoKHR  m_Fence{VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_FENCE_INFO_KHR};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    bool                            m_Confirmed = false;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<PresentWaitDemo>(cmdLine);
}
