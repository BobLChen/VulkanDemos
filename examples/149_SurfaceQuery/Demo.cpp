#include "../common/modern/Lab.h"
#include "Vulkan/VulkanSwapChain.h"

using namespace modern;

class SurfaceQuery final : public Lab
{
public:
    explicit SurfaceQuery(const std::vector<std::string>& args)
        : Lab(args, "149  /  Surface Query", "EXT_surface_maintenance1 / present fence",
              "Formats\0Modes\0Queue depth\0", 3)
    {
        instanceExtensions.push_back("VK_KHR_get_surface_capabilities2");
        instanceExtensions.push_back("VK_EXT_surface_maintenance1");
        Extension("VK_EXT_swapchain_maintenance1");
        profile.Attach(swap);
        profile.Need(swap.swapchainMaintenance1, "swapchainMaintenance1");
        profile.configureSwapchain = [this](VkInstance instance,VkPhysicalDevice device,VkSwapchainCreateInfoKHR& info) {
            window=info.surface;
#if !PLATFORM_ANDROID
            auto modes=reinterpret_cast<PFN_vkGetPhysicalDeviceSurfacePresentModesKHR>(
                vkGetInstanceProcAddr(instance,"vkGetPhysicalDeviceSurfacePresentModesKHR"));
            auto query=reinterpret_cast<PFN_vkGetPhysicalDeviceSurfaceCapabilities2KHR>(
                vkGetInstanceProcAddr(instance,"vkGetPhysicalDeviceSurfaceCapabilities2KHR"));
            uint32 count=0;
            if (!modes || !query || modes(device,window,&count,nullptr)!=VK_SUCCESS) return;
            std::vector<VkPresentModeKHR> list(count);
            if (modes(device,window,&count,list.data())!=VK_SUCCESS) return;
            for (auto item:list) {
                if (item!=VK_PRESENT_MODE_FIFO_LATEST_READY_EXT) continue;
                VkSurfacePresentModeEXT modeInfo{VK_STRUCTURE_TYPE_SURFACE_PRESENT_MODE_EXT};
                modeInfo.presentMode=item;
                VkPhysicalDeviceSurfaceInfo2KHR surface{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SURFACE_INFO_2_KHR,&modeInfo};
                surface.surface=window;
                VkSurfaceCapabilities2KHR caps{VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_2_KHR};
                if (query(device,&surface,&caps)!=VK_SUCCESS) continue;
                const auto& limits=caps.surfaceCapabilities;
                if (info.minImageCount>=limits.minImageCount &&
                    (!limits.maxImageCount || info.minImageCount<=limits.maxImageCount)) {
                    info.presentMode=item;
                    selectedLatest=true;
                }
            }
#endif
        };
#if PLATFORM_ANDROID
        instanceExtensions.push_back("VK_GOOGLE_surfaceless_query");
#else
        Extension("VK_EXT_present_mode_fifo_latest_ready");
        profile.Attach(latest);
        profile.Need(latest.presentModeFifoLatestReady,"presentModeFifoLatestReady");
#endif
    }

    VkPhysicalDeviceSwapchainMaintenance1FeaturesEXT swap{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SWAPCHAIN_MAINTENANCE_1_FEATURES_EXT};

#if !PLATFORM_ANDROID
    VkPhysicalDevicePresentModeFifoLatestReadyFeaturesEXT latest{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_MODE_FIFO_LATEST_READY_FEATURES_EXT};
#endif
    VkSurfaceKHR window{};
    VkFence fence;
    VkSwapchainPresentFenceInfoEXT present{VK_STRUCTURE_TYPE_SWAPCHAIN_PRESENT_FENCE_INFO_EXT};
    VkPipelineLayout layout;
    VkPipeline pipeline;
    uint32 formats=0,modes=0,minimum=0,compatible=0;
    uint32 anyFormats=0,anyModes=0;
    bool hasLatest=false,selectedLatest=false;

    void Build() override
    {
        auto list=MODERN_INSTANCE(vkGetPhysicalDeviceSurfaceFormatsKHR);
        auto options=MODERN_INSTANCE(vkGetPhysicalDeviceSurfacePresentModesKHR);
        MODERN_CHECK(list(gpu,window,&formats,nullptr));
        MODERN_CHECK(options(gpu,window,&modes,nullptr));
#if PLATFORM_ANDROID
        MODERN_CHECK(list(gpu,VK_NULL_HANDLE,&anyFormats,nullptr));
        MODERN_CHECK(options(gpu,VK_NULL_HANDLE,&anyModes,nullptr));
#else
        std::vector<VkPresentModeKHR> entries(modes);
        MODERN_CHECK(options(gpu,window,&modes,entries.data()));
        for (auto item:entries) hasLatest|=item==VK_PRESENT_MODE_FIFO_LATEST_READY_EXT;
#endif
        VkSurfacePresentModeEXT query{VK_STRUCTURE_TYPE_SURFACE_PRESENT_MODE_EXT};
        query.presentMode=VK_PRESENT_MODE_FIFO_KHR;
        VkPhysicalDeviceSurfaceInfo2KHR surface{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SURFACE_INFO_2_KHR,&query};
        surface.surface=window;
        VkSurfacePresentModeCompatibilityEXT allowed{VK_STRUCTURE_TYPE_SURFACE_PRESENT_MODE_COMPATIBILITY_EXT};
        VkSurfaceCapabilities2KHR caps{VK_STRUCTURE_TYPE_SURFACE_CAPABILITIES_2_KHR,&allowed};
        MODERN_CHECK(MODERN_INSTANCE(vkGetPhysicalDeviceSurfaceCapabilities2KHR)(gpu,&surface,&caps));
        minimum=caps.surfaceCapabilities.minImageCount;
        compatible=allowed.presentModeCount;
        VkFenceCreateInfo info{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
        MODERN_CHECK(vkCreateFence(m_Device,&info,nullptr,&fence));
        Defer([this]() { vkDestroyFence(m_Device,fence,nullptr); });
        present.swapchainCount=1;
        present.pFences=&fence;
        layout=Layout();
        pipeline=Graphics(layout,"73_DynamicRendering/Screen.vert","149_SurfaceQuery/Bars.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        GetVulkanRHI()->GetSwapChain()->SetPresentInfo(&present);
        const uint32 a=mode==0?formats:mode==1?modes:minimum;
        const uint32 b=mode==0?anyFormats:mode==1?anyModes:compatible;
        stats=mode==2?"FIFO min / compatible ":"Window / surfaceless ";
        stats+=std::to_string(a)+" / "+(b?std::to_string(b):"n/a");
#if !PLATFORM_ANDROID
        if (mode==1) stats+=selectedLatest?" / latest active":hasLatest?" / latest listed":" / no latest";
#endif
        auto p=Params();
        p.data[0]=float(a); p.data[1]=float(b);
        Begin(cmd);
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);
        vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_ALL,0,sizeof(p),&p);
        vkCmdDraw(cmd,3,1,0,0);
        End(cmd);
    }
    void AfterPresent() override
    {
        MODERN_CHECK(vkWaitForFences(m_Device,1,&fence,VK_TRUE,2000000000ull));
        MODERN_CHECK(vkResetFences(m_Device,1,&fence));
    }
    bool CheckResult() override { return formats && modes && minimum && compatible; }
};

MODERN_DEMO(SurfaceQuery)
