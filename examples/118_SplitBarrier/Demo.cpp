#include "../common/modern/Lab.h"

using namespace modern;

// 沿 Main.comp 找到到达和等待两处指令。
// 二者之间的工作必须能够独立执行，合并时再读取共享数据。
class SplitBarrierDemo final : public Lab
{
public:
    explicit SplitBarrierDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "118  /  Split Barrier", "Split barrier / partitioned subgroup",
              "Input\0Transpose\0Partition mean\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_shader_split_barrier");
        deviceExtensions.push_back("VK_EXT_shader_subgroup_partitioned");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceShaderSplitBarrierFeaturesEXT supportedSplit = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SPLIT_BARRIER_FEATURES_EXT};
        VkPhysicalDeviceShaderSubgroupPartitionedFeaturesEXT supportedPart = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_PARTITIONED_FEATURES_EXT};
        supported.pNext = &supportedSplit;
        supportedSplit.pNext = &supportedPart;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedSplit.shaderSplitBarrier)
        {
            return "shaderSplitBarrier";
        }
        if (!supportedPart.shaderSubgroupPartitioned)
        {
            return "shaderSubgroupPartitioned";
        }

        m_Split.shaderSplitBarrier = VK_TRUE;
        m_Part.shaderSubgroupPartitioned = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Split;
        m_Split.pNext = &m_Part;
        m_Part.pNext = &m_Vulkan13;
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

        VkComputePipelineCreateInfo computeInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        computeInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        computeInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        computeInfo.stage.module = Module("118_SplitBarrier/Main.comp", VK_SHADER_STAGE_COMPUTE_BIT);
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
    }

private:
    VkPhysicalDeviceShaderSplitBarrierFeaturesEXT m_Split{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SPLIT_BARRIER_FEATURES_EXT};
    VkPhysicalDeviceShaderSubgroupPartitionedFeaturesEXT m_Part{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_PARTITIONED_FEATURES_EXT};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<SplitBarrierDemo>(cmdLine);
}
