#include "../common/modern/Lab.h"

using namespace modern;

// 固定越界顶点，分别改裁剪空间约定、深度裁剪和深度钳制。观察哪些片元能到达片元阶段。
class ClipVolumesDemo final : public Lab
{
public:
    explicit ClipVolumesDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "106  /  Clip Volumes", "VK_EXT_depth_clip_control / depth clip enable",
              "Vulkan [0,1]\0Signed [-1,1]\0Clamp\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_depth_clip_control");
        deviceExtensions.push_back("VK_EXT_depth_clip_enable");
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
        VkPhysicalDeviceDepthClipControlFeaturesEXT supportedClip = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLIP_CONTROL_FEATURES_EXT};
        VkPhysicalDeviceDepthClipEnableFeaturesEXT supportedEnable = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLIP_ENABLE_FEATURES_EXT};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedClip;
        supportedClip.pNext = &supportedEnable;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supported.features.depthClamp)
        {
            return "depthClamp";
        }
        if (!supportedClip.depthClipControl)
        {
            return "depthClipControl";
        }
        if (!supportedEnable.depthClipEnable)
        {
            return "depthClipEnable";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_DeviceFeatures.features.depthClamp = VK_TRUE;
        m_Clip.depthClipControl = VK_TRUE;
        m_Enable.depthClipEnable = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Clip;
        m_Clip.pNext = &m_Enable;
        m_Enable.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        m_Layout = Layout();
        GraphicsPipelineState pipelineState;
        VkPipelineViewportDepthClipControlCreateInfoEXT coords{
            VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_DEPTH_CLIP_CONTROL_CREATE_INFO_EXT};
        VkPipelineRasterizationDepthClipStateCreateInfoEXT clipState{
            VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_DEPTH_CLIP_STATE_CREATE_INFO_EXT};
        pipelineState.viewport.pNext = &coords;
        pipelineState.rasterization.pNext = &clipState;
        for (int i = 0; i < 3; ++i)
        {
            pipelineState.rasterization.depthClampEnable = i == 2;
            coords.negativeOneToOne = i == 1;
            clipState.depthClipEnable = i != 2;

            pipelineState.stages[0].module = Module("106_ClipVolumes/Ribbons.vert", VK_SHADER_STAGE_VERTEX_BIT);
            pipelineState.stages[1].module = Module("106_ClipVolumes/Ribbons.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
            pipelineState.pipeline.layout = m_Layout;
            MODERN_CHECK(vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr,
                &m_Pipelines[i]));
            Own(m_Pipelines[i]);
        }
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

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipelines[m_Mode]);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 6, 28, 0, 0);

        vkCmdEndRendering(cmd);
        m_Stats = m_Mode == 2 ? "Clamp, clipping disabled" : "Clip before rasterization";
    }

private:
    VkPhysicalDeviceDepthClipControlFeaturesEXT m_Clip{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLIP_CONTROL_FEATURES_EXT};
    VkPhysicalDeviceDepthClipEnableFeaturesEXT m_Enable{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLIP_ENABLE_FEATURES_EXT};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipelines[3] = {};
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<ClipVolumesDemo>(cmdLine);
}
