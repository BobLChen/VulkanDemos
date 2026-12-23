#include "../common/modern/Lab.h"

using namespace modern;

// 沿捕获、导出、导入跟踪二进制分片。仅凭模块标识符创建时，还要处理需要重新编译的返回值。
class PipelineBinaryDemo final : public Lab
{
public:
    explicit PipelineBinaryDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "95  /  Pipeline Binary", "VK_KHR_pipeline_binary / shader module identifier",
              "Source\0Imported\0Identifier lookup\0", 3)
    {
        apiVersion = VK_API_VERSION_1_4;
        deviceExtensions.push_back("VK_KHR_pipeline_binary");
        deviceExtensions.push_back("VK_EXT_shader_module_identifier");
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
        VkPhysicalDevicePipelineBinaryFeaturesKHR supportedBinary = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_BINARY_FEATURES_KHR};
        VkPhysicalDeviceShaderModuleIdentifierFeaturesEXT supportedIdentifier = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MODULE_IDENTIFIER_FEATURES_EXT};
        supported.pNext = &supportedVulkan14;
        supportedVulkan14.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedBinary;
        supportedBinary.pNext = &supportedIdentifier;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan14.maintenance5)
        {
            return "maintenance5";
        }
        if (!supportedVulkan13.pipelineCreationCacheControl)
        {
            return "pipelineCreationCacheControl";
        }
        if (!supportedBinary.pipelineBinaries)
        {
            return "pipelineBinaries";
        }
        if (!supportedIdentifier.shaderModuleIdentifier)
        {
            return "shaderModuleIdentifier";
        }

        m_Vulkan14.maintenance5 = VK_TRUE;
        m_Vulkan13.pipelineCreationCacheControl = VK_TRUE;
        m_Binary.pipelineBinaries = VK_TRUE;
        m_Identifier.shaderModuleIdentifier = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Binary;
        m_Binary.pNext = &m_Identifier;
        m_Identifier.pNext = &m_Vulkan13;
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

        auto module = Module("95_PipelineBinary/Main.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        VkPipelineCreateFlags2CreateInfo capture{VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO};
        capture.flags = VK_PIPELINE_CREATE_2_CAPTURE_DATA_BIT_KHR;
        VkComputePipelineCreateInfo info{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, &capture};
        info.layout = m_Layout;
        info.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        info.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        info.stage.module = module;
        info.stage.pName = "main";
        MODERN_CHECK(vkCreateComputePipelines(m_Device, VK_NULL_HANDLE, 1, &info, nullptr, &m_Source));
        Own(m_Source);
        auto load = MODERN_DEVICE(vkCreatePipelineBinariesKHR);
        VkPipelineBinaryCreateInfoKHR from{VK_STRUCTURE_TYPE_PIPELINE_BINARY_CREATE_INFO_KHR};
        from.pipeline = m_Source;
        VkPipelineBinaryHandlesInfoKHR handles{VK_STRUCTURE_TYPE_PIPELINE_BINARY_HANDLES_INFO_KHR};
        MODERN_CHECK(load(m_Device, &from, nullptr, &handles));
        const uint32 n = handles.pipelineBinaryCount;
        if (!n)
        {
            throw std::runtime_error("Empty pipeline binary");
        }
        std::vector<VkPipelineBinaryKHR> objects(n);
        auto create = [&]()
        {
            handles.pPipelineBinaries = objects.data();
            auto status = load(m_Device, &from, nullptr, &handles);
            for (auto obj : objects)
            {
                if (obj)
                {
                    Defer(
                        [this, obj]()
                        {
                            MODERN_DEVICE(vkDestroyPipelineBinaryKHR)(m_Device, obj, nullptr);
                        });
                }
            }
            MODERN_CHECK(status);
        };
        create();
        auto read = MODERN_DEVICE(vkGetPipelineBinaryDataKHR);
        std::vector<VkPipelineBinaryKeyKHR> keys(n, {VK_STRUCTURE_TYPE_PIPELINE_BINARY_KEY_KHR});
        std::vector<VkPipelineBinaryDataKHR> blobs(n);
        std::vector<std::vector<uint8>> storage(n);
        for (uint32 i = 0; i < n; ++i)
        {
            VkPipelineBinaryDataInfoKHR query{VK_STRUCTURE_TYPE_PIPELINE_BINARY_DATA_INFO_KHR};
            query.pipelineBinary = objects[i];
            auto& blob = blobs[i];
            MODERN_CHECK(read(m_Device, &query, &keys[i], &blob.dataSize, nullptr));
            storage[i].resize(blob.dataSize);
            blob.pData = storage[i].data();
            MODERN_CHECK(read(m_Device, &query, &keys[i], &blob.dataSize, blob.pData));
            m_Size += blob.dataSize;
            objects[i] = VK_NULL_HANDLE;
        }
        VkReleaseCapturedPipelineDataInfoKHR release{VK_STRUCTURE_TYPE_RELEASE_CAPTURED_PIPELINE_DATA_INFO_KHR};
        release.pipeline = m_Source;
        MODERN_CHECK(MODERN_DEVICE(vkReleaseCapturedPipelineDataKHR)(m_Device, &release, nullptr));

        VkPipelineBinaryKeysAndDataKHR captured{n, keys.data(), blobs.data()};
        from.pipeline = VK_NULL_HANDLE;
        from.pKeysAndDataInfo = &captured;
        create();
        VkPipelineBinaryInfoKHR replay{VK_STRUCTURE_TYPE_PIPELINE_BINARY_INFO_KHR};
        replay.binaryCount = n;
        replay.pPipelineBinaries = objects.data();
        info.pNext = &replay;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, VK_NULL_HANDLE, 1, &info, nullptr, &m_Imported));
        Own(m_Imported);

        VkShaderModuleIdentifierEXT id{VK_STRUCTURE_TYPE_SHADER_MODULE_IDENTIFIER_EXT};
        MODERN_DEVICE(vkGetShaderModuleIdentifierEXT)(m_Device, module, &id);
        VkPipelineShaderStageModuleIdentifierCreateInfoEXT reference{
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_MODULE_IDENTIFIER_CREATE_INFO_EXT};
        reference.identifierSize = id.identifierSize;
        reference.pIdentifier = id.identifier;
        info.pNext = nullptr;
        info.flags = VK_PIPELINE_CREATE_FAIL_ON_PIPELINE_COMPILE_REQUIRED_BIT;
        info.stage.module = VK_NULL_HANDLE;
        info.stage.pNext = &reference;
        auto status = vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &info, nullptr, &m_Lookup);
        if (status == VK_PIPELINE_COMPILE_REQUIRED)
        {
            m_Lookup = VK_NULL_HANDLE;
        }
        else
        {
            MODERN_CHECK(status);
            Own(m_Lookup);
        }
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        m_Pipeline = m_Mode == 0 ? m_Source : (m_Mode == 2 && m_Lookup ? m_Lookup : m_Imported);
        m_Stats = std::to_string(m_Size) + " bytes" + (m_Lookup ? " / ID hit" : " / ID miss, using binary");
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
    }

    virtual bool CheckResult() override
    {
        return m_Size && m_Imported && m_Imported != m_Source;
    }

private:
    VkPhysicalDevicePipelineBinaryFeaturesKHR m_Binary{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_BINARY_FEATURES_KHR};
    VkPhysicalDeviceShaderModuleIdentifierFeaturesEXT m_Identifier{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MODULE_IDENTIFIER_FEATURES_EXT};
    VkPipeline                      m_Source = VK_NULL_HANDLE;
    VkPipeline                      m_Imported = VK_NULL_HANDLE;
    VkPipeline                      m_Lookup = VK_NULL_HANDLE;
    size_t                          m_Size = 0;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<PipelineBinaryDemo>(cmdLine);
}
