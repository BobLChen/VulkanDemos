#include "../common/modern/Lab.h"
#include "../common/modern/DeviceMemory.h"

using namespace modern;

class GeneratedCommands final : public DeviceMemory
{
public:
    explicit GeneratedCommands(const std::vector<std::string>& args)
        : DeviceMemory(args, "113  /  Generated Commands", "VK_EXT_device_generated_commands",
              "Bands\0Diamond\0Cells\0", 3)
    {
        profile.Core14();
        profile.Need(profile.v14.maintenance5, "maintenance5");
        profile.Need(profile.v12.bufferDeviceAddress, "bufferDeviceAddress");
        Extension("VK_EXT_device_generated_commands");
        profile.Attach(generate);
        profile.Need(generate.deviceGeneratedCommands, "deviceGeneratedCommands");
    }

    VkPhysicalDeviceDeviceGeneratedCommandsFeaturesEXT generate{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_FEATURES_EXT};

    static constexpr uint32 count = 32;
    struct Job { uint32 stripe; VkDispatchIndirectCommand dispatch; };
    VkIndirectCommandsLayoutEXT tokens;
    VkDescriptorSet makeTable, drawTable;
    VkPipelineLayout makeLayout, drawLayout;
    VkPipeline producer, consumer;
    Allocation stream;
    VkGeneratedCommandsPipelineInfoEXT pass{VK_STRUCTURE_TYPE_GENERATED_COMMANDS_PIPELINE_INFO_EXT};
    VkGeneratedCommandsInfoEXT commands{VK_STRUCTURE_TYPE_GENERATED_COMMANDS_INFO_EXT};

    void Build() override
    {
        auto props = Properties<VkPhysicalDeviceDeviceGeneratedCommandsPropertiesEXT>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_PROPERTIES_EXT);
        if (!(props.supportedIndirectCommandsShaderStages & VK_SHADER_STAGE_COMPUTE_BIT))
            throw std::runtime_error("Compute DGC unavailable");
        stream = AllocateBuffer(count*sizeof(Job), VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT |
                                VK_BUFFER_USAGE_2_INDIRECT_BUFFER_BIT, true);
        auto data = SetLayout({{0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr}});
        makeTable = Allocate(data, {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1}});
        VkDescriptorBufferInfo buffer{stream.buffer,0,stream.size};
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        write.dstSet = makeTable;
        write.pBufferInfo = &buffer;
        vkUpdateDescriptorSets(m_Device,1,&write,0,nullptr);
        makeLayout = Layout({data});
        producer = Compute(makeLayout,"113_GeneratedCommands/Generate.comp");
        auto output = SetLayout({{0,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr}});
        drawTable = Allocate(output, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1}});
        WriteImage(drawTable,0,canvas);
        drawLayout = Layout({output}, sizeof(Push), VK_SHADER_STAGE_COMPUTE_BIT);
        consumer = Compute(drawLayout,"113_GeneratedCommands/Shade.comp");

        VkIndirectCommandsPushConstantTokenEXT stripe{{VK_SHADER_STAGE_COMPUTE_BIT, 16, 4}};
        VkIndirectCommandsLayoutTokenEXT schema[2] = {};
        schema[0].sType = schema[1].sType = VK_STRUCTURE_TYPE_INDIRECT_COMMANDS_LAYOUT_TOKEN_EXT;
        schema[0].type = VK_INDIRECT_COMMANDS_TOKEN_TYPE_PUSH_CONSTANT_EXT;
        schema[0].data.pPushConstant = &stripe;
        schema[1].type = VK_INDIRECT_COMMANDS_TOKEN_TYPE_DISPATCH_EXT;
        schema[1].offset = offsetof(Job,dispatch);
        VkIndirectCommandsLayoutCreateInfoEXT definition{VK_STRUCTURE_TYPE_INDIRECT_COMMANDS_LAYOUT_CREATE_INFO_EXT};
        definition.shaderStages = VK_SHADER_STAGE_COMPUTE_BIT;
        definition.pipelineLayout = drawLayout;
        definition.indirectStride = sizeof(Job);
        definition.tokenCount = 2;
        definition.pTokens = schema;
        MODERN_CHECK(MODERN_DEVICE(vkCreateIndirectCommandsLayoutEXT)(m_Device,&definition,nullptr,&tokens));
        Defer([this](){ MODERN_DEVICE(vkDestroyIndirectCommandsLayoutEXT)(m_Device,tokens,nullptr); });

        pass.pipeline = consumer;
        VkGeneratedCommandsMemoryRequirementsInfoEXT requirements{
            VK_STRUCTURE_TYPE_GENERATED_COMMANDS_MEMORY_REQUIREMENTS_INFO_EXT,&pass};
        requirements.indirectCommandsLayout = tokens;
        requirements.maxSequenceCount = count;
        VkMemoryRequirements2 bytes{VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2};
        MODERN_DEVICE(vkGetGeneratedCommandsMemoryRequirementsEXT)(m_Device,&requirements,&bytes);
        commands.pNext = &pass;
        commands.shaderStages = VK_SHADER_STAGE_COMPUTE_BIT;
        commands.indirectCommandsLayout = tokens;
        commands.indirectAddress = stream.address;
        commands.indirectAddressSize = stream.size;
        commands.maxSequenceCount = count;
        auto req = bytes.memoryRequirements;
        if (req.size) {
            auto tmp = AllocateBuffer(req.size + req.alignment-1, VK_BUFFER_USAGE_2_PREPROCESS_BUFFER_BIT_EXT,
                                      false, req.memoryTypeBits);
            commands.preprocessAddress = (tmp.address+req.alignment-1) & ~(req.alignment-1);
            commands.preprocessSize = req.size;
        }
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd,VK_IMAGE_LAYOUT_GENERAL);
        auto p = Params();
        p.data[0] = float(extent.width);
        p.data[1] = float(extent.height);
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,producer);
        vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,makeLayout,0,1,&makeTable,0,nullptr);
        vkCmdPushConstants(cmd,makeLayout,VK_SHADER_STAGE_ALL,0,sizeof(p),&p);
        vkCmdDispatch(cmd,1,1,1);
        Barrier(cmd,VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,VK_ACCESS_2_SHADER_WRITE_BIT,
                VK_PIPELINE_STAGE_2_COMMAND_PREPROCESS_BIT_EXT | VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
                VK_ACCESS_2_COMMAND_PREPROCESS_READ_BIT_EXT | VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_HOST_READ_BIT);
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,consumer);
        vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,drawLayout,0,1,&drawTable,0,nullptr);
        vkCmdPushConstants(cmd,drawLayout,VK_SHADER_STAGE_COMPUTE_BIT,0,sizeof(p),&p);
        MODERN_DEVICE(vkCmdExecuteGeneratedCommandsEXT)(cmd,VK_FALSE,&commands);
        stats = "32 GPU-generated push + dispatch pairs";
    }

    bool CheckResult() override
    {
        const auto* jobs = static_cast<const Job*>(stream.cpu);
        uint32 seen = 0;
        for (uint32 i=0; i<count; ++i) {
            const auto& job=jobs[i];
            if (job.stripe>=count || !job.dispatch.x || !job.dispatch.y || job.dispatch.z!=1) return false;
            seen |= 1u << job.stripe;
        }
        return seen == UINT32_MAX;
    }
};

MODERN_DEMO(GeneratedCommands)
