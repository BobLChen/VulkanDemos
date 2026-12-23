#include "../common/modern/Lab.h"

using namespace modern;

// 比较 Strict.comp 与 Default.comp。
// 严格模式还需要编译脚本写入浮点执行模式，观察迭代边界的差异。
class FloatControlsDemo final : public Lab
{
public:
    explicit FloatControlsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "99  /  Float Controls", "FloatControls2 / shaderExpectAssume",
              "Strict\0Default\0Iteration bands\0", 3)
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
        supported.pNext = &supportedVulkan14;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan14.shaderFloatControls2)
        {
            return "shaderFloatControls2";
        }
        if (!supportedVulkan14.shaderExpectAssume)
        {
            return "shaderExpectAssume";
        }

        m_Vulkan14.shaderFloatControls2 = VK_TRUE;
        m_Vulkan14.shaderExpectAssume = VK_TRUE;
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

        VkComputePipelineCreateInfo strictInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        strictInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        strictInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        strictInfo.stage.module = Module("99_FloatControls/Strict.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        strictInfo.stage.pName = "main";
        strictInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &strictInfo, nullptr, &m_Strict));
        Own(m_Strict);

        VkComputePipelineCreateInfo standardInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        standardInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        standardInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        standardInfo.stage.module = Module("99_FloatControls/Default.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        standardInfo.stage.pName = "main";
        standardInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &standardInfo, nullptr, &m_Standard));
        Own(m_Standard);

        m_Stats = "FP32 / verified positive iteration limit";
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        m_Pipeline = m_Mode == 1 ? m_Standard : m_Strict;
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
    }

private:
    VkPipeline                      m_Strict = VK_NULL_HANDLE;
    VkPipeline                      m_Standard = VK_NULL_HANDLE;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<FloatControlsDemo>(cmdLine);
}
