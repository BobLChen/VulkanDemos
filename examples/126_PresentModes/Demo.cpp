#include "../common/modern/Lab.h"
#include "Vulkan/VulkanSwapChain.h"
#include <algorithm>

using namespace modern;

class PresentModes final : public Lab
{
public:
    explicit PresentModes(const std::vector<std::string>& args)
        : Lab(args, "126  /  Present Modes", "Swapchain maintenance / FIFO latest ready / timing",
              "FIFO\0Latest ready\0Low queueing\0", 3)
    {
        instanceExtensions.push_back("VK_KHR_get_surface_capabilities2");
        instanceExtensions.push_back("VK_KHR_surface_maintenance1");
        Extension("VK_KHR_calibrated_timestamps");
        Extension("VK_KHR_present_id2");
        profile.Attach(present);
        profile.Need(present.presentId2, "presentId2");
        Extension("VK_EXT_present_timing");
        profile.Attach(timing);
        profile.Need(timing.presentTiming, "presentTiming");
        Extension("VK_KHR_present_mode_fifo_latest_ready");
        profile.Attach(fifo);
        profile.Need(fifo.presentModeFifoLatestReady, "presentModeFifoLatestReady");
        Extension("VK_KHR_swapchain_maintenance1");
        profile.Attach(swap);
        profile.Need(swap.swapchainMaintenance1, "swapchainMaintenance1");
        profile.configureSwapchain = [this](VkInstance instance, VkPhysicalDevice device, VkSwapchainCreateInfoKHR& info) {
            Choose(instance,device,info);
        };
    }

    VkPhysicalDevicePresentId2FeaturesKHR present{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_2_FEATURES_KHR};
    VkPhysicalDevicePresentTimingFeaturesEXT timing{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_TIMING_FEATURES_EXT};
    VkPhysicalDevicePresentModeFifoLatestReadyFeaturesKHR fifo{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_MODE_FIFO_LATEST_READY_FEATURES_KHR};
    VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR swap{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR};

    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkSwapchainPresentModesCreateInfoKHR enabled{VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_MODES_CREATE_INFO_KHR};
    VkSwapchainPresentModeInfoKHR selection{VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_MODE_INFO_KHR};
    std::vector<VkPresentModeKHR> allowed;
    VkPresentModeKHR active = VK_PRESENT_MODE_FIFO_KHR;
    bool clock = false;
    uint64_t interval = 0;

    void Choose(VkInstance instance,VkPhysicalDevice device,VkSwapchainCreateInfoKHR& info)
    {
        auto query=reinterpret_cast<PFN_vkGetPhysicalDeviceSurfaceCapabilities2KHR>(
            vkGetInstanceProcAddr(instance,"vkGetPhysicalDeviceSurfaceCapabilities2KHR"));
        if (!query) return;
        VkSurfacePresentModeKHR modeInfo{VK_STRUCTURE_TYPE_SURFACE_PRESENT_MODE_KHR};
        modeInfo.presentMode=VK_PRESENT_MODE_FIFO_KHR;
        VkPhysicalDeviceSurfaceInfo2KHR surface{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SURFACE_INFO_2_KHR,&modeInfo};
        surface.surface=info.surface;
        VkPresentTimingSurfaceCapabilitiesEXT time{VK_STRUCTURE_TYPE_PRESENT_TIMING_SURFACE_CAPABILITIES_EXT};
        VkSurfaceCapabilitiesPresentId2KHR id{VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_PRESENT_ID_2_KHR,&time};
        VkSurfacePresentModeCompatibilityKHR modes{VK_STRUCTURE_TYPE_SURFACE_PRESENT_MODE_COMPATIBILITY_KHR,&id};
        VkSurfaceCapabilities2KHR caps{VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_2_KHR,&modes};
        if (query(device,&surface,&caps)!=VK_SUCCESS || !modes.presentModeCount) return;
        std::vector<VkPresentModeKHR> compatible(modes.presentModeCount);
        modes.pPresentModes=compatible.data();
        if (query(device,&surface,&caps)!=VK_SUCCESS) return;
        clock=time.presentTimingSupported && id.presentId2Supported;
        if (clock) info.flags |= VK_SWAPCHAIN_CREATE_PRESENT_TIMING_BIT_EXT | VK_SWAPCHAIN_CREATE_PRESENT_ID_2_BIT_KHR;
        caps.pNext=nullptr;
        allowed.clear();
        for (auto candidate : compatible) {
            if (candidate!=VK_PRESENT_MODE_FIFO_KHR && candidate!=VK_PRESENT_MODE_FIFO_LATEST_READY_KHR &&
                candidate!=VK_PRESENT_MODE_IMMEDIATE_KHR && candidate!=VK_PRESENT_MODE_MAILBOX_KHR) continue;
            modeInfo.presentMode=candidate;
            if (query(device,&surface,&caps)!=VK_SUCCESS) continue;
            auto limits=caps.surfaceCapabilities;
            if (limits.minImageCount>info.minImageCount || (limits.maxImageCount && limits.maxImageCount<info.minImageCount))
                continue;
            allowed.push_back(candidate);
        }
        if (!Supports(VK_PRESENT_MODE_FIFO_KHR)) return;
        info.presentMode=VK_PRESENT_MODE_FIFO_KHR;
        enabled.presentModeCount=uint32(allowed.size());
        enabled.pPresentModes=allowed.data();
        enabled.pNext=info.pNext;
        info.pNext=&enabled;
    }

    bool Supports(VkPresentModeKHR value) const
    {
        return std::find(allowed.begin(),allowed.end(),value)!=allowed.end();
    }

    void Build() override
    {
        if (!enabled.presentModeCount) throw std::runtime_error("No compatible FIFO modes");
        if (clock) {
            VkSwapchainTimingPropertiesEXT refresh{VK_STRUCTURE_TYPE_SWAPCHAIN_TIMING_PROPERTIES_EXT};
            MODERN_CHECK(MODERN_DEVICE(vkGetSwapchainTimingPropertiesEXT)(m_Device,
                GetVulkanRHI()->GetSwapChain()->GetInstanceHandle(),&refresh,nullptr));
            interval=refresh.refreshDuration;
        }
        selection.swapchainCount=1;
        selection.pPresentModes=&active;
        layout=Layout();
        pipeline=Graphics(layout,"73_DynamicRendering/Screen.vert","126_PresentModes/Frames.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        active=VK_PRESENT_MODE_FIFO_KHR;
        std::string label="FIFO";
        if (mode==1 && Supports(VK_PRESENT_MODE_FIFO_LATEST_READY_KHR)) {
            active=VK_PRESENT_MODE_FIFO_LATEST_READY_KHR;
            label="FIFO latest";
        } else if (mode==2) {
            if (Supports(VK_PRESENT_MODE_MAILBOX_KHR)) {
                active=VK_PRESENT_MODE_MAILBOX_KHR;
                label="Mailbox";
            } else if (Supports(VK_PRESENT_MODE_IMMEDIATE_KHR)) {
                active=VK_PRESENT_MODE_IMMEDIATE_KHR;
                label="Immediate";
            }
        }
        if (mode!=0 && active==VK_PRESENT_MODE_FIFO_KHR) label="FIFO fallback";
        stats=label+" / "+std::to_string(allowed.size())+" modes";
        stats+=interval?" / "+std::to_string(interval/1000)+" us":" / no duration";
        GetVulkanRHI()->GetSwapChain()->SetPresentInfo(&selection);
        Begin(cmd);
        Draw(cmd,pipeline,layout);
        End(cmd);
    }
};

MODERN_DEMO(PresentModes)
