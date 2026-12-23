#include "../common/modern/Lab.h"

using namespace modern;

// 跟踪两次绘制的输出位置 0。第一次写法线，第二次读取同一像素并把光照结果写到另一张附件。
class LocalReadDemo final : public Lab
{
public:
    explicit LocalReadDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "85  /  Local Read", "Vulkan 1.4 / dynamicRenderingLocalRead",
              "Lighting\0Normals\0Contour\0", 3)
    {
        apiVersion = VK_API_VERSION_1_4;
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
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedVulkan14;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan14.dynamicRenderingLocalRead)
        {
            return "dynamicRenderingLocalRead";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan14.dynamicRenderingLocalRead = VK_TRUE;
        return nullptr;
    }

    virtual void Build() override
    {
        m_Gbuffer = NewImage(VK_FORMAT_R8G8B8A8_UNORM,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT);
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
        m_Table = Allocate(set, {{VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1}});
        WriteImage(m_Table, 0, m_Gbuffer, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,
            VK_IMAGE_LAYOUT_RENDERING_LOCAL_READ);
        m_FirstLayout = Layout();
        m_SecondLayout = Layout({set});
        GraphicsPipelineState pipelineState;
        const VkFormat colorFormats[2] = {m_Gbuffer->format, m_Canvas->format};
        pipelineState.rendering.colorAttachmentCount = 2;
        pipelineState.rendering.pColorAttachmentFormats = colorFormats;
        const VkPipelineColorBlendAttachmentState colorBlends[] = {pipelineState.colorBlend,
            pipelineState.colorBlend};
        pipelineState.blend.attachmentCount = 2;
        pipelineState.blend.pAttachments = colorBlends;
        VkRenderingAttachmentLocationInfo slots{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_LOCATION_INFO};
        slots.colorAttachmentCount = 2;
        pipelineState.rendering.pNext = &slots;
        slots.pColorAttachmentLocations = m_First;

        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("85_LocalRead/Geometry.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_FirstLayout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Geometry));
        Own(m_Geometry);
        slots.pColorAttachmentLocations = m_Second;

        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("85_LocalRead/Light.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_SecondLayout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Light));
        Own(m_Light);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        Transition(cmd, m_Gbuffer->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_RENDERING_LOCAL_READ);
        VkRenderingAttachmentInfo colors[2] = {};
        colors[0].sType = colors[1].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        colors[0].imageView = m_Gbuffer->descriptorInfo.imageView;
        colors[0].imageLayout = VK_IMAGE_LAYOUT_RENDERING_LOCAL_READ;
        colors[0].loadOp = VK_ATTACHMENT_LOAD_OP_NONE;
        colors[0].storeOp = VK_ATTACHMENT_STORE_OP_NONE;
        colors[1].imageView = m_Canvas->descriptorInfo.imageView;
        colors[1].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colors[1].loadOp = VK_ATTACHMENT_LOAD_OP_NONE;
        colors[1].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo pass{VK_STRUCTURE_TYPE_RENDERING_INFO};
        pass.renderArea.extent = m_Extent;
        pass.layerCount = 1;
        pass.colorAttachmentCount = 2;
        pass.pColorAttachments = colors;
        vkCmdBeginRendering(cmd, &pass);
        Viewport(cmd);

        auto remap = MODERN_DEVICE(vkCmdSetRenderingAttachmentLocations);
        VkRenderingAttachmentLocationInfo slots{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_LOCATION_INFO};
        slots.colorAttachmentCount = 2;
        slots.pColorAttachmentLocations = m_First;
        remap(cmd, &slots);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Geometry);
        const Push geometryParams = Params();
        vkCmdPushConstants(cmd, m_FirstLayout, VK_SHADER_STAGE_ALL, 0, sizeof(geometryParams), &geometryParams);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        VkMemoryBarrier2 memory{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        memory.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        memory.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        memory.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        memory.dstAccessMask = VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT;
        VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dependency.dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;
        dependency.memoryBarrierCount = 1;
        dependency.pMemoryBarriers = &memory;
        vkCmdPipelineBarrier2(cmd, &dependency);

        slots.pColorAttachmentLocations = m_Second;
        remap(cmd, &slots);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Light);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_SecondLayout, 0, 1, &m_Table, 0, nullptr);
        const Push lightParams = Params();
        vkCmdPushConstants(cmd, m_SecondLayout, VK_SHADER_STAGE_ALL, 0, sizeof(lightParams), &lightParams);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
        m_Stats = "2 draws / 1 rendering scope";
    }

private:
    Texture*                        m_Gbuffer = nullptr;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipelineLayout                m_FirstLayout = VK_NULL_HANDLE;
    VkPipelineLayout                m_SecondLayout = VK_NULL_HANDLE;
    VkPipeline                      m_Geometry = VK_NULL_HANDLE;
    VkPipeline                      m_Light = VK_NULL_HANDLE;
    uint32                          m_First[2] = {0, VK_ATTACHMENT_UNUSED};
    uint32                          m_Second[2] = {VK_ATTACHMENT_UNUSED, 0};
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<LocalReadDemo>(cmdLine);
}
