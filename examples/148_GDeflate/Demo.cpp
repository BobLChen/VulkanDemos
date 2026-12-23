#include "../common/modern/Lab.h"
#include "../common/modern/DeviceMemory.h"

using namespace modern;

// 从可复算的字节序列构造压缩块。比较不同解压命令，最后由 CPU 检查每个输出字节。
class GDeflateDemo final : public DeviceMemory
{
public:
    explicit GDeflateDemo(const std::vector<std::string>& cmdLine)
        : DeviceMemory(cmdLine, "148  /  GDeflate", "EXT_memory_decompression / NV_memory_decompression",
              "EXT direct\0NV direct\0EXT indirect\0", 3)
#include <cstring>
    {
        apiVersion = VK_API_VERSION_1_4;
        deviceExtensions.push_back("VK_NV_memory_decompression");
        deviceExtensions.push_back("VK_EXT_memory_decompression");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan13Features supportedVulkan13 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceVulkan14Features supportedVulkan14 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES};
        VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceMemoryDecompressionFeaturesEXT supportedFeature = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_DECOMPRESSION_FEATURES_EXT};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedVulkan14;
        supportedVulkan14.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedFeature;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan14.maintenance5)
        {
            return "maintenance5";
        }
        if (!supportedVulkan12.bufferDeviceAddress)
        {
            return "bufferDeviceAddress";
        }
        if (!supportedFeature.memoryDecompression)
        {
            return "memoryDecompression";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan14.maintenance5 = VK_TRUE;
        m_Vulkan12.bufferDeviceAddress = VK_TRUE;
        m_Feature.memoryDecompression = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Feature;
        m_Feature.pNext = &m_Vulkan13;
        return nullptr;
    }

    static constexpr uint32 bytes = 32 * (1 + 128);
    static constexpr auto method = VK_MEMORY_DECOMPRESSION_METHOD_GDEFLATE_1_0_BIT_EXT;

    static uint32 Byte(uint32 index)
    {
        return ((index % 32) * 27 + 3) % 139;
    }

    static uint32 Reverse(uint32 inputBits, uint32 bits)
    {
        uint32 result = 0;
        for (uint32 i = 0; i < bits; ++i)
        {
            result = (result << 1) | ((inputBits >> i) & 1);
        }
        return result;
    }

    // One final fixed-code GDeflate block. Each lane emits a literal, a
    // 128-byte match at distance 32, then lane 0 emits the zero EOB code.
    void Tile(uint32* words)
    {
        for (uint32 i = 0; i < 96; ++i)
        {
            words[i] = 0;
        }
        for (uint32 i = 0; i < 32; ++i)
        {
            uint32 code = Reverse(48 + Byte(i), 8);
            code |= Reverse(192, 8) << 8; // Length symbol 280
            code |= 13u << 16; // 115 + 13
            code |= Reverse(9, 5) << 20; // Distance symbol 9
            code |= 7u << 25; // 25 + 7
            words[i] = i == 0 ? (3u | (code << 3)) : code;
        }
    }

    virtual void Build() override
    {
        auto limits = Properties<VkPhysicalDeviceMemoryDecompressionPropertiesEXT>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_DECOMPRESSION_PROPERTIES_EXT);
        if (!(limits.decompressionMethods & method))
        {
            throw std::runtime_error("Need GDeflate 1.0");
        }
        const auto usage = VK_BUFFER_USAGE_2_MEMORY_DECOMPRESSION_BIT_EXT | VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT;
        m_Source = AllocateBuffer(96 * 4, usage, true);
        m_Dest = AllocateBuffer(bytes, usage, true);
        Tile(static_cast<uint32*>(m_Source.cpu));
        m_Region = {m_Source.address, m_Dest.address, m_Source.size, m_Dest.size};
        m_Job = AllocateBuffer(sizeof(m_Region), VK_BUFFER_USAGE_2_INDIRECT_BUFFER_BIT, true);
        m_Count = AllocateBuffer(4, VK_BUFFER_USAGE_2_INDIRECT_BUFFER_BIT, true);
        *static_cast<VkDecompressMemoryRegionEXT*>(m_Job.cpu) = m_Region;
        *static_cast<uint32*>(m_Count.cpu) = 1;
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT}});
        m_Table = Allocate(set, {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
        VkDescriptorBufferInfo buffer{m_Dest.buffer, 0, m_Dest.size};
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet = m_Table;
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        write.pBufferInfo = &buffer;
        vkUpdateDescriptorSets(m_Device, 1, &write, 0, nullptr);
        m_Layout = Layout({set});

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("148_GDeflate/Rows.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        std::memset(m_Dest.cpu, 0xff, bytes);
        if (m_Mode == 0)
        {
            VkDecompressMemoryInfoEXT info{VK_STRUCTURE_TYPE_DECOMPRESS_MEMORY_INFO_EXT};
            info.decompressionMethod = method;
            info.regionCount = 1;
            info.pRegions = &m_Region;
            MODERN_DEVICE(vkCmdDecompressMemoryEXT)(cmd, &info);
        }
        else if (m_Mode == 1)
        {
            VkDecompressMemoryRegionNV nv{m_Source.address, m_Dest.address, m_Source.size, m_Dest.size, method};
            MODERN_DEVICE(vkCmdDecompressMemoryNV)(cmd, 1, &nv);
        }
        else
        {
            MODERN_DEVICE(vkCmdDecompressMemoryIndirectCountEXT)(cmd, method, m_Job.address, m_Count.address, 1,
                sizeof(m_Region));
        }
        Barrier(cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT,
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
            VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_HOST_READ_BIT);
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo colorTarget = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        colorTarget.imageView = m_Canvas->imageView;
        colorTarget.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorTarget.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorTarget.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorTarget.clearValue.color = {{0.013f, 0.024f, 0.053f, 1.0f}};

        VkRenderingInfo rendering = {VK_STRUCTURE_TYPE_RENDERING_INFO};
        rendering.renderArea.extent = m_Extent;
        rendering.layerCount = 1;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachments = &colorTarget;
        vkCmdBeginRendering(cmd, &rendering);
        Viewport(cmd);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
    }

    virtual void AfterPresent() override
    {
        m_Matched = 0;
        for (uint32 i = 0; i < bytes; ++i)
        {
            m_Matched += static_cast<uint8*>(m_Dest.cpu)[i] == Byte(i);
        }
        m_Stats = "384 B to 4128 B / " + std::to_string(m_Matched) + " match";
    }

    virtual bool CheckResult() override
    {
        return m_Matched == bytes;
    }

private:
    VkPhysicalDeviceMemoryDecompressionFeaturesEXT m_Feature{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_DECOMPRESSION_FEATURES_EXT};
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    Allocation                      m_Source = {};
    Allocation                      m_Dest = {};
    Allocation                      m_Job = {};
    Allocation                      m_Count = {};
    VkDecompressMemoryRegionEXT     m_Region{};
    uint32                          m_Matched = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<GDeflateDemo>(cmdLine);
}
