#include "../common/modern/Lab.h"
#include "../common/modern/Kernel.h"

using namespace modern;

class PipelineBinary final : public Kernel
{
public:
    explicit PipelineBinary(const std::vector<std::string>& args)
        : Kernel(args, "95  /  Pipeline Binary", "VK_KHR_pipeline_binary / shader module identifier",
              "Source\0Imported\0Identifier lookup\0", 3)
    {
        profile.Core14();
        profile.Need(profile.v14.maintenance5, "maintenance5");
        profile.Need(profile.v13.pipelineCreationCacheControl, "pipelineCreationCacheControl");
        Extension("VK_KHR_pipeline_binary");
        profile.Attach(binary);
        profile.Need(binary.pipelineBinaries, "pipelineBinaries");
        Extension("VK_EXT_shader_module_identifier");
        profile.Attach(identifier);
        profile.Need(identifier.shaderModuleIdentifier, "shaderModuleIdentifier");
    }

    VkPhysicalDevicePipelineBinaryFeaturesKHR binary{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_BINARY_FEATURES_KHR};
    VkPhysicalDeviceShaderModuleIdentifierFeaturesEXT identifier{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MODULE_IDENTIFIER_FEATURES_EXT};

    VkPipeline source, imported, lookup;
    size_t size = 0;

    void Build() override
    {
        Output();
        auto module = Module("95_PipelineBinary/Main.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        VkPipelineCreateFlags2CreateInfo capture{VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO};
        capture.flags = VK_PIPELINE_CREATE_2_CAPTURE_DATA_BIT_KHR;
        VkComputePipelineCreateInfo info{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, &capture};
        info.layout = layout;
        info.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        info.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        info.stage.module = module;
        info.stage.pName = "main";
        MODERN_CHECK(vkCreateComputePipelines(m_Device, VK_NULL_HANDLE, 1, &info, nullptr, &source));
        Own(source);
        auto load = MODERN_DEVICE(vkCreatePipelineBinariesKHR);
        VkPipelineBinaryCreateInfoKHR from{VK_STRUCTURE_TYPE_PIPELINE_BINARY_CREATE_INFO_KHR};
        from.pipeline = source;
        VkPipelineBinaryHandlesInfoKHR handles{VK_STRUCTURE_TYPE_PIPELINE_BINARY_HANDLES_INFO_KHR};
        MODERN_CHECK(load(m_Device, &from, nullptr, &handles));
        const uint32 n = handles.pipelineBinaryCount;
        if (!n) throw std::runtime_error("Empty pipeline binary");
        std::vector<VkPipelineBinaryKHR> objects(n);
        auto create = [&]() {
            handles.pPipelineBinaries = objects.data();
            auto status = load(m_Device, &from, nullptr, &handles);
            for (auto obj : objects) if (obj)
                Defer([this, obj]() { MODERN_DEVICE(vkDestroyPipelineBinaryKHR)(m_Device, obj, nullptr); });
            MODERN_CHECK(status);
        };
        create();
        auto read = MODERN_DEVICE(vkGetPipelineBinaryDataKHR);
        std::vector<VkPipelineBinaryKeyKHR> keys(n, {VK_STRUCTURE_TYPE_PIPELINE_BINARY_KEY_KHR});
        std::vector<VkPipelineBinaryDataKHR> blobs(n);
        std::vector<std::vector<uint8>> storage(n);
        for (uint32 i = 0; i < n; ++i) {
            VkPipelineBinaryDataInfoKHR query{VK_STRUCTURE_TYPE_PIPELINE_BINARY_DATA_INFO_KHR};
            query.pipelineBinary = objects[i];
            auto& blob = blobs[i];
            MODERN_CHECK(read(m_Device, &query, &keys[i], &blob.dataSize, nullptr));
            storage[i].resize(blob.dataSize);
            blob.pData = storage[i].data();
            MODERN_CHECK(read(m_Device, &query, &keys[i], &blob.dataSize, blob.pData));
            size += blob.dataSize;
            objects[i] = VK_NULL_HANDLE;
        }
        VkReleaseCapturedPipelineDataInfoKHR release{VK_STRUCTURE_TYPE_RELEASE_CAPTURED_PIPELINE_DATA_INFO_KHR};
        release.pipeline = source;
        MODERN_CHECK(MODERN_DEVICE(vkReleaseCapturedPipelineDataKHR)(m_Device, &release, nullptr));

        VkPipelineBinaryKeysAndDataKHR captured{n,keys.data(),blobs.data()};
        from.pipeline = VK_NULL_HANDLE;
        from.pKeysAndDataInfo = &captured;
        create();
        VkPipelineBinaryInfoKHR replay{VK_STRUCTURE_TYPE_PIPELINE_BINARY_INFO_KHR};
        replay.binaryCount = n;
        replay.pPipelineBinaries = objects.data();
        info.pNext = &replay;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, VK_NULL_HANDLE, 1, &info, nullptr, &imported));
        Own(imported);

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
        auto status = vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &info, nullptr, &lookup);
        if (status == VK_PIPELINE_COMPILE_REQUIRED) lookup = VK_NULL_HANDLE;
        else {
            MODERN_CHECK(status);
            Own(lookup);
        }
    }

    void Record(VkCommandBuffer cmd) override
    {
        pipeline = mode == 0 ? source : (mode == 2 && lookup ? lookup : imported);
        stats = std::to_string(size) + " bytes" + (lookup ? " / ID hit" : " / ID miss, using binary");
        Kernel::Record(cmd);
    }
    bool CheckResult() override { return size && imported && imported != source; }
};

MODERN_DEMO(PipelineBinary)
