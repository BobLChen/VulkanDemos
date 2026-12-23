#include "../common/modern/Lab.h"
#include "../common/modern/DeviceMemory.h"

using namespace modern;

// 从令牌的偏移和步幅反推生成缓冲的每条记录。先写推送常量，再执行该条记录指定的计算调度。
class GeneratedCommandsDemo final : public DeviceMemory
{
public:
    explicit GeneratedCommandsDemo(const std::vector<std::string>& cmdLine)
        : DeviceMemory(cmdLine, "113  /  Generated Commands", "VK_EXT_device_generated_commands",
              "Bands\0Diamond\0Cells\0", 3)
    {
        apiVersion = VK_API_VERSION_1_4;
        deviceExtensions.push_back("VK_EXT_device_generated_commands");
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
        VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceDeviceGeneratedCommandsFeaturesEXT supportedGenerate = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_FEATURES_EXT};
        supported.pNext = &supportedVulkan14;
        supportedVulkan14.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedGenerate;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan14.maintenance5)
        {
            return "maintenance5";
        }
        if (!supportedVulkan12.bufferDeviceAddress)
        {
            return "bufferDeviceAddress";
        }
        if (!supportedGenerate.deviceGeneratedCommands)
        {
            return "deviceGeneratedCommands";
        }

        m_Vulkan14.maintenance5 = VK_TRUE;
        m_Vulkan12.bufferDeviceAddress = VK_TRUE;
        m_Generate.deviceGeneratedCommands = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Generate;
        m_Generate.pNext = &m_Vulkan13;
        return nullptr;
    }

    static constexpr uint32 count = 32;

    struct Job
    {
        uint32 stripe;
        VkDispatchIndirectCommand dispatch;
    };

    virtual void Build() override
    {
        auto props = Properties<VkPhysicalDeviceDeviceGeneratedCommandsPropertiesEXT>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_PROPERTIES_EXT);
        if (!(props.supportedIndirectCommandsShaderStages & VK_SHADER_STAGE_COMPUTE_BIT))
        {
            throw std::runtime_error("Compute DGC unavailable");
        }
        m_Stream = AllocateBuffer(count * sizeof(Job),
            VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_2_INDIRECT_BUFFER_BIT, true);
        auto data = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}});
        m_MakeTable = Allocate(data, {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
        VkDescriptorBufferInfo buffer{m_Stream.buffer, 0, m_Stream.size};
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        write.dstSet = m_MakeTable;
        write.pBufferInfo = &buffer;
        vkUpdateDescriptorSets(m_Device, 1, &write, 0, nullptr);
        m_MakeLayout = Layout({data});

        VkComputePipelineCreateInfo producerInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        producerInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        producerInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        producerInfo.stage.module = Module("113_GeneratedCommands/Generate.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        producerInfo.stage.pName = "main";
        producerInfo.layout = m_MakeLayout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &producerInfo, nullptr, &m_Producer));
        Own(m_Producer);

        auto output = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}});
        m_DrawTable = Allocate(output, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}});
        WriteImage(m_DrawTable, 0, m_Canvas);
        m_DrawLayout = Layout({output}, sizeof(Push), VK_SHADER_STAGE_COMPUTE_BIT);

        VkComputePipelineCreateInfo consumerInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        consumerInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        consumerInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        consumerInfo.stage.module = Module("113_GeneratedCommands/Shade.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        consumerInfo.stage.pName = "main";
        consumerInfo.layout = m_DrawLayout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &consumerInfo, nullptr, &m_Consumer));
        Own(m_Consumer);

        VkIndirectCommandsPushConstantTokenEXT stripe{{VK_SHADER_STAGE_COMPUTE_BIT, 16, 4}};
        VkIndirectCommandsLayoutTokenEXT schema[2] = {};
        schema[0].sType = schema[1].sType = VK_STRUCTURE_TYPE_INDIRECT_COMMANDS_LAYOUT_TOKEN_EXT;
        schema[0].type = VK_INDIRECT_COMMANDS_TOKEN_TYPE_PUSH_CONSTANT_EXT;
        schema[0].data.pPushConstant = &stripe;
        schema[1].type = VK_INDIRECT_COMMANDS_TOKEN_TYPE_DISPATCH_EXT;
        schema[1].offset = offsetof(Job, dispatch);
        VkIndirectCommandsLayoutCreateInfoEXT definition{
            VK_STRUCTURE_TYPE_INDIRECT_COMMANDS_LAYOUT_CREATE_INFO_EXT};
        definition.shaderStages = VK_SHADER_STAGE_COMPUTE_BIT;
        definition.pipelineLayout = m_DrawLayout;
        definition.indirectStride = sizeof(Job);
        definition.tokenCount = 2;
        definition.pTokens = schema;
        MODERN_CHECK(MODERN_DEVICE(vkCreateIndirectCommandsLayoutEXT)(m_Device, &definition, nullptr, &m_Tokens));
        Defer(
            [this]()
            {
                MODERN_DEVICE(vkDestroyIndirectCommandsLayoutEXT)(m_Device, m_Tokens, nullptr);
            });

        m_Pass.pipeline = m_Consumer;
        VkGeneratedCommandsMemoryRequirementsInfoEXT requirements{
            VK_STRUCTURE_TYPE_GENERATED_COMMANDS_MEMORY_REQUIREMENTS_INFO_EXT, &m_Pass};
        requirements.indirectCommandsLayout = m_Tokens;
        requirements.maxSequenceCount = count;
        VkMemoryRequirements2 bytes{VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2};
        MODERN_DEVICE(vkGetGeneratedCommandsMemoryRequirementsEXT)(m_Device, &requirements, &bytes);
        m_Commands.pNext = &m_Pass;
        m_Commands.shaderStages = VK_SHADER_STAGE_COMPUTE_BIT;
        m_Commands.indirectCommandsLayout = m_Tokens;
        m_Commands.indirectAddress = m_Stream.address;
        m_Commands.indirectAddressSize = m_Stream.size;
        m_Commands.maxSequenceCount = count;
        auto req = bytes.memoryRequirements;
        if (req.size)
        {
            auto tmp = AllocateBuffer(req.size + req.alignment - 1, VK_BUFFER_USAGE_2_PREPROCESS_BUFFER_BIT_EXT,
                false, req.memoryTypeBits);
            m_Commands.preprocessAddress = (tmp.address + req.alignment - 1) & ~(req.alignment - 1);
            m_Commands.preprocessSize = req.size;
        }
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        auto p = Params();
        p.data[0] = float(m_Extent.width);
        p.data[1] = float(m_Extent.height);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Producer);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_MakeLayout, 0, 1, &m_MakeTable, 0, nullptr);
        vkCmdPushConstants(cmd, m_MakeLayout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDispatch(cmd, 1, 1, 1);
        Barrier(cmd, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT,
            VK_PIPELINE_STAGE_2_COMMAND_PREPROCESS_BIT_EXT | VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT |
                VK_PIPELINE_STAGE_2_HOST_BIT,
            VK_ACCESS_2_COMMAND_PREPROCESS_READ_BIT_EXT | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT |
                VK_ACCESS_2_HOST_READ_BIT);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Consumer);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_DrawLayout, 0, 1, &m_DrawTable, 0, nullptr);
        vkCmdPushConstants(cmd, m_DrawLayout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(p), &p);
        MODERN_DEVICE(vkCmdExecuteGeneratedCommandsEXT)(cmd, VK_FALSE, &m_Commands);
        m_Stats = "32 GPU-generated push + dispatch pairs";
    }

    virtual bool CheckResult() override
    {
        const auto* jobs = static_cast<const Job*>(m_Stream.cpu);
        uint32 seen = 0;
        for (uint32 i = 0; i < count; ++i)
        {
            const auto& job = jobs[i];
            if (job.stripe >= count || !job.dispatch.x || !job.dispatch.y || job.dispatch.z != 1)
            {
                return false;
            }
            seen |= 1u << job.stripe;
        }
        return seen == UINT32_MAX;
    }

private:
    VkPhysicalDeviceDeviceGeneratedCommandsFeaturesEXT m_Generate{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_FEATURES_EXT};
    VkIndirectCommandsLayoutEXT     m_Tokens = VK_NULL_HANDLE;
    VkDescriptorSet                 m_MakeTable = VK_NULL_HANDLE;
    VkDescriptorSet                 m_DrawTable = VK_NULL_HANDLE;
    VkPipelineLayout                m_MakeLayout = VK_NULL_HANDLE;
    VkPipelineLayout                m_DrawLayout = VK_NULL_HANDLE;
    VkPipeline                      m_Producer = VK_NULL_HANDLE;
    VkPipeline                      m_Consumer = VK_NULL_HANDLE;
    Allocation                      m_Stream = {};
    VkGeneratedCommandsPipelineInfoEXT m_Pass{VK_STRUCTURE_TYPE_GENERATED_COMMANDS_PIPELINE_INFO_EXT};
    VkGeneratedCommandsInfoEXT      m_Commands{VK_STRUCTURE_TYPE_GENERATED_COMMANDS_INFO_EXT};
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<GeneratedCommandsDemo>(cmdLine);
}
