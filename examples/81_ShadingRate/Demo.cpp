#include "../common/modern/Lab.h"

using namespace modern;

// 从设备返回的可用片段尺寸里选粗粒度档位。左右两次绘制使用同一个着色器，
// 裁剪矩形隔开两侧结果。
class ShadingRateDemo final : public Lab
{
public:
    explicit ShadingRateDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "81  /  Shading Rate", "VK_KHR_fragment_shading_rate", "1x1\0Coarse\0Compare\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_fragment_shading_rate");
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
        VkPhysicalDeviceFragmentShadingRateFeaturesKHR supportedRate = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_FEATURES_KHR};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedRate;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedRate.pipelineFragmentShadingRate)
        {
            return "pipelineFragmentShadingRate";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Rate.pipelineFragmentShadingRate = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Rate;
        m_Rate.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        auto rates = MODERN_INSTANCE(vkGetPhysicalDeviceFragmentShadingRatesKHR);
        uint32 count = 0;
        MODERN_CHECK(rates(m_Gpu, &count, nullptr));
        std::vector<VkPhysicalDeviceFragmentShadingRateKHR> list(count,
            {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_KHR});
        MODERN_CHECK(rates(m_Gpu, &count, list.data()));
        for (const auto& entry : list)
        {
            const auto s = entry.fragmentSize;
            if ((entry.sampleCounts & VK_SAMPLE_COUNT_1_BIT) &&
                s.width * s.height > m_Coarse.width * m_Coarse.height)
            {
                m_Coarse = s;
            }
        }
        if (m_Coarse.width * m_Coarse.height == 1)
        {
            throw std::runtime_error("No coarse shading rate");
        }
        m_Layout = Layout();
        GraphicsPipelineState pipelineState;
        const VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR,
            VK_DYNAMIC_STATE_FRAGMENT_SHADING_RATE_KHR};
        pipelineState.dynamic.dynamicStateCount = uint32(sizeof(dynamicStates) / sizeof(dynamicStates[0]));
        pipelineState.dynamic.pDynamicStates = dynamicStates;

        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("81_ShadingRate/Lens.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        const VkFragmentShadingRateCombinerOpKHR ops[2] = {VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR,
            VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR};
        auto setRate = MODERN_DEVICE(vkCmdSetFragmentShadingRateKHR);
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

        VkExtent2D fine{1, 1};
        const int parts = m_Mode == 2 ? 2 : 1;
        for (int i = 0; i < parts; ++i)
        {
            uint32 x = m_Extent.width * i / parts;
            VkRect2D clip = {{int(x), 0}, {m_Extent.width * (i + 1) / parts - x, m_Extent.height}};
            vkCmdSetScissor(cmd, 0, 1, &clip);
            setRate(cmd, m_Mode == 1 || i == 1 ? &m_Coarse : &fine, ops);

            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
            const Push params = Params();
            vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
            vkCmdDraw(cmd, 3, 1, 0, 0);
        }
        vkCmdEndRendering(cmd);
        m_Stats = "Fine 1x1 / coarse " + std::to_string(m_Coarse.width) + "x" + std::to_string(m_Coarse.height);
    }

private:
    VkPhysicalDeviceFragmentShadingRateFeaturesKHR m_Rate{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_FEATURES_KHR};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkExtent2D                      m_Coarse{1, 1};
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<ShadingRateDemo>(cmdLine);
}
