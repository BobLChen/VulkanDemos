#include "../common/modern/Lab.h"
#include "../common/modern/DeviceMemory.h"

using namespace modern;

class IndirectCompute final : public DeviceMemory
{
public:
    explicit IndirectCompute(const std::vector<std::string>& args)
        : DeviceMemory(args, "151  /  Indirect Compute", "NV_device_generated_commands_compute / AMD markers",
              "Direct\0Indirect copy\0Generated dispatch\0", 3)
    {
        profile.Core14();
        profile.Need(profile.v14.maintenance5, "maintenance5");
        profile.Need(profile.v12.bufferDeviceAddress, "bufferDeviceAddress");
        Extension("VK_AMD_buffer_marker");
        Extension("VK_NV_copy_memory_indirect");
        profile.Attach(copyFeature);
        profile.Need(copyFeature.indirectCopy, "indirectCopy");
        Extension("VK_NV_device_generated_commands");
        profile.Attach(baseFeature);
        profile.Need(baseFeature.deviceGeneratedCommands, "deviceGeneratedCommands");
        Extension("VK_NV_device_generated_commands_compute");
        profile.Attach(dispatchFeature);
        profile.Need(dispatchFeature.deviceGeneratedCompute, "deviceGeneratedCompute");
        profile.Need(dispatchFeature.deviceGeneratedComputePipelines, "deviceGeneratedComputePipelines");
    }

    VkPhysicalDeviceCopyMemoryIndirectFeaturesNV copyFeature{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COPY_MEMORY_INDIRECT_FEATURES_NV};
    VkPhysicalDeviceDeviceGeneratedCommandsFeaturesNV baseFeature{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_FEATURES_NV};
    VkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV dispatchFeature{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_COMPUTE_FEATURES_NV};

    VkPipelineLayout layout;
    VkPipeline program;
    VkDescriptorSet table;
    VkIndirectCommandsLayoutNV tokens;
    VkGeneratedCommandsInfoNV run{VK_STRUCTURE_TYPE_GENERATED_COMMANDS_INFO_NV};
    VkIndirectCommandsStreamNV stream{};
    Buffer *groups,*copy,*source,*markers;

