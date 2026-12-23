#include "../common/modern/Lab.h"

using namespace modern;

// 长向量的八个分量属于一个调用。对照着色器内的广播构造、融合乘加和分量归约。
class LongVectorsDemo final : public Lab
{
public:
    explicit LongVectorsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "119  /  Long Vectors", "Long vectors / replicated composites / FMA",
              "Octaves\0Weights\0Energy\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_shader_long_vector");
        deviceExtensions.push_back("VK_EXT_shader_replicated_composites");
        deviceExtensions.push_back("VK_KHR_shader_fma");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceShaderLongVectorFeaturesEXT supportedVec = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_LONG_VECTOR_FEATURES_EXT};
        VkPhysicalDeviceShaderReplicatedCompositesFeaturesEXT supportedRep = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_REPLICATED_COMPOSITES_FEATURES_EXT};
        VkPhysicalDeviceShaderFmaFeaturesKHR supportedFmaCaps = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FMA_FEATURES_KHR};
        supported.pNext = &supportedVec;
        supportedVec.pNext = &supportedRep;
        supportedRep.pNext = &supportedFmaCaps;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVec.longVector)
        {
            return "longVector";
        }
        if (!supportedRep.shaderReplicatedComposites)
        {
            return "shaderReplicatedComposites";
        }
        if (!supportedFmaCaps.shaderFmaFloat32)
        {
            return "shaderFmaFloat32";
        }

        m_Vec.longVector = VK_TRUE;
        m_Rep.shaderReplicatedComposites = VK_TRUE;
        m_FmaCaps.shaderFmaFloat32 = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Vec;
        m_Vec.pNext = &m_Rep;
        m_Rep.pNext = &m_FmaCaps;
        m_FmaCaps.pNext = &m_Vulkan13;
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
        computeInfo.stage.module = Module("119_LongVectors/Main.comp", VK_SHADER_STAGE_COMPUTE_BIT);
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
    VkPhysicalDeviceShaderLongVectorFeaturesEXT m_Vec{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_LONG_VECTOR_FEATURES_EXT};
    VkPhysicalDeviceShaderReplicatedCompositesFeaturesEXT m_Rep{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_REPLICATED_COMPOSITES_FEATURES_EXT};
    VkPhysicalDeviceShaderFmaFeaturesKHR m_FmaCaps{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FMA_FEATURES_KHR};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<LongVectorsDemo>(cmdLine);
}
