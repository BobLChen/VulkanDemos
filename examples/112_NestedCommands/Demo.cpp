#include "../common/modern/Lab.h"

using namespace modern;

// 从最深一层开始录制次级命令缓冲。父级引用它之前必须先录完子级，并匹配当前渲染的继承信息。
class NestedCommandsDemo final : public Lab
{
public:
    explicit NestedCommandsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "112  /  Nested Commands", "Nested command buffers / maintenance7 + 10",
              "Inline\0Secondary\0Nested\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_nested_command_buffer");
        deviceExtensions.push_back("VK_KHR_maintenance7");
        deviceExtensions.push_back("VK_KHR_maintenance10");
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
        VkPhysicalDeviceNestedCommandBufferFeaturesEXT supportedNest = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_NESTED_COMMAND_BUFFER_FEATURES_EXT};
        VkPhysicalDeviceMaintenance7FeaturesKHR supportedM7 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_7_FEATURES_KHR};
        VkPhysicalDeviceMaintenance10FeaturesKHR supportedM10 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_10_FEATURES_KHR};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedNest;
        supportedNest.pNext = &supportedM7;
        supportedM7.pNext = &supportedM10;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedNest.nestedCommandBuffer)
        {
            return "nestedCommandBuffer";
        }
        if (!supportedNest.nestedCommandBufferRendering)
        {
            return "nestedCommandBufferRendering";
        }
        if (!supportedM7.maintenance7)
        {
            return "maintenance7";
        }
        if (!supportedM10.maintenance10)
        {
            return "maintenance10";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Nest.nestedCommandBuffer = VK_TRUE;
        m_Nest.nestedCommandBufferRendering = VK_TRUE;
        m_M7.maintenance7 = VK_TRUE;
        m_M10.maintenance10 = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Nest;
        m_Nest.pNext = &m_M7;
        m_M7.pNext = &m_M10;
        m_M10.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        m_Layout = Layout();

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("112_NestedCommands/Paint.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
        VkCommandBufferAllocateInfo info{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        info.commandPool = m_CommandPool;
        info.level = VK_COMMAND_BUFFER_LEVEL_SECONDARY;
        info.commandBufferCount = 2;
        MODERN_CHECK(vkAllocateCommandBuffers(m_Device, &info, m_Layers));
        Defer(
            [this]()
            {
                vkFreeCommandBuffers(m_Device, m_CommandPool, 2, m_Layers);
            });
    }

    void Fill(VkCommandBuffer cmd, int i)
    {
        const uint32 width = m_Extent.width / 3;
        Viewport(cmd, i * width, 0, i == 2 ? m_Extent.width - 2 * width : width, m_Extent.height);
        auto p = Params();
        p.data[0] = float(i);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDraw(cmd, 3, 1, 0, 0);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo color{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        color.imageView = m_Canvas->imageView;
        color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.clearValue.color = {{.01f, .023f, .055f, 1.f}};
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo pass{VK_STRUCTURE_TYPE_RENDERING_INFO};
        pass.renderArea.extent = m_Extent;
        pass.layerCount = pass.colorAttachmentCount = 1;
        pass.pColorAttachments = &color;
        pass.flags = VK_RENDERING_CONTENTS_INLINE_BIT_KHR | VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT;
        const VkFormat format = VK_FORMAT_R8G8B8A8_UNORM;
        VkCommandBufferInheritanceRenderingInfo pipelineInfo{
            VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO};
        pipelineInfo.flags = VK_RENDERING_CONTENTS_INLINE_BIT_KHR;
        pipelineInfo.colorAttachmentCount = 1;
        pipelineInfo.pColorAttachmentFormats = &format;
        pipelineInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkCommandBufferInheritanceInfo inherit{VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO, &pipelineInfo};
        VkCommandBufferBeginInfo start{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        start.flags =
            VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT | VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;
        start.pInheritanceInfo = &inherit;
        // Record children first, so each parent references an executable buffer.
        for (int i = m_Mode - 1; i >= 0; --i)
        {
            MODERN_CHECK(vkBeginCommandBuffer(m_Layers[i], &start));
            Fill(m_Layers[i], i + 1);
            if (i == 0 && m_Mode == 2)
            {
                vkCmdExecuteCommands(m_Layers[0], 1, &m_Layers[1]);
            }
            MODERN_CHECK(vkEndCommandBuffer(m_Layers[i]));
        }
        vkCmdBeginRendering(cmd, &pass);
        Fill(cmd, 0);
        if (m_Mode > 0)
        {
            vkCmdExecuteCommands(cmd, 1, &m_Layers[0]);
        }
        VkRenderingEndInfoKHR end{VK_STRUCTURE_TYPE_RENDERING_END_INFO_KHR};
        MODERN_DEVICE(vkCmdEndRendering2KHR)(cmd, &end);
        m_Stats = std::to_string(m_Mode + 1) + " command buffers";
    }

private:
    VkPhysicalDeviceNestedCommandBufferFeaturesEXT m_Nest{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_NESTED_COMMAND_BUFFER_FEATURES_EXT};
    VkPhysicalDeviceMaintenance7FeaturesKHR m_M7{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_7_FEATURES_KHR};
    VkPhysicalDeviceMaintenance10FeaturesKHR m_M10{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_10_FEATURES_KHR};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkCommandBuffer                 m_Layers[2] = {};
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<NestedCommandsDemo>(cmdLine);
}