    void Build() override
    {
        auto set=SetLayout({{0,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1,VK_SHADER_STAGE_COMPUTE_BIT}});
        table=Allocate(set,{{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1}});
        WriteImage(table,0,canvas);
        layout=Layout({set});

        VkComputePipelineCreateInfo pipeline{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        pipeline.layout=layout;
        pipeline.flags=VK_PIPELINE_CREATE_INDIRECT_BINDABLE_BIT_NV;
        pipeline.stage.sType=VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        pipeline.stage.stage=VK_SHADER_STAGE_COMPUTE_BIT;
        pipeline.stage.module=Module("151_IndirectCompute/Main.comp",VK_SHADER_STAGE_COMPUTE_BIT);
        pipeline.stage.pName="main";
        VkMemoryRequirements2 req{VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2};
        MODERN_DEVICE(vkGetPipelineIndirectMemoryRequirementsNV)(m_Device,&pipeline,&req);
        auto need=req.memoryRequirements;
        auto meta=AllocateBuffer(need.size+need.alignment-1,VK_BUFFER_USAGE_2_TRANSFER_DST_BIT |
            VK_BUFFER_USAGE_2_INDIRECT_BUFFER_BIT,false,need.memoryTypeBits);
        VkComputePipelineIndirectBufferInfoNV metadata{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_INDIRECT_BUFFER_INFO_NV};
        metadata.deviceAddress=(meta.address+need.alignment-1)&~(need.alignment-1);
        metadata.size=need.size;
        pipeline.pNext=&metadata;
        MODERN_CHECK(vkCreateComputePipelines(m_Device,m_PipelineCache,1,&pipeline,nullptr,&program));
        Own(program);

        VkIndirectCommandsLayoutTokenNV token{VK_STRUCTURE_TYPE_INDIRECT_COMMANDS_LAYOUT_TOKEN_NV};
        token.tokenType=VK_INDIRECT_COMMANDS_TOKEN_TYPE_DISPATCH_NV;
        VkIndirectCommandsLayoutCreateInfoNV create{VK_STRUCTURE_TYPE_INDIRECT_COMMANDS_LAYOUT_CREATE_INFO_NV};
        create.pipelineBindPoint=VK_PIPELINE_BIND_POINT_COMPUTE;
        create.tokenCount=create.streamCount=1;
        create.pTokens=&token;
        uint32 stride=sizeof(VkDispatchIndirectCommand);
        create.pStreamStrides=&stride;
        MODERN_CHECK(MODERN_DEVICE(vkCreateIndirectCommandsLayoutNV)(m_Device,&create,nullptr,&tokens));
        Defer([this]() { MODERN_DEVICE(vkDestroyIndirectCommandsLayoutNV)(m_Device,tokens,nullptr); });

        VkGeneratedCommandsMemoryRequirementsInfoNV limits{VK_STRUCTURE_TYPE_GENERATED_COMMANDS_MEMORY_REQUIREMENTS_INFO_NV};
        limits.pipelineBindPoint=VK_PIPELINE_BIND_POINT_COMPUTE;
        limits.pipeline=program;
        limits.indirectCommandsLayout=tokens;
        limits.maxSequencesCount=1;
        MODERN_DEVICE(vkGetGeneratedCommandsMemoryRequirementsNV)(m_Device,&limits,&req);
        auto scratch=AllocateBuffer(req.memoryRequirements.size,VK_BUFFER_USAGE_2_INDIRECT_BUFFER_BIT,
                                    false,req.memoryRequirements.memoryTypeBits);
        auto address=VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        VkDispatchIndirectCommand command{(extent.width+7)/8,(extent.height+7)/8,1};
        source=NewBuffer(stride,address | VK_BUFFER_USAGE_TRANSFER_SRC_BIT,&command);
        groups=NewBuffer(stride,address | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
        VkCopyMemoryIndirectCommandNV entry{Address(source),Address(groups),stride};
        copy=NewBuffer(sizeof(entry),address | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT,&entry);
        markers=NewBuffer(8,VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        MODERN_CHECK(markers->Map());
        stream.buffer=groups->buffer;
        run.pipelineBindPoint=VK_PIPELINE_BIND_POINT_COMPUTE;
        run.pipeline=program;
        run.indirectCommandsLayout=tokens;
        run.streamCount=run.sequencesCount=1;
        run.pStreams=&stream;
        run.preprocessBuffer=scratch.buffer;
        run.preprocessSize=scratch.size;
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd,VK_IMAGE_LAYOUT_GENERAL);
        auto marker=MODERN_DEVICE(vkCmdWriteBufferMarker2AMD);
        marker(cmd,VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT,markers->buffer,0,2*frame+1);
        if (mode) {
            MODERN_DEVICE(vkCmdCopyMemoryIndirectNV)(cmd,Address(copy),1,sizeof(VkCopyMemoryIndirectCommandNV));
            if (mode==2) MODERN_DEVICE(vkCmdUpdatePipelineIndirectBufferNV)(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,program);
            Barrier(cmd,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,VK_ACCESS_2_MEMORY_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT);
        }
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,program);
        vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,layout,0,1,&table,0,nullptr);
        auto p=Params();
        vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_ALL,0,sizeof(p),&p);
        if (mode==0) vkCmdDispatch(cmd,(extent.width+7)/8,(extent.height+7)/8,1);
        else if (mode==1) vkCmdDispatchIndirect(cmd,groups->buffer,0);
        else MODERN_DEVICE(vkCmdExecuteGeneratedCommandsNV)(cmd,VK_FALSE,&run);
        marker(cmd,VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT,markers->buffer,4,2*frame+2);
        Barrier(cmd,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,VK_ACCESS_2_MEMORY_WRITE_BIT,
                VK_PIPELINE_STAGE_2_HOST_BIT,VK_ACCESS_2_HOST_READ_BIT);
    }
    void AfterPresent() override
    {
        const auto* pair=static_cast<const uint32*>(markers->mapped);
        if (pair[0]!=2*frame+1 || pair[1]!=2*frame+2) throw std::runtime_error("Dispatch marker mismatch");
        stats="GPU markers "+std::to_string(pair[0])+" / "+std::to_string(pair[1]);
    }
};

MODERN_DEMO(IndirectCompute)
