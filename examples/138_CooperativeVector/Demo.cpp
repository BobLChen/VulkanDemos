#include "../common/modern/Lab.h"

using namespace modern;

// 先查询向量乘法支持的输入和输出类型。用选择矩阵生成可预测的列，再对照读回结果与柱高。
class CooperativeVectorDemo final : public Lab
{
public:
    explicit CooperativeVectorDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "138  /  Cooperative Vector", "NV_cooperative_vector / FP16",
              "Identity\0Reverse\0Box filter\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_NV_cooperative_vector");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan11Features supportedVulkan11 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
        VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceCooperativeVectorFeaturesNV supportedVectorFeature = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_VECTOR_FEATURES_NV};
        supported.pNext = &supportedVulkan11;
        supportedVulkan11.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedVectorFeature;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan11.storageBuffer16BitAccess)
        {
            return "storageBuffer16BitAccess";
        }
        if (!supportedVulkan12.shaderFloat16)
        {
            return "shaderFloat16";
        }
        if (!supportedVulkan12.vulkanMemoryModel)
        {
            return "vulkanMemoryModel";
        }
        if (!supportedVectorFeature.cooperativeVector)
        {
            return "cooperativeVector";
        }

        m_Vulkan11.storageBuffer16BitAccess = VK_TRUE;
        m_Vulkan12.shaderFloat16 = VK_TRUE;
        m_Vulkan12.vulkanMemoryModel = VK_TRUE;
        m_VectorFeature.cooperativeVector = VK_TRUE;

        m_DeviceFeatures.pNext = &m_VectorFeature;
        m_VectorFeature.pNext = &m_Vulkan13;
        return nullptr;
    }

    struct Data
    {
        uint16 weights[256];
        float bins[16];
    };

    virtual void Build() override
    {
        auto query = MODERN_INSTANCE(vkGetPhysicalDeviceCooperativeVectorPropertiesNV);
        uint32 count = 0;
        MODERN_CHECK(query(m_Gpu, &count, nullptr));
        std::vector<VkCooperativeVectorPropertiesNV> types(count,
            {VK_STRUCTURE_TYPE_COOPERATIVE_VECTOR_PROPERTIES_NV});
        MODERN_CHECK(query(m_Gpu, &count, types.data()));
        bool supported = false;
        for (const auto& type : types)
        {
            if (type.inputType == VK_COMPONENT_TYPE_FLOAT16_KHR &&
                type.inputInterpretation == VK_COMPONENT_TYPE_FLOAT16_KHR &&
                type.matrixInterpretation == VK_COMPONENT_TYPE_FLOAT16_KHR &&
                type.resultType == VK_COMPONENT_TYPE_FLOAT16_KHR)
            {
                supported = true;
            }
        }
        if (!supported)
        {
            throw std::runtime_error("FP16 cooperative vector path unavailable");
        }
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
        calculateInfo.stage.module = Module("138_CooperativeVector/Weights.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        calculateInfo.stage.pName = "main";
        calculateInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &calculateInfo, nullptr, &m_Calculate));
        Own(m_Calculate);

        VkComputePipelineCreateInfo displayInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        displayInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        displayInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        displayInfo.stage.module = Module("138_CooperativeVector/Main.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        displayInfo.stage.pName = "main";
        displayInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &displayInfo, nullptr, &m_Display));
        Own(m_Display);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        for (int i = 0; i < 16; ++i)
        {
            for (int j = 0; j < 16; ++j)
            {
                bool active = m_Mode == 0 ? i == j : m_Mode == 1 ? i + j == 15 : std::abs(i - j) <= 1;
                m_Data->weights[i * 16 + j] = active ? 0x3c00 : 0;
            }
        }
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

    virtual void AfterPresent() override
    {
        int matches = 0;
        for (int i = 0; i < 16; ++i)
        {
            int expected = 0;
            for (int j = 0; j < 16; ++j)
            {
                if (m_Data->weights[16 * i + j])
                {
                    expected += 1 + (7 * j) % 16;
                }
            }
            matches += (m_Data->bins[i] == float(expected));
        }
        if (matches != 16)
        {
            throw std::runtime_error("Cooperative vector reference mismatch");
        }
        m_Stats = "FP16 matrix x vector / 16 of 16 match";
    }

private:
    VkPhysicalDeviceCooperativeVectorFeaturesNV m_VectorFeature{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_VECTOR_FEATURES_NV};
    Data*                           m_Data = nullptr;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Calculate = VK_NULL_HANDLE;
    VkPipeline                      m_Display = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    Buffer*                         m_Storage = nullptr;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<CooperativeVectorDemo>(cmdLine);
}
