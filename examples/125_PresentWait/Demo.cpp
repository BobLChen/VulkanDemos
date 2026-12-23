#include "../common/modern/Lab.h"
#include "Vulkan/VulkanSwapChain.h"

using namespace modern;

class PresentWait final : public Lab
{
public:
    explicit PresentWait(const std::vector<std::string>& args)
        : Lab(args, "125  /  Present Wait", "Present ID / wait 1 + 2 / swapchain maintenance",
              "Fence\0Present wait\0Present wait 2\0", 3)
    {
        instanceExtensions.push_back("VK_KHR_get_surface_capabilities2");
        instanceExtensions.push_back("VK_KHR_surface_maintenance1");
        instanceExtensions.push_back("VK_KHR_portability_enumeration");
        profile.instanceFlags |= VK_INSTANCE_CREATE_ENUMERATE_PORTABILITY_BIT_KHR;
        Extension("VK_KHR_present_id");
        profile.Attach(present);
        profile.Need(present.presentId, "presentId");
        Extension("VK_KHR_present_wait");
        profile.Attach(wait);
        profile.Need(wait.presentWait, "presentWait");
        Extension("VK_KHR_present_id2");
        profile.Attach(present2);
        profile.Need(present2.presentId2, "presentId2");
        Extension("VK_KHR_present_wait2");
        profile.Attach(wait2);
        profile.Need(wait2.presentWait2, "presentWait2");
        Extension("VK_KHR_swapchain_maintenance1");
        profile.Attach(swap);
        profile.Need(swap.swapchainMaintenance1, "swapchainMaintenance1");
        profile.configureSwapchain = [this](VkInstance instance, VkPhysicalDevice device, VkSwapchainCreateInfoKHR& info) {
            auto query = reinterpret_cast<PFN_vkGetPhysicalDeviceSurfaceCapabilities2KHR>(
                vkGetInstanceProcAddr(instance,"vkGetPhysicalDeviceSurfaceCapabilities2KHR"));
            if (!query) return;
            VkPhysicalDeviceSurfaceInfo2KHR surface{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SURFACE_INFO_2_KHR};
            surface.surface = info.surface;
            VkSurfaceCapabilitiesPresentWait2KHR b{VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_PRESENT_WAIT_2_KHR};
            VkSurfaceCapabilitiesPresentId2KHR a{VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_PRESENT_ID_2_KHR,&b};
            VkSurfaceCapabilities2KHR props{VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_2_KHR,&a};
            version2 = query(device,&surface,&props)==VK_SUCCESS && a.presentId2Supported && b.presentWait2Supported;
            if (version2) info.flags |= VK_SWAPCHAIN_CREATE_PRESENT_ID_2_BIT_KHR | VK_SWAPCHAIN_CREATE_PRESENT_WAIT_2_BIT_KHR;
        };
    }

    VkPhysicalDevicePresentIdFeaturesKHR present{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR};
    VkPhysicalDevicePresentWaitFeaturesKHR wait{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_FEATURES_KHR};
    VkPhysicalDevicePresentId2FeaturesKHR present2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_2_FEATURES_KHR};
    VkPhysicalDevicePresentWait2FeaturesKHR wait2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_WAIT_2_FEATURES_KHR};
    VkPhysicalDeviceSwapchainMaintenance1FeaturesKHR swap{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_KHR};

    bool version2=false;
    uint64_t serial=0;
    VkFence complete;
    VkPresentIdKHR id{VK_STRUCTURE_TYPE_PRESENT_ID_KHR};
    VkPresentId2KHR id2{VK_STRUCTURE_TYPE_PRESENT_ID_2_KHR};
    VkSwapchainPresentFenceInfoKHR fence{VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_FENCE_INFO_KHR};
    VkPipelineLayout layout;
    VkPipeline pipeline;
    bool confirmed=false;

    void Build() override
    {
        VkFenceCreateInfo create{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        MODERN_CHECK(vkCreateFence(m_Device,&create,nullptr,&complete));
        Defer([this]() { vkDestroyFence(m_Device,complete,nullptr); });
        id.swapchainCount=id2.swapchainCount=fence.swapchainCount=1;
        id.pPresentIds=id2.pPresentIds=&serial;
        fence.pFences=&complete;
        layout=Layout();
        pipeline=Graphics(layout,"73_DynamicRendering/Screen.vert","125_PresentWait/Sweep.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        ++serial;
        const bool second=mode==2 && version2;
        fence.pNext=second?static_cast<const void*>(&id2):static_cast<const void*>(&id);
        GetVulkanRHI()->GetSwapChain()->SetPresentInfo(&fence);
        Begin(cmd);
        Draw(cmd,pipeline,layout);
        End(cmd);
    }

    void AfterPresent() override
    {
        const auto chain=GetVulkanRHI()->GetSwapChain()->GetInstanceHandle();
        constexpr uint64_t limit=2000000000ull;
        MODERN_CHECK(vkWaitForFences(m_Device,1,&complete,VK_TRUE,limit));
        MODERN_CHECK(vkResetFences(m_Device,1,&complete));
        const bool second=mode==2 && version2;
        if (second) {
            VkPresentWait2InfoKHR info{VK_STRUCTURE_TYPE_PRESENT_WAIT_2_INFO_KHR};
            info.presentId=serial;
            info.timeout=limit;
            MODERN_CHECK(MODERN_DEVICE(vkWaitForPresent2KHR)(m_Device,chain,&info));
        } else if (mode!=0) {
            MODERN_CHECK(MODERN_DEVICE(vkWaitForPresentKHR)(m_Device,chain,serial,limit));
        }
        stats="ID "+std::to_string(serial)+(mode==0?" / fence":second?" / wait 2":version2?" / wait 1":" / wait 1 only");
        confirmed=true;
    }
    bool CheckResult() override { return confirmed && serial==frame+1; }
};

MODERN_DEMO(PresentWait)
