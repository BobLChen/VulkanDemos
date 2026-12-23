#include "../common/modern/Lab.h"

using namespace modern;

// 先选丢弃矩形的并集或补集，再启用中心的排除裁剪。用跨区域的连续图案判断边界。
class DiscardRegionsDemo final : public Lab
{
public:
    explicit DiscardRegionsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "131  /  Discard Regions", "VK_EXT_discard_rectangles / NV_scissor_exclusive",
              "Keep windows\0Cut windows\0Cut center\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_discard_rectangles");
        deviceExtensions.push_back("VK_NV_scissor_exclusive");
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
        VkPhysicalDeviceExclusiveScissorFeaturesNV supportedExclude = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXCLUSIVE_SCISSOR_FEATURES_NV};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedExclude;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedExclude.exclusiveScissor)
        {
            return "exclusiveScissor";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Exclude.exclusiveScissor = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Exclude;
        m_Exclude.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        m_Layout = Layout();
        GraphicsPipelineState pipelineState;
        const VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR,
            VK_DYNAMIC_STATE_DISCARD_RECTANGLE_EXT, VK_DYNAMIC_STATE_DISCARD_RECTANGLE_ENABLE_EXT,
            VK_DYNAMIC_STATE_DISCARD_RECTANGLE_MODE_EXT, VK_DYNAMIC_STATE_EXCLUSIVE_SCISSOR_NV,
            VK_DYNAMIC_STATE_EXCLUSIVE_SCISSOR_ENABLE_NV};
        pipelineState.dynamic.dynamicStateCount = uint32(sizeof(dynamicStates) / sizeof(dynamicStates[0]));
        pipelineState.dynamic.pDynamicStates = dynamicStates;
        VkPipelineDiscardRectangleStateCreateInfoEXT discard{
            VK_STRUCTURE_TYPE_PIPELINE_DISCARD_RECTANGLE_STATE_CREATE_INFO_EXT};
        discard.discardRectangleCount = 2;
        pipelineState.rendering.pNext = &discard;
        VkPipelineViewportExclusiveScissorStateCreateInfoNV scissor{
            VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_EXCLUSIVE_SCISSOR_STATE_CREATE_INFO_NV};
        scissor.exclusiveScissorCount = 1;
        pipelineState.viewport.pNext = &scissor;

        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("131_DiscardRegions/Scene.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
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

        const int w = m_Extent.width, h = m_Extent.height;
        const uint32 width = uint32(w * (.14f + .19f * m_Value)), height = uint32(.56f * h);
        VkRect2D holes[] = {{{w / 4 - int(width / 2), int(.22f * h)}, {width, height}},
            {{3 * w / 4 - int(width / 2), int(.22f * h)}, {width, height}}};
        VkRect2D center = {{w / 2 - int(width / 2), int(.22f * h)}, {width, height}};
        MODERN_DEVICE(vkCmdSetDiscardRectangleEnableEXT)(cmd, m_Mode != 2);
        MODERN_DEVICE(vkCmdSetDiscardRectangleModeEXT)(cmd,
            m_Mode == 0 ? VK_DISCARD_RECTANGLE_MODE_INCLUSIVE_EXT : VK_DISCARD_RECTANGLE_MODE_EXCLUSIVE_EXT);
        MODERN_DEVICE(vkCmdSetDiscardRectangleEXT)(cmd, 0, 2, holes);
        VkBool32 enable = m_Mode == 2;
        MODERN_DEVICE(vkCmdSetExclusiveScissorEnableNV)(cmd, 0, 1, &enable);
        MODERN_DEVICE(vkCmdSetExclusiveScissorNV)(cmd, 0, 1, &center);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
    }

private:
    VkPhysicalDeviceExclusiveScissorFeaturesNV m_Exclude{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXCLUSIVE_SCISSOR_FEATURES_NV};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<DiscardRegionsDemo>(cmdLine);
}
