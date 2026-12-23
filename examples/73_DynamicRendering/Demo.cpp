#include "../common/modern/Lab.h"
#include <algorithm>

using namespace modern;

// 先看 EnableDeviceFeatures 里的 dynamicRendering，
// 再沿 CreateGraphicsPipeline 和 Record 对照格式与视图。
class DynamicRenderingDemo final : public Lab
{
public:
    explicit DynamicRenderingDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "73  /  Dynamic Rendering", "vkCmdBeginRendering / EndRendering",
              "Panorama\0Diptych\0Triptych\0", 3)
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
        supported.pNext = &supportedVulkan13;
        // Vulkan 1.3 的核心路径。设备报告支持后，还要在创建设备时主动开启此项。
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        // 引擎把这条启用链传给 VkDeviceCreateInfo::pNext。查询结果保留在局部变量中。
        m_DeviceFeatures.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        CreatePipelineLayout();
        CreateGraphicsPipeline();
    }

    void CreatePipelineLayout()
    {
        // Screen.vert 从顶点编号生成位置，只有 Sunset.frag 读取每个面板的常量。
        VkPushConstantRange range = {};
        range.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        range.offset = 0;
        range.size = sizeof(Push);

        VkPipelineLayoutCreateInfo createInfo = {};
        createInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        createInfo.pushConstantRangeCount = 1;
        createInfo.pPushConstantRanges = &range;
        MODERN_CHECK(vkCreatePipelineLayout(m_Device, &createInfo, nullptr, &m_Layout));
        Defer(
            [this]()
            {
                vkDestroyPipelineLayout(m_Device, m_Layout, nullptr);
            });
    }

    void CreateGraphicsPipeline()
    {
        VkPipelineShaderStageCreateInfo stages[2] = {};
        stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
        stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        stages[0].pName = "main";

        stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[1].module = Module("73_DynamicRendering/Sunset.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        stages[1].pName = "main";

        VkPipelineVertexInputStateCreateInfo vertexInput = {};
        vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        VkPipelineInputAssemblyStateCreateInfo assembly = {};
        assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

        VkPipelineRasterizationStateCreateInfo rasterization = {};
        rasterization.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterization.polygonMode = VK_POLYGON_MODE_FILL;
        rasterization.cullMode = VK_CULL_MODE_NONE;
        rasterization.lineWidth = 1.0f;

        VkPipelineMultisampleStateCreateInfo multisample = {};
        multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        VkPipelineColorBlendAttachmentState attachment = {};
        attachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
                                    VK_COLOR_COMPONENT_A_BIT;
        VkPipelineColorBlendStateCreateInfo blend = {};
        blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        blend.attachmentCount = 1;
        blend.pAttachments = &attachment;

        // 这里反复设置同一个视口。每画一格，就按该格的尺寸重新设置一次。
        VkPipelineViewportStateCreateInfo viewport = {};
        viewport.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewport.viewportCount = 1;
        viewport.scissorCount = 1;
        const VkDynamicState states[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo dynamic = {};
        dynamic.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamic.dynamicStateCount = 2;
        dynamic.pDynamicStates = states;

        // 创建管线时只约定附件格式。具体写入哪张图，留到 Record 里决定。
        const VkFormat colorFormat = m_Canvas->format;
        VkPipelineRenderingCreateInfo rendering = {};
        rendering.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachmentFormats = &colorFormat;

        VkGraphicsPipelineCreateInfo pipelineInfo = {};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.pNext = &rendering;
        pipelineInfo.renderPass = VK_NULL_HANDLE;
        pipelineInfo.layout = m_Layout;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = stages;
        pipelineInfo.pVertexInputState = &vertexInput;
        pipelineInfo.pInputAssemblyState = &assembly;
        pipelineInfo.pViewportState = &viewport;
        pipelineInfo.pRasterizationState = &rasterization;
        pipelineInfo.pMultisampleState = &multisample;
        pipelineInfo.pColorBlendState = &blend;
        pipelineInfo.pDynamicState = &dynamic;
        MODERN_CHECK(vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineInfo, nullptr, &m_Mountains));
        Defer(
            [this]()
            {
                vkDestroyPipeline(m_Device, m_Mountains, nullptr);
            });
    }

    void PrepareColorAttachment(VkCommandBuffer cmd)
    {
        // Profile::Check 已为公共帧循环启用 synchronization2，下面使用它记录布局转换。
        // 首帧没有旧内容。之后每帧都要等上一次窗口合成采样完这张图，再把它改作颜色附件。
        VkImageMemoryBarrier2 barrier = {};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2;
        if (m_CanvasLayout != VK_IMAGE_LAYOUT_UNDEFINED)
        {
            barrier.srcStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
            barrier.srcAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
        }
        barrier.dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        barrier.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        barrier.oldLayout = m_CanvasLayout;
        barrier.newLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = m_Canvas->image;
        barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};

        VkDependencyInfo dependency = {};
        dependency.sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO;
        dependency.imageMemoryBarrierCount = 1;
        dependency.pImageMemoryBarriers = &barrier;
        vkCmdPipelineBarrier2(cmd, &dependency);
        m_CanvasLayout = barrier.newLayout;
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        PrepareColorAttachment(cmd);

        // 当前视图的格式必须和 CreateGraphicsPipeline 中声明的格式一致。
        // CLEAR 对整个渲染区域只执行一次。STORE 保留结果，供后续窗口合成读取。
        VkRenderingAttachmentInfo color = {};
        color.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        color.imageView = m_Canvas->imageView;
        color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        color.clearValue.color = {{0.013f, 0.024f, 0.053f, 1.0f}};

        VkRenderingInfo rendering = {};
        rendering.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
        rendering.renderArea.extent = m_Extent;
        rendering.layerCount = 1;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachments = &color;

        vkCmdBeginRendering(cmd, &rendering);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Mountains);
        DrawPanels(cmd);
        vkCmdEndRendering(cmd);
        // Lab::Loop 接着把画布转换为回读或采样布局，再绘制界面。
    }

    void DrawPanels(VkCommandBuffer cmd)
    {
        // 窗口变小时也给每一格留出至少一个像素。
        if (m_Extent.width == 0 || m_Extent.height == 0)
        {
            return;
        }
        const uint32 panels = std::min(uint32(m_Mode + 1), m_Extent.width);
        const uint32 minSide = std::min(m_Extent.width / panels, m_Extent.height);
        const uint32 gap = m_Mode == 0 ? 0 : std::min(uint32(6 + m_Value * 13), (minSide - 1) / 2);
        for (uint32 i = 0; i < panels; ++i)
        {
            const uint32 left = m_Extent.width * i / panels + gap;
            const uint32 width = m_Extent.width * (i + 1) / panels - left - gap;
            const uint32 height = m_Extent.height - 2 * gap;
            VkViewport viewport = {float(left), float(gap), float(width), float(height), 0.0f, 1.0f};
            VkRect2D scissor = {{int32(left), int32(gap)}, {width, height}};
            vkCmdSetViewport(cmd, 0, 1, &viewport);
            vkCmdSetScissor(cmd, 0, 1, &scissor);

            Push params = Params();
            params.aspect = float(width) / float(height);
            params.data[0] = float(i);
            vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(params), &params);
            vkCmdDraw(cmd, 3, 1, 0, 0);
        }
    }

private:
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Mountains = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<DynamicRenderingDemo>(cmdLine);
}
