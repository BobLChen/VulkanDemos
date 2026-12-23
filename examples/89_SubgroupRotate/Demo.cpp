#include "../common/modern/Lab.h"

using namespace modern;

// 沿着 X 方向数 64 个调用，再按实际子组宽度分段。
// 比较整组轮换和只在 8 个通道内轮换的结果。
class SubgroupRotateDemo final : public Lab
{
public:
    explicit SubgroupRotateDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "89  /  Subgroup Rotate", "Vulkan 1.4 / shaderSubgroupRotate",
              "Lane ID\0Rotate\0Clusters of 8\0", 3)
    {
        apiVersion = VK_API_VERSION_1_4;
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
        supported.pNext = &supportedVulkan14;
        supportedVulkan14.pNext = &supportedVulkan13;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan14.shaderSubgroupRotate)
        {
            return "shaderSubgroupRotate";
        }
        if (!supportedVulkan14.shaderSubgroupRotateClustered)
        {
            return "shaderSubgroupRotateClustered";
        }
        if (!supportedVulkan13.subgroupSizeControl)
        {
            return "subgroupSizeControl";
        }
        if (!supportedVulkan13.computeFullSubgroups)
        {
            return "computeFullSubgroups";
        }

        m_Vulkan14.shaderSubgroupRotate = VK_TRUE;
        m_Vulkan14.shaderSubgroupRotateClustered = VK_TRUE;
        m_Vulkan13.subgroupSizeControl = VK_TRUE;
        m_Vulkan13.computeFullSubgroups = VK_TRUE;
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

        auto props =
            Properties<VkPhysicalDeviceVulkan13Properties>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_PROPERTIES);
        uint32 size = props.minSubgroupSize;
        if (size < 8 || size > 64 || !(props.requiredSubgroupSizeStages & VK_SHADER_STAGE_COMPUTE_BIT))
        {
            throw std::runtime_error("Requires 8..64 compute lanes");
        }
        VkPipelineShaderStageRequiredSubgroupSizeCreateInfo group{
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_REQUIRED_SUBGROUP_SIZE_CREATE_INFO};
        group.requiredSubgroupSize = size;

        VkComputePipelineCreateInfo computeInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        computeInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        computeInfo.stage.pNext = &group;
        computeInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        computeInfo.stage.module = Module("89_SubgroupRotate/Main.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        computeInfo.stage.pName = "main";
        computeInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &computeInfo, nullptr, &m_Pipeline));
        Own(m_Pipeline);

        m_Stats = "Required subgroup size " + std::to_string(size);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDispatch(cmd, (m_Extent.width + 63) / 64, m_Extent.height, 1);
    }

private:
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<SubgroupRotateDemo>(cmdLine);
}
