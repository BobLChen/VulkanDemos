#include "../common/modern/Lab.h"

using namespace modern;

// 比较正常缓冲与显式空描述符。空绑定的位置、类型和整个访问范围都需要在更新时说明。
class RobustDescriptorsDemo final : public Lab
{
public:
    explicit RobustDescriptorsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "96  /  Robust Descriptors", "pipelineRobustness / VK_KHR_robustness2",
              "Bound\0Null\0Split\0", 3)
    {
        apiVersion = VK_API_VERSION_1_4;
        deviceExtensions.push_back("VK_KHR_robustness2");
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
        VkPhysicalDeviceVulkan13Features supportedVulkan13 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceRobustness2FeaturesKHR supportedRobust = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_KHR};
        supported.pNext = &supportedVulkan14;
        supportedVulkan14.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedRobust;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan14.pipelineRobustness)
        {
            return "pipelineRobustness";
        }
        if (!supportedVulkan13.robustImageAccess)
        {
            return "robustImageAccess";
        }
        if (!supported.features.robustBufferAccess)
        {
            return "robustBufferAccess";
        }
        if (!supportedRobust.robustBufferAccess2)
        {
            return "robustBufferAccess2";
        }
        if (!supportedRobust.robustImageAccess2)
        {
            return "robustImageAccess2";
        }
        if (!supportedRobust.nullDescriptor)
        {
            return "nullDescriptor";
        }

        m_Vulkan14.pipelineRobustness = VK_TRUE;
        m_Vulkan13.robustImageAccess = VK_TRUE;
        m_DeviceFeatures.features.robustBufferAccess = VK_TRUE;
        m_Robust.robustBufferAccess2 = VK_TRUE;
        m_Robust.robustImageAccess2 = VK_TRUE;
        m_Robust.nullDescriptor = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Robust;
        m_Robust.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        auto s = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
            {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
            {2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}});
        m_Table = Allocate(s, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2}});
        WriteImage(m_Table, 0, m_Canvas);
        float spectrum[4] = {.73f, .16f, .38f, 1.f};
        WriteBuffer(m_Table, 1, NewBuffer(sizeof(spectrum), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, spectrum));
        VkDescriptorBufferInfo absent{VK_NULL_HANDLE, 0, VK_WHOLE_SIZE};
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet = m_Table;
        write.dstBinding = 2;
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        write.pBufferInfo = &absent;
        vkUpdateDescriptorSets(m_Device, 1, &write, 0, nullptr);
        m_Layout = Layout({s});
        VkPipelineRobustnessCreateInfo policy{VK_STRUCTURE_TYPE_PIPELINE_ROBUSTNESS_CREATE_INFO};
        policy.storageBuffers = VK_PIPELINE_ROBUSTNESS_BUFFER_BEHAVIOR_ROBUST_BUFFER_ACCESS_2;
        policy.images = VK_PIPELINE_ROBUSTNESS_IMAGE_BEHAVIOR_ROBUST_IMAGE_ACCESS_2;

        VkComputePipelineCreateInfo computeInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        computeInfo.pNext = &policy;
        computeInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        computeInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        computeInfo.stage.module = Module("96_RobustDescriptors/Main.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        computeInfo.stage.pName = "main";
        computeInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &computeInfo, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);

        m_Stats = "Explicit null buffer / zero contribution";
    }

private:
    VkPhysicalDeviceRobustness2FeaturesKHR m_Robust{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_KHR};
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<RobustDescriptorsDemo>(cmdLine);
}
