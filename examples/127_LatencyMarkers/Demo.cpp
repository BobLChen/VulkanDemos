#include "../common/modern/Lab.h"
#include "Vulkan/VulkanSwapChain.h"

using namespace modern;

class LatencyMarkers final : public Lab
{
public:
    explicit LatencyMarkers(const std::vector<std::string>& args)
        : Lab(args, "127  /  Latency Markers", "VK_NV_low_latency2 / NV_present_metering",
              "Regular\0Low latency\0Meter pair\0", 3)
    {
        profile.Need(profile.v12.timelineSemaphore, "timelineSemaphore");
        Extension("VK_KHR_present_id");
        profile.Attach(idFeature);
        profile.Need(idFeature.presentId, "presentId");
        Extension("VK_NV_low_latency");
        Extension("VK_NV_low_latency2");
        Extension("VK_NV_present_metering");
        profile.Attach(meter);
        profile.Need(meter.presentMetering, "presentMetering");
        profile.configureSwapchain = [this](VkInstance, VkPhysicalDevice, VkSwapchainCreateInfoKHR& info) {
            config.latencyModeEnable=VK_TRUE;
            config.pNext=info.pNext;
            info.pNext=&config;
        };
    }

    VkPhysicalDevicePresentIdFeaturesKHR idFeature{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_ID_FEATURES_KHR};
    VkPhysicalDevicePresentMeteringFeaturesNV meter{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRESENT_METERING_FEATURES_NV};

    VkSwapchainLatencyCreateInfoNV config{VK_STRUCTURE_TYPE_SWAPCHAIN_LATENCY_CREATE_INFO_NV};
    VkSetPresentConfigNV batch{VK_STRUCTURE_TYPE_SET_PRESENT_CONFIG_NV};
    VkPresentIdKHR id{VK_STRUCTURE_TYPE_PRESENT_ID_KHR};
    VkSwapchainKHR swap;
    VkSemaphore wake;
    uint64_t serial=0;
    uint64_t nextBatch=1;
    VkPipelineLayout layout;
    VkPipeline pipeline;
    int previous=-1;

    void Mark(VkLatencyMarkerNV marker)
    {
        VkSetLatencyMarkerInfoNV info{VK_STRUCTURE_TYPE_SET_LATENCY_MARKER_INFO_NV};
        info.presentID=serial;
        info.marker=marker;
        MODERN_DEVICE(vkSetLatencyMarkerNV)(m_Device,swap,&info);
    }

    void Build() override
    {
        swap=GetVulkanRHI()->GetSwapChain()->GetInstanceHandle();
        VkSemaphoreTypeCreateInfo type{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
        type.semaphoreType=VK_SEMAPHORE_TYPE_TIMELINE;
        VkSemaphoreCreateInfo create{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,&type};
        MODERN_CHECK(vkCreateSemaphore(m_Device,&create,nullptr,&wake));
        Defer([this]() { vkDestroySemaphore(m_Device,wake,nullptr); });
        id.swapchainCount=1;
        id.pPresentIds=&serial;
        batch.numFramesPerBatch=2;
        layout=Layout();
        pipeline=Graphics(layout,"73_DynamicRendering/Screen.vert","127_LatencyMarkers/Orbit.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        ++serial;
        if (mode!=previous) {
            VkLatencySleepModeInfoNV set{VK_STRUCTURE_TYPE_LATENCY_SLEEP_MODE_INFO_NV};
            set.lowLatencyMode=mode==1;
            MODERN_CHECK(MODERN_DEVICE(vkSetLatencySleepModeNV)(m_Device,swap,&set));
            previous=mode;
        }
        if (mode==1) {
            VkLatencySleepInfoNV sleep{VK_STRUCTURE_TYPE_LATENCY_SLEEP_INFO_NV};
            sleep.signalSemaphore=wake;
            sleep.value=serial;
            MODERN_CHECK(MODERN_DEVICE(vkLatencySleepNV)(m_Device,swap,&sleep));
            VkSemaphoreWaitInfo wait{VK_STRUCTURE_TYPE_SEMAPHORE_WAIT_INFO};
            wait.semaphoreCount=1;
            wait.pSemaphores=&wake;
            wait.pValues=&serial;
            MODERN_CHECK(MODERN_DEVICE(vkWaitSemaphores)(m_Device,&wait,2000000000ull));
        }
        Mark(VK_LATENCY_MARKER_SIMULATION_START_NV);
        id.pNext=nullptr;
        if (mode==2 && serial>=nextBatch) {
            batch.presentConfigFeedback=0;
            id.pNext=&batch;
            nextBatch=serial+batch.numFramesPerBatch;
        }
        GetVulkanRHI()->GetSwapChain()->SetPresentInfo(&id);
        Mark(VK_LATENCY_MARKER_SIMULATION_END_NV);
        Begin(cmd);
        Draw(cmd,pipeline,layout);
        End(cmd);
        Mark(VK_LATENCY_MARKER_RENDERSUBMIT_START_NV);
    }

    void AfterPresent() override
    {
        Mark(VK_LATENCY_MARKER_RENDERSUBMIT_END_NV);
        VkGetLatencyMarkerInfoNV info{VK_STRUCTURE_TYPE_GET_LATENCY_MARKER_INFO_NV};
        auto timings=MODERN_DEVICE(vkGetLatencyTimingsNV);
        timings(m_Device,swap,&info);
        std::vector<VkLatencyTimingsFrameReportNV> records(info.timingCount,
            {VK_STRUCTURE_TYPE_LATENCY_TIMINGS_FRAME_REPORT_NV});
        if (!records.empty()) {
            info.pTimings=records.data();
            timings(m_Device,swap,&info);
        }
        stats="Frame "+std::to_string(serial)+" / reports "+std::to_string(info.timingCount);
        if (mode==0) {
            VkBool32 legacy=VK_FALSE;
            MODERN_DEVICE(vkGetSleepStatusLegacyNV)(m_Device,&legacy);
            stats+=legacy?" / legacy on":" / legacy off";
        }
        if (mode==2) stats+=" / status "+std::to_string(batch.presentConfigFeedback);
    }
};

MODERN_DEMO(LatencyMarkers)
