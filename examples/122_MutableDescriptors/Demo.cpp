#include "../common/modern/Lab.h"

using namespace modern;

// 绑定 1 的可选类型同时写入布局和池。用匹配的着色器访问当前类型，切换时只更新这一项。
class MutableDescriptorsDemo final : public Lab
{
public:
    explicit MutableDescriptorsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "122  /  Mutable Descriptors", "Mutable descriptor type / 64-bit indexing",
              "UBO\0SSBO\0Remap\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_mutable_descriptor_type");
        deviceExtensions.push_back("VK_EXT_shader_64bit_indexing");
        deviceExtensions.push_back("VK_EXT_shader_uniform_buffer_unsized_array");
        deviceExtensions.push_back("VK_NV_descriptor_pool_overallocation");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceMutableDescriptorTypeFeaturesEXT supportedMut = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MUTABLE_DESCRIPTOR_TYPE_FEATURES_EXT};
        VkPhysicalDeviceShader64BitIndexingFeaturesEXT supportedWide = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_64_BIT_INDEXING_FEATURES_EXT};
        VkPhysicalDeviceShaderUniformBufferUnsizedArrayFeaturesEXT supportedArr = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_UNIFORM_BUFFER_UNSIZED_ARRAY_FEATURES_EXT};
        VkPhysicalDeviceDescriptorPoolOverallocationFeaturesNV supportedOver = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_POOL_OVERALLOCATION_FEATURES_NV};
        supported.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedMut;
        supportedMut.pNext = &supportedWide;
        supportedWide.pNext = &supportedArr;
        supportedArr.pNext = &supportedOver;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan12.runtimeDescriptorArray)
        {
            return "runtimeDescriptorArray";
        }
        if (!supported.features.shaderInt64)
        {
            return "shaderInt64";
        }
        if (!supportedMut.mutableDescriptorType)
        {
            return "mutableDescriptorType";
        }
        if (!supportedWide.shader64BitIndexing)
        {
            return "shader64BitIndexing";
        }
        if (!supportedArr.shaderUniformBufferUnsizedArray)
        {
            return "shaderUniformBufferUnsizedArray";
        }
        if (!supportedOver.descriptorPoolOverallocation)
        {
            return "descriptorPoolOverallocation";
        }

        m_Vulkan12.runtimeDescriptorArray = VK_TRUE;
        m_DeviceFeatures.features.shaderInt64 = VK_TRUE;
        m_Mut.mutableDescriptorType = VK_TRUE;
        m_Wide.shader64BitIndexing = VK_TRUE;
        m_Arr.shaderUniformBufferUnsizedArray = VK_TRUE;
        m_Over.descriptorPoolOverallocation = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Mut;
        m_Mut.pNext = &m_Wide;
        m_Wide.pNext = &m_Arr;
        m_Arr.pNext = &m_Over;
        m_Over.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        const VkDescriptorType types[] = {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER};
        const VkMutableDescriptorTypeListEXT choices[2] = {{0, nullptr}, {2, types}};
        VkMutableDescriptorTypeCreateInfoEXT mutableTypes{
            VK_STRUCTURE_TYPE_MUTABLE_DESCRIPTOR_TYPE_CREATE_INFO_EXT};
        mutableTypes.mutableDescriptorTypeListCount = 2;
        mutableTypes.pMutableDescriptorTypeLists = choices;
        const VkDescriptorSetLayoutBinding descriptorBindings[] = {
            {0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
            {1, VK_DESCRIPTOR_TYPE_MUTABLE_EXT, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
        VkDescriptorSetLayoutCreateInfo layoutInfo = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        layoutInfo.pNext = &mutableTypes;
        layoutInfo.bindingCount = 2;
        layoutInfo.pBindings = descriptorBindings;
        VkDescriptorSetLayout binding = VK_NULL_HANDLE;
        MODERN_CHECK(vkCreateDescriptorSetLayout(m_Device, &layoutInfo, nullptr, &binding));
        Defer(
            [this, binding]()
            {
                vkDestroyDescriptorSetLayout(m_Device, binding, nullptr);
            });

        const VkDescriptorPoolSize sizes[] = {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2},
            {VK_DESCRIPTOR_TYPE_MUTABLE_EXT, 2}};
        VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, &mutableTypes};
        poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_ALLOW_OVERALLOCATION_SETS_BIT_NV;
        poolInfo.maxSets = 1;
        poolInfo.poolSizeCount = 2;
        poolInfo.pPoolSizes = sizes;
        VkDescriptorPool pool;
        MODERN_CHECK(vkCreateDescriptorPool(m_Device, &poolInfo, nullptr, &pool));
        Defer(
            [this, pool]()
            {
                vkDestroyDescriptorPool(m_Device, pool, nullptr);
            });
        VkDescriptorSetAllocateInfo allocate{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        allocate.descriptorPool = pool;
        allocate.descriptorSetCount = 1;
        allocate.pSetLayouts = &binding;
        for (int j = 0; j < 2; ++j)
        {
            auto status = vkAllocateDescriptorSets(m_Device, &allocate, &m_Sets[j]);
            if (j && status == VK_ERROR_OUT_OF_POOL_MEMORY)
            {
                m_Extra = false;
                VkDescriptorPool fallback;
                MODERN_CHECK(vkCreateDescriptorPool(m_Device, &poolInfo, nullptr, &fallback));
                Defer(
                    [this, fallback]()
                    {
                        vkDestroyDescriptorPool(m_Device, fallback, nullptr);
                    });
                allocate.descriptorPool = fallback;
                status = vkAllocateDescriptorSets(m_Device, &allocate, &m_Sets[j]);
            }
            MODERN_CHECK(status);
            float values[64][4] = {};
            for (int i = 0; i < 64; ++i)
            {
                const float t = float(i) / 63.f;
                values[i][0] = j ? .11f : .3f + .68f * t;
                values[i][1] = .25f + .65f * t;
                values[i][2] = j ? 1.f - .53f * t : .33f;
                values[i][3] = 1.f;
            }
            m_Colors[j] = NewBuffer(sizeof(values),
                VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, values);
            WriteImage(m_Sets[j], 0, m_Canvas);
            WriteBuffer(m_Sets[j], 1, m_Colors[j], types[j]);
        }
        m_Layout = Layout({binding});

        VkComputePipelineCreateInfo uniformInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        uniformInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        uniformInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        uniformInfo.stage.module = Module("122_MutableDescriptors/Uniform.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        uniformInfo.stage.pName = "main";
        uniformInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &uniformInfo, nullptr, &m_Uniform));
        Own(m_Uniform);

        VkComputePipelineCreateInfo storageInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        storageInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        storageInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        storageInfo.stage.module = Module("122_MutableDescriptors/Storage.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        storageInfo.stage.pName = "main";
        storageInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &storageInfo, nullptr, &m_Storage));
        Own(m_Storage);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        if (m_Mode != 1)
        {
            WriteBuffer(m_Sets[0], 1, m_Colors[0],
                m_Mode == 0 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
        }

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Mode == 0 ? m_Uniform : m_Storage);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Sets[m_Mode == 1], 0,
            nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);

        m_Stats = m_Mode == 0 ? "Set 0 / uniform" : m_Mode == 1 ? "Set 1 / storage" : "Set 0 / storage";
        m_Stats += m_Extra ? " / extra set" : " / second pool";
    }

private:
    VkPhysicalDeviceMutableDescriptorTypeFeaturesEXT m_Mut{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MUTABLE_DESCRIPTOR_TYPE_FEATURES_EXT};
    VkPhysicalDeviceShader64BitIndexingFeaturesEXT m_Wide{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_64_BIT_INDEXING_FEATURES_EXT};
    VkPhysicalDeviceShaderUniformBufferUnsizedArrayFeaturesEXT m_Arr{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_UNIFORM_BUFFER_UNSIZED_ARRAY_FEATURES_EXT};
    VkPhysicalDeviceDescriptorPoolOverallocationFeaturesNV m_Over{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_POOL_OVERALLOCATION_FEATURES_NV};
    VkDescriptorSet                 m_Sets[2] = {};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Uniform = VK_NULL_HANDLE;
    VkPipeline                      m_Storage = VK_NULL_HANDLE;
    Buffer*                         m_Colors[2] = {};
    bool                            m_Extra = true;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<MutableDescriptorsDemo>(cmdLine);
}
