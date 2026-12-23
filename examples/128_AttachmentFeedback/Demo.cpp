#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

// 先写满底图，再把第二次绘制限制在右半边。采样坐标始终指向左半边，避免读写同一纹素。
class AttachmentFeedbackDemo final : public Images
{
public:
    explicit AttachmentFeedbackDemo(const std::vector<std::string>& cmdLine)
        : Images(cmdLine, "128  /  Attachment Feedback", "Attachment feedback loop / dynamic aspect",
              "Mirror\0Kaleidoscope\0Scan lines\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_attachment_feedback_loop_layout");
        deviceExtensions.push_back("VK_EXT_attachment_feedback_loop_dynamic_state");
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
        VkPhysicalDeviceAttachmentFeedbackLoopLayoutFeaturesEXT supportedLoop = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_FEATURES_EXT};
        VkPhysicalDeviceAttachmentFeedbackLoopDynamicStateFeaturesEXT supportedDynamic = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ATTACHMENT_FEEDBACK_LOOP_DYNAMIC_STATE_FEATURES_EXT};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedLoop;
        supportedLoop.pNext = &supportedDynamic;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedLoop.attachmentFeedbackLoopLayout)
        {
            return "attachmentFeedbackLoopLayout";
        }
        if (!supportedDynamic.attachmentFeedbackLoopDynamicState)
        {
            return "attachmentFeedbackLoopDynamicState";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Loop.attachmentFeedbackLoopLayout = VK_TRUE;
        m_Dynamic.attachmentFeedbackLoopDynamicState = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Loop;
        m_Loop.pNext = &m_Dynamic;
        m_Dynamic.pNext = &m_Vulkan13;
        return nullptr;
    }

    static constexpr auto layout = VK_IMAGE_LAYOUT_ATTACHMENT_FEEDBACK_LOOP_OPTIMAL_EXT;

    virtual void Build() override
    {
        m_Sheet = NewImage(VK_FORMAT_R8G8B8A8_UNORM,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT |
                VK_IMAGE_USAGE_ATTACHMENT_FEEDBACK_LOOP_BIT_EXT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
        auto table = SetLayout({{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT}});
        m_Set = Allocate(table, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1}});
        VkSamplerCreateInfo nearest{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        WriteView(m_Set, 0, m_Sheet->imageView, Sampler(nearest), layout);
        m_FirstLayout = Layout();
        m_SecondLayout = Layout({table});

        GraphicsPipelineState patternState;
        patternState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        patternState.stages[1].module = Module("128_AttachmentFeedback/Pattern.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        patternState.pipeline.layout = m_FirstLayout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &patternState.pipeline, nullptr, &m_Pattern));
        Own(m_Pattern);
        GraphicsPipelineState pipelineState;
        const VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR,
            VK_DYNAMIC_STATE_ATTACHMENT_FEEDBACK_LOOP_ENABLE_EXT};
        pipelineState.dynamic.dynamicStateCount = uint32(sizeof(dynamicStates) / sizeof(dynamicStates[0]));
        pipelineState.dynamic.pDynamicStates = dynamicStates;

        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("128_AttachmentFeedback/Fold.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_SecondLayout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Feedback));
        Own(m_Feedback);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        Transition(cmd, m_Sheet->image, VK_IMAGE_LAYOUT_UNDEFINED, layout);
        VkRenderingAttachmentInfo target{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        target.imageView = m_Sheet->imageView;
        target.imageLayout = layout;
        target.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        target.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo pass{VK_STRUCTURE_TYPE_RENDERING_INFO};
        pass.renderArea.extent = m_Extent;
        pass.layerCount = 1;
        pass.colorAttachmentCount = 1;
        pass.pColorAttachments = &target;
        vkCmdBeginRendering(cmd, &pass);
        Viewport(cmd);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pattern);
        const Push patternParams = Params();
        vkCmdPushConstants(cmd, m_FirstLayout, VK_SHADER_STAGE_ALL, 0, sizeof(patternParams), &patternParams);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);

        // No texel read by this draw is in its write region.
        Barrier(cmd, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT |
                VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
        target.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
        uint32 split = m_Extent.width / 2;
        pass.renderArea = {{int32(split), 0}, {m_Extent.width - split, m_Extent.height}};
        vkCmdBeginRendering(cmd, &pass);
        vkCmdSetScissor(cmd, 0, 1, &pass.renderArea);
        MODERN_DEVICE(vkCmdSetAttachmentFeedbackLoopEnableEXT)(cmd, VK_IMAGE_ASPECT_COLOR_BIT);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Feedback);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_SecondLayout, 0, 1, &m_Set, 0, nullptr);
        const Push feedbackParams = Params();
        vkCmdPushConstants(cmd, m_SecondLayout, VK_SHADER_STAGE_ALL, 0, sizeof(feedbackParams), &feedbackParams);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);

        Transition(cmd, m_Sheet->image, layout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkImageCopy region{};
        region.srcSubresource = region.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        region.extent = {m_Extent.width, m_Extent.height, 1};
        vkCmdCopyImage(cmd, m_Sheet->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, m_Canvas->image,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
        m_Stats = "Source left / feedback right";
    }

private:
    VkPhysicalDeviceAttachmentFeedbackLoopLayoutFeaturesEXT m_Loop{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_FEATURES_EXT};
    VkPhysicalDeviceAttachmentFeedbackLoopDynamicStateFeaturesEXT m_Dynamic{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ATTACHMENT_FEEDBACK_LOOP_DYNAMIC_STATE_FEATURES_EXT};
    VkPipelineLayout                m_FirstLayout = VK_NULL_HANDLE;
    VkPipelineLayout                m_SecondLayout = VK_NULL_HANDLE;
    VkPipeline                      m_Pattern = VK_NULL_HANDLE;
    VkPipeline                      m_Feedback = VK_NULL_HANDLE;
    Texture*                        m_Sheet = nullptr;
    VkDescriptorSet                 m_Set = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<AttachmentFeedbackDemo>(cmdLine);
}
