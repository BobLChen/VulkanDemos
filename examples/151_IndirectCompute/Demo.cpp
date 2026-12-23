#include "../common/modern/Lab.h"
#include "../common/modern/DeviceMemory.h"

using namespace modern;

// 对照直接、间接和生成命令三种调度。用前后两个标记核对当帧执行顺序，并区分各自的存储需求。
class IndirectComputeDemo final : public DeviceMemory
{
public:
    explicit IndirectComputeDemo(const std::vector<std::string>& cmdLine)
        : DeviceMemory(cmdLine, "151  /  Indirect Compute", "NV_device_generated_commands_compute / AMD markers",
              "Direct\0Indirect copy\0Generated dispatch\0", 3)
    {
        apiVersion = VK_API_VERSION_1_4;
        deviceExtensions.push_back("VK_AMD_buffer_marker");
        deviceExtensions.push_back("VK_NV_copy_memory_indirect");
        deviceExtensions.push_back("VK_NV_device_generated_commands");
        deviceExtensions.push_back("VK_NV_device_generated_commands_compute");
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
        VkPhysicalDeviceCopyMemoryIndirectFeaturesNV supportedCopyFeature = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COPY_MEMORY_INDIRECT_FEATURES_NV};
        VkPhysicalDeviceDeviceGeneratedCommandsFeaturesNV supportedBaseFeature = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_FEATURES_NV};
        VkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV supportedDispatchFeature = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_COMPUTE_FEATURES_NV};
        supported.pNext = &supportedVulkan14;
        supportedVulkan14.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedCopyFeature;
        supportedCopyFeature.pNext = &supportedBaseFeature;
        supportedBaseFeature.pNext = &supportedDispatchFeature;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan14.maintenance5)
        {
            return "maintenance5";
        }
        if (!supportedVulkan12.bufferDeviceAddress)
        {
            return "bufferDeviceAddress";
        }
        if (!supportedCopyFeature.indirectCopy)
        {
            return "indirectCopy";
        }
        if (!supportedBaseFeature.deviceGeneratedCommands)
        {
            return "deviceGeneratedCommands";
        }
        if (!supportedDispatchFeature.deviceGeneratedCompute)
        {
            return "deviceGeneratedCompute";
        }
        if (!supportedDispatchFeature.deviceGeneratedComputePipelines)
        {
            return "deviceGeneratedComputePipelines";
        }

        m_Vulkan14.maintenance5 = VK_TRUE;
        m_Vulkan12.bufferDeviceAddress = VK_TRUE;
        m_CopyFeature.indirectCopy = VK_TRUE;
        m_BaseFeature.deviceGeneratedCommands = VK_TRUE;
        m_DispatchFeature.deviceGeneratedCompute = VK_TRUE;
        m_DispatchFeature.deviceGeneratedComputePipelines = VK_TRUE;

        m_DeviceFeatures.pNext = &m_CopyFeature;
        m_CopyFeature.pNext = &m_BaseFeature;
        m_BaseFeature.pNext = &m_DispatchFeature;
        m_DispatchFeature.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT}});
        m_Table = Allocate(set, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}});
        WriteImage(m_Table, 0, m_Canvas);
        m_Layout = Layout({set});

        VkComputePipelineCreateInfo pipeline{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        pipeline.layout = m_Layout;
        pipeline.flags = VK_PIPELINE_CREATE_INDIRECT_BINDABLE_BIT_NV;
        pipeline.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        pipeline.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        pipeline.stage.module = Module("151_IndirectCompute/Main.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        pipeline.stage.pName = "main";
        VkMemoryRequirements2 req{VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2};
        MODERN_DEVICE(vkGetPipelineIndirectMemoryRequirementsNV)(m_Device, &pipeline, &req);
        auto need = req.memoryRequirements;
        auto meta = AllocateBuffer(need.size + need.alignment - 1,
            VK_BUFFER_USAGE_2_TRANSFER_DST_BIT | VK_BUFFER_USAGE_2_INDIRECT_BUFFER_BIT, false, need.memoryTypeBits);
        VkComputePipelineIndirectBufferInfoNV metadata{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_INDIRECT_BUFFER_INFO_NV};
        metadata.deviceAddress = (meta.address + need.alignment - 1) & ~(need.alignment - 1);
        metadata.size = need.size;
        pipeline.pNext = &metadata;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &pipeline, nullptr, &m_Program));
        Own(m_Program);

        VkIndirectCommandsLayoutTokenNV token{VK_STRUCTURE_TYPE_INDIRECT_COMMANDS_LAYOUT_TOKEN_NV};
        token.tokenType = VK_INDIRECT_COMMANDS_TOKEN_TYPE_DISPATCH_NV;
        VkIndirectCommandsLayoutCreateInfoNV create{VK_STRUCTURE_TYPE_INDIRECT_COMMANDS_LAYOUT_CREATE_INFO_NV};
        create.pipelineBindPoint = VK_PIPELINE_BIND_POINT_COMPUTE;
        create.tokenCount = create.streamCount = 1;
        create.pTokens = &token;
        uint32 stride = sizeof(VkDispatchIndirectCommand);
        create.pStreamStrides = &stride;
        MODERN_CHECK(MODERN_DEVICE(vkCreateIndirectCommandsLayoutNV)(m_Device, &create, nullptr, &m_Tokens));
        Defer(
            [this]()
            {
                MODERN_DEVICE(vkDestroyIndirectCommandsLayoutNV)(m_Device, m_Tokens, nullptr);
            });

        VkGeneratedCommandsMemoryRequirementsInfoNV limits{
            VK_STRUCTURE_TYPE_GENERATED_COMMANDS_MEMORY_REQUIREMENTS_INFO_NV};
        limits.pipelineBindPoint = VK_PIPELINE_BIND_POINT_COMPUTE;
        limits.pipeline = m_Program;
        limits.indirectCommandsLayout = m_Tokens;
        limits.maxSequencesCount = 1;
        MODERN_DEVICE(vkGetGeneratedCommandsMemoryRequirementsNV)(m_Device, &limits, &req);
        auto scratch = AllocateBuffer(req.memoryRequirements.size, VK_BUFFER_USAGE_2_INDIRECT_BUFFER_BIT, false,
            req.memoryRequirements.memoryTypeBits);
        auto address = VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        VkDispatchIndirectCommand command{(m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1};
        m_Source = NewBuffer(stride, address | VK_BUFFER_USAGE_TRANSFER_SRC_BIT, &command);
        m_Groups =
            NewBuffer(stride, address | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
        VkCopyMemoryIndirectCommandNV entry{Address(m_Source), Address(m_Groups), stride};
        m_Copy = NewBuffer(sizeof(entry), address | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, &entry);
        m_Markers = NewBuffer(8, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        MODERN_CHECK(m_Markers->Map());
        m_Stream.buffer = m_Groups->buffer;
        m_Run.pipelineBindPoint = VK_PIPELINE_BIND_POINT_COMPUTE;
        m_Run.pipeline = m_Program;
        m_Run.indirectCommandsLayout = m_Tokens;
        m_Run.streamCount = m_Run.sequencesCount = 1;
        m_Run.pStreams = &m_Stream;
        m_Run.preprocessBuffer = scratch.buffer;
        m_Run.preprocessSize = scratch.size;
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        auto marker = MODERN_DEVICE(vkCmdWriteBufferMarker2AMD);
        marker(cmd, VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT, m_Markers->buffer, 0, 2 * m_Frame + 1);
        if (m_Mode)
        {
            MODERN_DEVICE(
                vkCmdCopyMemoryIndirectNV)(cmd, Address(m_Copy), 1, sizeof(VkCopyMemoryIndirectCommandNV));
            if (m_Mode == 2)
            {
                MODERN_DEVICE(vkCmdUpdatePipelineIndirectBufferNV)(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Program);
            }
            Barrier(cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT,
                VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT);
        }
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Program);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        auto p = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        if (m_Mode == 0)
        {
            vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
        }
        else if (m_Mode == 1)
        {
            vkCmdDispatchIndirect(cmd, m_Groups->buffer, 0);
        }
        else
        {
            MODERN_DEVICE(vkCmdExecuteGeneratedCommandsNV)(cmd, VK_FALSE, &m_Run);
        }
        marker(cmd, VK_PIPELINE_STAGE_2_BOTTOM_OF_PIPE_BIT, m_Markers->buffer, 4, 2 * m_Frame + 2);
        Barrier(cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT,
            VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    }

    virtual void AfterPresent() override
    {
        const auto* pair = static_cast<const uint32*>(m_Markers->mapped);
        if (pair[0] != 2 * m_Frame + 1 || pair[1] != 2 * m_Frame + 2)
        {
            throw std::runtime_error("Dispatch marker mismatch");
        }
        m_Stats = "GPU markers " + std::to_string(pair[0]) + " / " + std::to_string(pair[1]);
    }

private:
    VkPhysicalDeviceCopyMemoryIndirectFeaturesNV m_CopyFeature{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COPY_MEMORY_INDIRECT_FEATURES_NV};
    VkPhysicalDeviceDeviceGeneratedCommandsFeaturesNV m_BaseFeature{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_FEATURES_NV};
    VkPhysicalDeviceDeviceGeneratedCommandsComputeFeaturesNV m_DispatchFeature{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_GENERATED_COMMANDS_COMPUTE_FEATURES_NV};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Program = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkIndirectCommandsLayoutNV      m_Tokens = VK_NULL_HANDLE;
    VkGeneratedCommandsInfoNV       m_Run{VK_STRUCTURE_TYPE_GENERATED_COMMANDS_INFO_NV};
    VkIndirectCommandsStreamNV      m_Stream{};
    Buffer*                         m_Groups = nullptr;
    Buffer*                         m_Copy = nullptr;
    Buffer*                         m_Source = nullptr;
    Buffer*                         m_Markers = nullptr;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<IndirectComputeDemo>(cmdLine);
}
