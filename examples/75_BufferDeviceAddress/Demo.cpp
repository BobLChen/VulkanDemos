#include "../common/modern/Lab.h"

using namespace modern;

// 从 Node::next 跟到 Trail.vert。
// CPU 往映射指针写入 GPU 地址，着色器用这个地址跨过两块分配。
class BufferDeviceAddressDemo final : public Lab
{
public:
    explicit BufferDeviceAddressDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "75  /  Buffer Device Address", "bufferDeviceAddress / scalarBlockLayout",
              "Archipelago\0Binary stars\0Helix\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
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
        VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedVulkan12;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan12.bufferDeviceAddress)
        {
            return "bufferDeviceAddress";
        }
        if (!supportedVulkan13.shaderDemoteToHelperInvocation)
        {
            return "shaderDemoteToHelperInvocation";
        }
        if (!supportedVulkan12.scalarBlockLayout)
        {
            return "scalarBlockLayout";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan12.bufferDeviceAddress = VK_TRUE;
        m_Vulkan13.shaderDemoteToHelperInvocation = VK_TRUE;
        m_Vulkan12.scalarBlockLayout = VK_TRUE;
        return nullptr;
    }

    struct Node
    {
        float shade[3];
        float phase;
        VkDeviceAddress next;
    };

    static_assert(sizeof(Node) == 24, "scalar shader layout");

    static constexpr uint32 count = 48;

    void CreateNodeBuffers()
    {
        // The GPU follows device addresses. Only the CPU dereferences these mapped pointers.
        Node* mapped[2] = {};
        VkDeviceAddress addresses[2] = {};
        auto vkGetBufferDeviceAddress = DeviceProc<PFN_vkGetBufferDeviceAddress>("vkGetBufferDeviceAddress");
        for (uint32 i = 0; i < 2; ++i)
        {
            VkBuffer buffer = VK_NULL_HANDLE;
            VkDeviceMemory memory = VK_NULL_HANDLE;
            void* host = nullptr;
            VkBufferCreateInfo bufferInfo = {VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
            bufferInfo.size = sizeof(Node) * (count / 2);
            bufferInfo.usage = VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
            MODERN_CHECK(vkCreateBuffer(m_Device, &bufferInfo, nullptr, &buffer));

            VkMemoryRequirements requirements = {};
            vkGetBufferMemoryRequirements(m_Device, buffer, &requirements);
            // Usage authorizes address queries. The allocation also has to allow device addresses.
            VkMemoryAllocateFlagsInfo flags = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};
            flags.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
            VkMemoryAllocateInfo allocation = {VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
            allocation.pNext = &flags;
            allocation.allocationSize = requirements.size;
            const VkMemoryPropertyFlags properties =
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
            try
            {
                MODERN_CHECK(m_VulkanDevice->GetMemoryManager().GetMemoryTypeFromProperties(
                    requirements.memoryTypeBits, properties, &allocation.memoryTypeIndex));
                MODERN_CHECK(vkAllocateMemory(m_Device, &allocation, nullptr, &memory));
                MODERN_CHECK(vkBindBufferMemory(m_Device, buffer, memory, 0));
                MODERN_CHECK(vkMapMemory(m_Device, memory, 0, bufferInfo.size, 0, &host));
            }
            catch (...)
            {
                vkDestroyBuffer(m_Device, buffer, nullptr);
                if (memory != VK_NULL_HANDLE)
                {
                    vkFreeMemory(m_Device, memory, nullptr);
                }
                throw;
            }
            Defer(
                [this, buffer, memory]()
                {
                    vkUnmapMemory(m_Device, memory);
                    vkDestroyBuffer(m_Device, buffer, nullptr);
                    vkFreeMemory(m_Device, memory, nullptr);
                });
            mapped[i] = static_cast<Node*>(host);

            VkBufferDeviceAddressInfo info = {VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
            info.buffer = buffer;
            addresses[i] = vkGetBufferDeviceAddress(m_Device, &info);
            if (!addresses[i])
            {
                throw std::runtime_error("No device address");
            }
        }
        for (uint32 i = 0; i < count; ++i)
        {
            auto& node = mapped[i % 2][i / 2];
            const float t = float(i) / count;
            node.shade[0] = 0.15f + t * 0.85f;
            node.shade[1] = 0.90f - t * 0.55f;
            node.shade[2] = 1.00f - t * 0.84f;
            node.phase = t;
            node.next = addresses[(i + 1) % 2] + ((i + 1) % count / 2) * sizeof(Node);
        }
        m_Head = addresses[0];
    }

    virtual void Build() override
    {
        CreateNodeBuffers();
        m_Layout = Layout();

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("75_BufferDeviceAddress/Trail.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("75_BufferDeviceAddress/Glow.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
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

        Push params = Params();
        std::memcpy(params.data, &m_Head, sizeof(m_Head));
        const uint32 visible = 8 + uint32(m_Value * (count - 8));
        m_Stats = std::to_string(visible) + " linked nodes / 2 buffers";
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 6, visible, 0, 0);
        vkCmdEndRendering(cmd);
    }

private:
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkDeviceAddress                 m_Head = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<BufferDeviceAddressDemo>(cmdLine);
}
