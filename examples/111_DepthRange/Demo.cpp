#include "../common/modern/Lab.h"

using namespace modern;

// 先比较两条管线的深度钳制范围，再看动态偏移。相同的几何输入使覆盖像素数可以直接比较。
class DepthRangeDemo final : public Lab
{
public:
    explicit DepthRangeDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "111  /  Depth Range", "Depth clamp range / depth bias control",
              "Viewport clamp\0Custom clamp\0Bias\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        for (const auto& arg : cmdLine)
        {
            if (arg == "--predecessor")
            {
                m_Ext = true;
            }
        }
        deviceExtensions.push_back(m_Ext ? "VK_EXT_depth_clamp_zero_one" : "VK_KHR_depth_clamp_zero_one");
        deviceExtensions.push_back("VK_EXT_depth_clamp_control");
        deviceExtensions.push_back("VK_EXT_depth_bias_control");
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
        VkPhysicalDeviceDepthClampZeroOneFeaturesKHR supportedZero = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_ZERO_ONE_FEATURES_KHR};
        VkPhysicalDeviceDepthClampControlFeaturesEXT supportedClamp = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_CONTROL_FEATURES_EXT};
        VkPhysicalDeviceDepthBiasControlFeaturesEXT supportedBias = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_BIAS_CONTROL_FEATURES_EXT};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedZero;
        supportedZero.pNext = &supportedClamp;
        supportedClamp.pNext = &supportedBias;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supported.features.depthClamp)
        {
            return "depthClamp";
        }
        if (!supportedZero.depthClampZeroOne)
        {
            return "depthClampZeroOne";
        }
        if (!supportedClamp.depthClampControl)
        {
            return "depthClampControl";
        }
        if (!supportedBias.depthBiasControl)
        {
            return "depthBiasControl";
        }
        if (!supportedBias.leastRepresentableValueForceUnormRepresentation)
        {
            return "leastRepresentableValueForceUnormRepresentation";
        }
        if (!supportedBias.depthBiasExact)
        {
            return "depthBiasExact";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_DeviceFeatures.features.depthClamp = VK_TRUE;
        m_Zero.depthClampZeroOne = VK_TRUE;
        m_Clamp.depthClampControl = VK_TRUE;
        m_Bias.depthBiasControl = VK_TRUE;
        m_Bias.leastRepresentableValueForceUnormRepresentation = VK_TRUE;
        m_Bias.depthBiasExact = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Zero;
        m_Zero.pNext = &m_Clamp;
        m_Clamp.pNext = &m_Bias;
        m_Bias.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual bool CheckResult() override
    {
        m_Coverage[m_Mode] = m_ChangedPixels;
        if (!m_Coverage[0] || !m_Coverage[1] || !m_Coverage[2])
        {
            return true;
        }
        return m_Coverage[1] > m_Coverage[0] && m_Coverage[0] > m_Coverage[2];
    }

    virtual void Build() override
    {
        m_Depth = NewImage(VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, m_Extent,
            VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        m_Layout = Layout();
        GraphicsPipelineState pipelineState;
        const VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR,
            VK_DYNAMIC_STATE_DEPTH_BIAS};
        pipelineState.dynamic.dynamicStateCount = uint32(sizeof(dynamicStates) / sizeof(dynamicStates[0]));
        pipelineState.dynamic.pDynamicStates = dynamicStates;
        VkPipelineViewportDepthClampControlCreateInfoEXT ranges{
            VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_DEPTH_CLAMP_CONTROL_CREATE_INFO_EXT};
        ranges.depthClampMode = VK_DEPTH_CLAMP_MODE_VIEWPORT_RANGE_EXT;
        pipelineState.viewport.pNext = &ranges;
        pipelineState.rendering.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT;
        pipelineState.depthStencil.depthTestEnable = VK_TRUE;
        pipelineState.depthStencil.depthWriteEnable = VK_TRUE;
        pipelineState.rasterization.depthClampEnable = pipelineState.rasterization.depthBiasEnable = true;

        pipelineState.stages[0].module = Module("106_ClipVolumes/Ribbons.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("111_DepthRange/Depth.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
        const VkDepthClampRangeEXT range{.15f, .58f};
        ranges.depthClampMode = VK_DEPTH_CLAMP_MODE_USER_DEFINED_RANGE_EXT;
        ranges.pDepthClampRange = &range;

        pipelineState.stages[0].module = Module("106_ClipVolumes/Ribbons.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("111_DepthRange/Depth.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Bounded));
        Own(m_Bounded);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        Transition(cmd, m_Depth->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            VK_IMAGE_ASPECT_DEPTH_BIT);
        VkRenderingAttachmentInfo color{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        color.imageView = m_Canvas->imageView;
        color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        color.clearValue.color = {{.014f, .025f, .06f, 1.f}};
        VkRenderingAttachmentInfo z{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        z.imageView = m_Depth->imageView;
        z.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        z.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        z.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        z.clearValue.depthStencil = {.65f, 0};
        VkRenderingInfo render{VK_STRUCTURE_TYPE_RENDERING_INFO};
        render.renderArea.extent = m_Extent;
        render.layerCount = render.colorAttachmentCount = 1;
        render.pColorAttachments = &color;
        render.pDepthAttachment = &z;
        vkCmdBeginRendering(cmd, &render);
        Viewport(cmd);
        VkDepthBiasRepresentationInfoEXT representation{VK_STRUCTURE_TYPE_DEPTH_BIAS_REPRESENTATION_INFO_EXT};
        representation.depthBiasRepresentation =
            VK_DEPTH_BIAS_REPRESENTATION_LEAST_REPRESENTABLE_VALUE_FORCE_UNORM_EXT;
        representation.depthBiasExact = VK_TRUE;
        VkDepthBiasInfoEXT offset{VK_STRUCTURE_TYPE_DEPTH_BIAS_INFO_EXT, &representation};
        offset.depthBiasConstantFactor = m_Mode == 2 ? 2300000.f : 0.f;
        MODERN_DEVICE(vkCmdSetDepthBias2EXT)(cmd, &offset);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Mode == 1 ? m_Bounded : m_Pipeline);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 6, 28, 0, 0);

        vkCmdEndRendering(cmd);
        m_Stats = std::string(m_Ext ? "EXT" : "KHR") + " / D32 / less than 0.65";
    }

private:
    VkPhysicalDeviceDepthClampZeroOneFeaturesKHR m_Zero{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_ZERO_ONE_FEATURES_KHR};
    VkPhysicalDeviceDepthClampControlFeaturesEXT m_Clamp{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_CONTROL_FEATURES_EXT};
    VkPhysicalDeviceDepthBiasControlFeaturesEXT m_Bias{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_BIAS_CONTROL_FEATURES_EXT};
    bool                            m_Ext = false;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkPipeline                      m_Bounded = VK_NULL_HANDLE;
    Texture*                        m_Depth = nullptr;
    uint32                          m_Coverage[3] = {};
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<DepthRangeDemo>(cmdLine);
}
