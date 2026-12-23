#include "../common/modern/Lab.h"

using namespace modern;

// 用两个时间戳夹住一次调度。先按有效位数处理回绕，
// 再用 timestampPeriod 将计数差换成时间。
class QueueTimingDemo final : public Lab
{
public:
    explicit QueueTimingDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "104  /  Queue Timing", "global priority / calibrated timestamps / protected access",
              "Light\0Medium\0Heavy\0", 3)
    {
        apiVersion = VK_API_VERSION_1_4;
        deviceExtensions.push_back("VK_KHR_calibrated_timestamps");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan14Features supportedVulkan14 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES};
        supported.pNext = &supportedVulkan14;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan14.globalPriorityQuery)
        {
            return "globalPriorityQuery";
        }
        if (!supportedVulkan14.pipelineProtectedAccess)
        {
            return "pipelineProtectedAccess";
        }

        m_Vulkan14.globalPriorityQuery = VK_TRUE;
        m_Vulkan14.pipelineProtectedAccess = VK_TRUE;
        return nullptr;
    }

    virtual void Build() override
    {
        // The storage image at binding 0 is the image written by the compute shader.
        const VkDescriptorSetLayoutBinding output = {0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1,
            VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
        VkDescriptorSetLayout binding = SetLayout({output});
        m_Table = Allocate(binding, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}});
        WriteImage(m_Table, 0, m_Canvas, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_IMAGE_LAYOUT_GENERAL);
        m_Layout = Layout({binding});

        auto queue = m_VulkanDevice->GetGraphicsQueue()->GetFamilyIndex();
        uint32 count = 0;
        auto families = MODERN_INSTANCE(vkGetPhysicalDeviceQueueFamilyProperties2);
        families(m_Gpu, &count, nullptr);
        std::vector<VkQueueFamilyProperties2> props(count, {VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2});
        VkQueueFamilyGlobalPriorityProperties priorities{VK_STRUCTURE_TYPE_QUEUE_FAMILY_GLOBAL_PRIORITY_PROPERTIES};
        props.at(queue).pNext = &priorities;
        families(m_Gpu, &count, props.data());
        m_Bits = props.at(queue).queueFamilyProperties.timestampValidBits;
        if (!m_Bits)
        {
            throw std::runtime_error("GPU timestamps unavailable");
        }
        m_PriorityCount = priorities.priorityCount;
        for (uint32 i = 0; i < m_PriorityCount; ++i)
        {
            switch (priorities.priorities[i])
            {
                case VK_QUEUE_GLOBAL_PRIORITY_LOW:
                    m_Levels += " Low";
                    break;
                case VK_QUEUE_GLOBAL_PRIORITY_MEDIUM:
                    m_Levels += " Medium";
                    break;
                case VK_QUEUE_GLOBAL_PRIORITY_HIGH:
                    m_Levels += " High";
                    break;
                case VK_QUEUE_GLOBAL_PRIORITY_REALTIME:
                    m_Levels += " Realtime";
                    break;
                default:
                    break;
            }
        }
        auto domains = MODERN_INSTANCE(vkGetPhysicalDeviceCalibrateableTimeDomainsKHR);
        MODERN_CHECK(domains(m_Gpu, &count, nullptr));
        std::vector<VkTimeDomainKHR> clocks(count);
        MODERN_CHECK(domains(m_Gpu, &count, clocks.data()));
        if (std::find(clocks.begin(), clocks.end(), VK_TIME_DOMAIN_QUERY_PERFORMANCE_COUNTER_KHR) == clocks.end())
        {
            throw std::runtime_error("No QPC clock domain");
        }
        VkPhysicalDeviceProperties device;
        vkGetPhysicalDeviceProperties(m_Gpu, &device);
        m_Period = device.limits.timestampPeriod;
        VkQueryPoolCreateInfo info{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        info.queryType = VK_QUERY_TYPE_TIMESTAMP;
        info.queryCount = 2;
        MODERN_CHECK(vkCreateQueryPool(m_Device, &info, nullptr, &m_Pool));
        Defer(
            [this]()
            {
                vkDestroyQueryPool(m_Device, m_Pool, nullptr);
            });

        VkComputePipelineCreateInfo computeInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        computeInfo.flags = VK_PIPELINE_CREATE_NO_PROTECTED_ACCESS_BIT;
        computeInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        computeInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        computeInfo.stage.module = Module("104_QueueTiming/Main.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        computeInfo.stage.pName = "main";
        computeInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &computeInfo, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        auto stamp = MODERN_DEVICE(vkCmdWriteTimestamp2);
        vkCmdResetQueryPool(cmd, m_Pool, 0, 2);
        stamp(cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, m_Pool, 0);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);

        stamp(cmd, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, m_Pool, 1);
    }

    virtual void AfterPresent() override
    {
        uint64_t ticks[2];
        MODERN_CHECK(vkGetQueryPoolResults(m_Device, m_Pool, 0, 2, sizeof(ticks), ticks, sizeof(uint64_t),
            VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT));
        m_Span = (ticks[1] - ticks[0]) & (UINT64_MAX >> (64 - m_Bits));
        const VkCalibratedTimestampInfoKHR clock[2] = {
            {VK_STRUCTURE_TYPE_CALIBRATED_TIMESTAMP_INFO_KHR, nullptr, VK_TIME_DOMAIN_DEVICE_KHR},
            {VK_STRUCTURE_TYPE_CALIBRATED_TIMESTAMP_INFO_KHR, nullptr,
                VK_TIME_DOMAIN_QUERY_PERFORMANCE_COUNTER_KHR}};
        MODERN_CHECK(MODERN_DEVICE(vkGetCalibratedTimestampsKHR)(m_Device, 2, clock, ticks, &m_Deviation));
        m_Stats = "GPU " + std::to_string(uint64_t(m_Span * m_Period / 1000.)) + " us / deviation " +
                  std::to_string(m_Deviation) + " ns";
    }

    virtual void Options() override
    {
        ImGui::Text("Queue%s", m_Levels.c_str());
    }

    virtual bool CheckResult() override
    {
        return m_PriorityCount && m_Span;
    }

private:
    VkQueryPool                     m_Pool = VK_NULL_HANDLE;
    float                           m_Period = 0;
    uint32                          m_Bits = 0;
    uint32                          m_PriorityCount = 0;
    uint64_t                        m_Deviation = 0;
    uint64_t                        m_Span = 0;
    std::string                     m_Levels;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<QueueTimingDemo>(cmdLine);
}
