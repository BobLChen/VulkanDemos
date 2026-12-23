#include "../common/modern/Lab.h"

using namespace modern;

// 同一批地址分别走直接和间接复制路径。观察写入如何同步到计算阶段，最后逐元素核对目标数组。
class AddressCommandsDemo final : public Lab
{
public:
    explicit AddressCommandsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "114  /  Address Commands", "Device address commands / copy memory indirect",
              "Direct\0Indirect\0Stripe shuffle\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_device_address_commands");
        deviceExtensions.push_back("VK_KHR_copy_memory_indirect");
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
        VkPhysicalDeviceDeviceAddressCommandsFeaturesKHR supportedDac = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_ADDRESS_COMMANDS_FEATURES_KHR};
        VkPhysicalDeviceCopyMemoryIndirectFeaturesKHR supportedCopy = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COPY_MEMORY_INDIRECT_FEATURES_KHR};
        supported.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedDac;
        supportedDac.pNext = &supportedCopy;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan12.bufferDeviceAddress)
        {
            return "bufferDeviceAddress";
        }
        if (!supportedDac.deviceAddressCommands)
        {
            return "deviceAddressCommands";
        }
        if (!supportedCopy.indirectMemoryCopy)
        {
            return "indirectMemoryCopy";
        }

        m_Vulkan12.bufferDeviceAddress = VK_TRUE;
        m_Dac.deviceAddressCommands = VK_TRUE;
        m_Copy.indirectMemoryCopy = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Dac;
        m_Dac.pNext = &m_Copy;
        m_Copy.pNext = &m_Vulkan13;
        return nullptr;
    }

    static constexpr uint32 count = 64;

    virtual void Build() override
    {
        const auto flags = VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        m_From = NewBuffer(count * 4, flags | VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
        m_To = NewBuffer(count * 4, flags | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        m_Jobs =
            NewBuffer(count * sizeof(VkCopyMemoryIndirectCommandKHR), flags | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
        VkDispatchIndirectCommand size{(m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1};
        m_Groups = NewBuffer(sizeof(size), flags | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, &size);
        MODERN_CHECK(m_From->Map());
        MODERN_CHECK(m_To->Map());
        MODERN_CHECK(m_Jobs->Map());
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
            {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}});
        m_Table = Allocate(set, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
        WriteImage(m_Table, 0, m_Canvas);
        WriteBuffer(m_Table, 1, m_To);
        m_Layout = Layout({set});

        VkComputePipelineCreateInfo computeInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        computeInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        computeInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        computeInfo.stage.module = Module("114_AddressCommands/Columns.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        computeInfo.stage.pName = "main";
        computeInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &computeInfo, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    uint32 Source(uint32 i) const
    {
        return m_Mode == 2 ? (i * 11 + m_Frame) % count : i;
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        const auto src = Address(m_From), dst = Address(m_To);
        for (uint32 i = 0; i < count; ++i)
        {
            static_cast<uint32*>(m_From->mapped)[i] = (i + m_Frame) % count;
            static_cast<VkCopyMemoryIndirectCommandKHR*>(m_Jobs->mapped)[i] = {src + Source(i) * 4, dst + i * 4, 4};
        }
        if (m_Mode == 0)
        {
            VkDeviceMemoryCopyKHR region{VK_STRUCTURE_TYPE_DEVICE_MEMORY_COPY_KHR};
            region.srcRange = {src, count * 4};
            region.dstRange = {dst, count * 4};
            region.srcFlags = VK_ADDRESS_COMMAND_FULLY_BOUND_BIT_KHR;
            region.dstFlags =
                VK_ADDRESS_COMMAND_FULLY_BOUND_BIT_KHR | VK_ADDRESS_COMMAND_STORAGE_BUFFER_USAGE_BIT_KHR;
            VkCopyDeviceMemoryInfoKHR transfer{VK_STRUCTURE_TYPE_COPY_DEVICE_MEMORY_INFO_KHR};
            transfer.regionCount = 1;
            transfer.pRegions = &region;
            MODERN_DEVICE(vkCmdCopyMemoryKHR)(cmd, &transfer);
        }
        else
        {
            VkCopyMemoryIndirectInfoKHR transfer{VK_STRUCTURE_TYPE_COPY_MEMORY_INDIRECT_INFO_KHR};
            transfer.copyCount = count;
            transfer.copyAddressRange = {Address(m_Jobs), m_Jobs->size, sizeof(VkCopyMemoryIndirectCommandKHR)};
            MODERN_DEVICE(vkCmdCopyMemoryIndirectKHR)(cmd, &transfer);
        }
        Barrier(cmd, VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_COPY_INDIRECT_BIT_KHR,
            VK_ACCESS_2_TRANSFER_WRITE_BIT, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
            VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_HOST_READ_BIT);
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const auto p = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        VkDispatchIndirect2InfoKHR dispatch{VK_STRUCTURE_TYPE_DISPATCH_INDIRECT_2_INFO_KHR};
        dispatch.addressRange = {Address(m_Groups), m_Groups->size};
        dispatch.addressFlags = VK_ADDRESS_COMMAND_FULLY_BOUND_BIT_KHR;
        MODERN_DEVICE(vkCmdDispatchIndirect2KHR)(cmd, &dispatch);
        m_Stats = "64 addresses / 256 bytes";
    }

    virtual bool CheckResult() override
    {
        for (uint32 i = 0; i < count; ++i)
        {
            if (static_cast<uint32*>(m_To->mapped)[i] != (Source(i) + m_Frame) % count)
            {
                return false;
            }
        }
        return true;
    }

private:
    VkPhysicalDeviceDeviceAddressCommandsFeaturesKHR m_Dac{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_ADDRESS_COMMANDS_FEATURES_KHR};
    VkPhysicalDeviceCopyMemoryIndirectFeaturesKHR m_Copy{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COPY_MEMORY_INDIRECT_FEATURES_KHR};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    Buffer*                         m_From = nullptr;
    Buffer*                         m_To = nullptr;
    Buffer*                         m_Jobs = nullptr;
    Buffer*                         m_Groups = nullptr;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<AddressCommandsDemo>(cmdLine);
}
