#include "../common/modern/Lab.h"

using namespace modern;

// 四个相邻片元组成一个投票单元。比较任意成员通过和全员通过，就能找出只覆盖部分成员的边界。
class QuadControlDemo final : public Lab
{
public:
    explicit QuadControlDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "117  /  Quad Control", "Quad control / maximal reconvergence",
              "Coverage\0Any\0Mixed only\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_shader_maximal_reconvergence");
        deviceExtensions.push_back("VK_KHR_shader_quad_control");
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
        VkPhysicalDeviceShaderMaximalReconvergenceFeaturesKHR supportedConverge = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MAXIMAL_RECONVERGENCE_FEATURES_KHR};
        VkPhysicalDeviceShaderQuadControlFeaturesKHR supportedQuads = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_QUAD_CONTROL_FEATURES_KHR};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedConverge;
        supportedConverge.pNext = &supportedQuads;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedConverge.shaderMaximalReconvergence)
        {
            return "shaderMaximalReconvergence";
        }
        if (!supportedQuads.shaderQuadControl)
        {
            return "shaderQuadControl";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Converge.shaderMaximalReconvergence = VK_TRUE;
        m_Quads.shaderQuadControl = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Converge;
        m_Converge.pNext = &m_Quads;
        m_Quads.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        m_Layout = Layout();

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("117_QuadControl/Scene.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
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

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
    }

private:
    VkPhysicalDeviceShaderMaximalReconvergenceFeaturesKHR m_Converge{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MAXIMAL_RECONVERGENCE_FEATURES_KHR};
    VkPhysicalDeviceShaderQuadControlFeaturesKHR m_Quads{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_QUAD_CONTROL_FEATURES_KHR};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<QuadControlDemo>(cmdLine);
}
