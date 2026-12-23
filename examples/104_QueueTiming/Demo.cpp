#include "../common/modern/Lab.h"
#include "../common/modern/Kernel.h"

using namespace modern;

class QueueTiming final : public Kernel
{
public:
    explicit QueueTiming(const std::vector<std::string>& args)
        : Kernel(args, "104  /  Queue Timing", "global priority / calibrated timestamps / protected access",
              "Light\0Medium\0Heavy\0", 3)
    {
        profile.Core14();
        profile.Need(profile.v14.globalPriorityQuery, "globalPriorityQuery");
        profile.Need(profile.v14.pipelineProtectedAccess, "pipelineProtectedAccess");
        Extension("VK_KHR_calibrated_timestamps");
    }


    VkQueryPool pool;
    float period = 0;
    uint32 bits = 0, priorityCount = 0;
    uint64_t deviation = 0, span = 0;
    std::string levels;

    void Build() override
    {
        Output();
        auto queue = m_VulkanDevice->GetGraphicsQueue()->GetFamilyIndex();
        uint32 count = 0;
        auto families = MODERN_INSTANCE(vkGetPhysicalDeviceQueueFamilyProperties2);
        families(gpu, &count, nullptr);
        std::vector<VkQueueFamilyProperties2> props(count, {VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2});
        VkQueueFamilyGlobalPriorityProperties priorities{VK_STRUCTURE_TYPE_QUEUE_FAMILY_GLOBAL_PRIORITY_PROPERTIES};
        props.at(queue).pNext = &priorities;
        families(gpu, &count, props.data());
        bits = props.at(queue).queueFamilyProperties.timestampValidBits;
        if (!bits) throw std::runtime_error("GPU timestamps unavailable");
        priorityCount = priorities.priorityCount;
        for (uint32 i = 0; i < priorityCount; ++i) {
            switch (priorities.priorities[i]) {
                case VK_QUEUE_GLOBAL_PRIORITY_LOW: levels += " Low"; break;
                case VK_QUEUE_GLOBAL_PRIORITY_MEDIUM: levels += " Medium"; break;
                case VK_QUEUE_GLOBAL_PRIORITY_HIGH: levels += " High"; break;
                case VK_QUEUE_GLOBAL_PRIORITY_REALTIME: levels += " Realtime"; break;
                default: break;
            }
        }
        auto domains = MODERN_INSTANCE(vkGetPhysicalDeviceCalibrateableTimeDomainsKHR);
        MODERN_CHECK(domains(gpu, &count, nullptr));
        std::vector<VkTimeDomainKHR> clocks(count);
        MODERN_CHECK(domains(gpu, &count, clocks.data()));
        if (std::find(clocks.begin(), clocks.end(), VK_TIME_DOMAIN_QUERY_PERFORMANCE_COUNTER_KHR) == clocks.end())
            throw std::runtime_error("No QPC clock domain");
        VkPhysicalDeviceProperties device;
        vkGetPhysicalDeviceProperties(gpu, &device);
        period = device.limits.timestampPeriod;
        VkQueryPoolCreateInfo info{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        info.queryType = VK_QUERY_TYPE_TIMESTAMP;
        info.queryCount = 2;
        MODERN_CHECK(vkCreateQueryPool(m_Device, &info, nullptr, &pool));
        Defer([this]() { vkDestroyQueryPool(m_Device, pool, nullptr); });
        pipeline = Compute(layout, "104_QueueTiming/Main.comp", nullptr, VK_PIPELINE_CREATE_NO_PROTECTED_ACCESS_BIT);
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        auto stamp = MODERN_DEVICE(vkCmdWriteTimestamp2);
        vkCmdResetQueryPool(cmd, pool, 0, 2);
        stamp(cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, pool, 0);
        Dispatch(cmd, pipeline, layout, table);
        stamp(cmd, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, pool, 1);
    }

    void AfterPresent() override
    {
        uint64_t ticks[2];
        MODERN_CHECK(vkGetQueryPoolResults(m_Device, pool, 0, 2, sizeof(ticks), ticks, sizeof(uint64_t),
                                          VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT));
        span = (ticks[1] - ticks[0]) & (UINT64_MAX >> (64-bits));
        const VkCalibratedTimestampInfoKHR clock[2] = {
            {VK_STRUCTURE_TYPE_CALIBRATED_TIMESTAMP_INFO_KHR,nullptr,VK_TIME_DOMAIN_DEVICE_KHR},
            {VK_STRUCTURE_TYPE_CALIBRATED_TIMESTAMP_INFO_KHR,nullptr,VK_TIME_DOMAIN_QUERY_PERFORMANCE_COUNTER_KHR}};
        MODERN_CHECK(MODERN_DEVICE(vkGetCalibratedTimestampsKHR)(m_Device, 2, clock, ticks, &deviation));
        stats = "GPU " + std::to_string(uint64_t(span*period/1000.)) + " us / deviation " +
            std::to_string(deviation) + " ns";
    }

    void Options() override { ImGui::Text("Queue%s", levels.c_str()); }
    bool CheckResult() override { return priorityCount && span; }
};

MODERN_DEMO(QueueTiming)
