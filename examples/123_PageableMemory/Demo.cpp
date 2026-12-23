#include "../common/modern/Lab.h"
#include "../common/modern/DeviceMemory.h"

using namespace modern;

// 先复制一份新分配内存的快照，再写入标记。回读快照可以单独判断分配时的清零保证。
class PageableMemoryDemo final : public DeviceMemory
{
public:
    explicit PageableMemoryDemo(const std::vector<std::string>& cmdLine)
        : DeviceMemory(cmdLine, "123  /  Pageable Memory", "Zero initialize / pageable device local memory",
              "Low priority\0Balanced\0High priority\0", 3)
    {
        apiVersion = VK_API_VERSION_1_4;
        deviceExtensions.push_back("VK_EXT_memory_priority");
        deviceExtensions.push_back("VK_EXT_pageable_device_local_memory");
        deviceExtensions.push_back("VK_EXT_zero_initialize_device_memory");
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
        VkPhysicalDeviceMemoryPriorityFeaturesEXT supportedPriority = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PRIORITY_FEATURES_EXT};
        VkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT supportedPage = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PAGEABLE_DEVICE_LOCAL_MEMORY_FEATURES_EXT};
        VkPhysicalDeviceZeroInitializeDeviceMemoryFeaturesEXT supportedZero = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ZERO_INITIALIZE_DEVICE_MEMORY_FEATURES_EXT};
        supported.pNext = &supportedVulkan14;
        supportedVulkan14.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedPriority;
        supportedPriority.pNext = &supportedPage;
        supportedPage.pNext = &supportedZero;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan14.maintenance5)
        {
            return "maintenance5";
        }
        if (!supportedVulkan12.bufferDeviceAddress)
        {
            return "bufferDeviceAddress";
        }
        if (!supportedPriority.memoryPriority)
        {
            return "memoryPriority";
        }
        if (!supportedPage.pageableDeviceLocalMemory)
        {
            return "pageableDeviceLocalMemory";
        }
        if (!supportedZero.zeroInitializeDeviceMemory)
        {
            return "zeroInitializeDeviceMemory";
        }

        m_Vulkan14.maintenance5 = VK_TRUE;
        m_Vulkan12.bufferDeviceAddress = VK_TRUE;
        m_Priority.memoryPriority = VK_TRUE;
        m_Page.pageableDeviceLocalMemory = VK_TRUE;
        m_Zero.zeroInitializeDeviceMemory = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Priority;
        m_Priority.pNext = &m_Page;
        m_Page.pNext = &m_Zero;
        m_Zero.pNext = &m_Vulkan13;
        return nullptr;
    }

    static constexpr uint32 cells = 256;

    virtual void Build() override
    {
        VkMemoryPriorityAllocateInfoEXT hint{VK_STRUCTURE_TYPE_MEMORY_PRIORITY_ALLOCATE_INFO_EXT};
        hint.priority = 0.5f;
        m_Data = AllocateBuffer(cells * 4,
            VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_2_TRANSFER_SRC_BIT |
                VK_BUFFER_USAGE_2_TRANSFER_DST_BIT,
            false, ~0u, VK_MEMORY_ALLOCATE_ZERO_INITIALIZE_BIT_EXT, &hint);
        m_Readback = NewBuffer(m_Data.size, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        MODERN_CHECK(m_Readback->Map());
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
            {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}});
        m_Table = Allocate(set, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
        WriteImage(m_Table, 0, m_Canvas);
        VkDescriptorBufferInfo info{m_Data.buffer, 0, m_Data.size};
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet = m_Table;
        write.dstBinding = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        write.descriptorCount = 1;
        write.pBufferInfo = &info;
        vkUpdateDescriptorSets(m_Device, 1, &write, 0, nullptr);
        m_Layout = Layout({set});

        VkComputePipelineCreateInfo computeInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        computeInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        computeInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        computeInfo.stage.module = Module("123_PageableMemory/Pages.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        computeInfo.stage.pName = "main";
        computeInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &computeInfo, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        MODERN_DEVICE(vkSetDeviceMemoryPriorityEXT)(m_Device, m_Data.memory, .1f + float(m_Mode) * .4f);
        if (!m_Frame)
        {
            VkBufferCopy range{0, 0, m_Data.size};
            vkCmdCopyBuffer(cmd, m_Data.buffer, m_Readback->buffer, 1, &range);
            Barrier(cmd, VK_PIPELINE_STAGE_2_COPY_BIT,
                VK_ACCESS_2_TRANSFER_READ_BIT | VK_ACCESS_2_TRANSFER_WRITE_BIT,
                VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
                VK_ACCESS_2_TRANSFER_WRITE_BIT | VK_ACCESS_2_HOST_READ_BIT);
        }
        vkCmdFillBuffer(cmd, m_Data.buffer, 0, m_Data.size, 0);
        Barrier(cmd, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
            VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT);
        const uint32 n = 8u + uint32(m_Value * 16);
        vkCmdFillBuffer(cmd, m_Data.buffer, 4 * ((m_Frame * 5 + m_Mode * 64) % (cells - n)), n * 4, 1);
        Barrier(cmd, VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT);
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
    }

    virtual void AfterPresent() override
    {
        if (!m_Frame)
        {
            auto* words = static_cast<const uint32*>(m_Readback->mapped);
            m_Clean = std::all_of(words, words + cells,
                [](uint32 word)
                {
                    return word == 0;
                });
        }
        m_Stats = std::string(m_Clean ? "256/256 zero" : "Zero check failed") + " / priority " +
                  std::to_string(.1f + .4f * m_Mode);
    }

    virtual bool CheckResult() override
    {
        return m_Clean;
    }

private:
    VkPhysicalDeviceMemoryPriorityFeaturesEXT m_Priority{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PRIORITY_FEATURES_EXT};
    VkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT m_Page{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PAGEABLE_DEVICE_LOCAL_MEMORY_FEATURES_EXT};
    VkPhysicalDeviceZeroInitializeDeviceMemoryFeaturesEXT m_Zero{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ZERO_INITIALIZE_DEVICE_MEMORY_FEATURES_EXT};
    Allocation                      m_Data = {};
    Buffer*                         m_Readback = nullptr;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    bool                            m_Clean = false;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<PageableMemoryDemo>(cmdLine);
}
