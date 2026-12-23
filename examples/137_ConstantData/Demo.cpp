#include "../common/modern/Lab.h"

using namespace modern;

// Palette.comp.spvasm 按地址读取常量并写入色表。
// 同步之后，第二条计算管线取色，CPU 另行核对整数值。
class ConstantDataDemo final : public Lab
{
public:
    explicit ConstantDataDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "137  /  Constant Data", "ConstantDataKHR / RawAccessChainNV / forward references",
              "Stripes\0Tiles\0Waves\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_shader_constant_data");
        deviceExtensions.push_back("VK_KHR_shader_relaxed_extended_instruction");
        deviceExtensions.push_back("VK_NV_raw_access_chains");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceShaderConstantDataFeaturesKHR supportedConstants = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CONSTANT_DATA_FEATURES_KHR};
        VkPhysicalDeviceShaderRelaxedExtendedInstructionFeaturesKHR supportedRefs = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_RELAXED_EXTENDED_INSTRUCTION_FEATURES_KHR};
        VkPhysicalDeviceRawAccessChainsFeaturesNV supportedRaw = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAW_ACCESS_CHAINS_FEATURES_NV};
        supported.pNext = &supportedConstants;
        supportedConstants.pNext = &supportedRefs;
        supportedRefs.pNext = &supportedRaw;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedConstants.shaderConstantData)
        {
            return "shaderConstantData";
        }
        if (!supportedRefs.shaderRelaxedExtendedInstruction)
        {
            return "shaderRelaxedExtendedInstruction";
        }
        if (!supportedRaw.shaderRawAccessChains)
        {
            return "shaderRawAccessChains";
        }

        m_Constants.shaderConstantData = VK_TRUE;
        m_Refs.shaderRelaxedExtendedInstruction = VK_TRUE;
        m_Raw.shaderRawAccessChains = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Constants;
        m_Constants.pNext = &m_Refs;
        m_Refs.pNext = &m_Raw;
        m_Raw.pNext = &m_Vulkan13;
        return nullptr;
    }

    struct Data
    {
        uint32 colors[8];
    };

    virtual void Build() override
    {

        m_Storage = NewBuffer(sizeof(Data), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        MODERN_CHECK(m_Storage->Map());
        m_Data = static_cast<Data*>(m_Storage->mapped);
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT},
            {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT}});
        m_Table = Allocate(set, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
        WriteImage(m_Table, 0, m_Canvas);
        WriteBuffer(m_Table, 1, m_Storage);
        m_Layout = Layout({set});

        VkComputePipelineCreateInfo calculateInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        calculateInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        calculateInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        calculateInfo.stage.module = Module("137_ConstantData/Palette.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        calculateInfo.stage.pName = "main";
        calculateInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &calculateInfo, nullptr, &m_Calculate));
        Own(m_Calculate);

        VkComputePipelineCreateInfo displayInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        displayInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        displayInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        displayInfo.stage.module = Module("137_ConstantData/Main.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        displayInfo.stage.pName = "main";
        displayInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &displayInfo, nullptr, &m_Display));
        Own(m_Display);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Calculate);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push calculateParams = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(calculateParams), &calculateParams);
        vkCmdDispatch(cmd, 1, 1, 1);

        Barrier(cmd, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT,
            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
            VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_HOST_READ_BIT);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Display);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push displayParams = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(displayParams), &displayParams);
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
    }

    virtual bool CheckResult() override
    {
        const uint32 expected[] = {0x163252, 0x225479, 0x1898a7, 0x4bd6bc, 0xf2df89, 0xfc9a54, 0xdc4774, 0x7347ad};
        for (int i = 0; i < 8; ++i)
        {
            if (m_Data->colors[i] != expected[i])
            {
                return false;
            }
        }
        return true;
    }

private:
    VkPhysicalDeviceShaderConstantDataFeaturesKHR m_Constants{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CONSTANT_DATA_FEATURES_KHR};
    VkPhysicalDeviceShaderRelaxedExtendedInstructionFeaturesKHR m_Refs{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_RELAXED_EXTENDED_INSTRUCTION_FEATURES_KHR};
    VkPhysicalDeviceRawAccessChainsFeaturesNV m_Raw{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAW_ACCESS_CHAINS_FEATURES_NV};
    Data*                           m_Data = nullptr;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Calculate = VK_NULL_HANDLE;
    VkPipeline                      m_Display = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    Buffer*                         m_Storage = nullptr;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<ConstantDataDemo>(cmdLine);
}
