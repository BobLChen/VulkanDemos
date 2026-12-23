#include "../common/modern/Lab.h"

using namespace modern;

// 内联常量按字节占用描述符容量。比较布局的 32 字节、池的绑定预算和更新模板里的写入范围。
class InlineUniformDemo final : public Lab
{
public:
    explicit InlineUniformDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "88  /  Inline Uniform", "inlineUniformBlock / descriptor update template",
              "Dawn\0Dusk\0Infrared\0", 3)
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
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan13.inlineUniformBlock)
        {
            return "inlineUniformBlock";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan13.inlineUniformBlock = VK_TRUE;
        return nullptr;
    }

    virtual void Build() override
    {
        const VkDescriptorSetLayoutBinding descriptorBindings[] = {
            {0, VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK, 32, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}};
        VkDescriptorSetLayoutCreateInfo layoutInfo = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        layoutInfo.bindingCount = 1;
        layoutInfo.pBindings = descriptorBindings;
        VkDescriptorSetLayout set = VK_NULL_HANDLE;
        MODERN_CHECK(vkCreateDescriptorSetLayout(m_Device, &layoutInfo, nullptr, &set));
        Defer(
            [this, set]()
            {
                vkDestroyDescriptorSetLayout(m_Device, set, nullptr);
            });

        VkDescriptorPoolInlineUniformBlockCreateInfo blocks{
            VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_INLINE_UNIFORM_BLOCK_CREATE_INFO};
        blocks.maxInlineUniformBlockBindings = 1;
        VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK, 32};
        VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, &blocks};
        poolInfo.maxSets = poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes = &size;
        VkDescriptorPool pool;
        MODERN_CHECK(vkCreateDescriptorPool(m_Device, &poolInfo, nullptr, &pool));
        Defer(
            [this, pool]()
            {
                vkDestroyDescriptorPool(m_Device, pool, nullptr);
            });
        VkDescriptorSetAllocateInfo alloc{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        alloc.descriptorPool = pool;
        alloc.descriptorSetCount = 1;
        alloc.pSetLayouts = &set;
        MODERN_CHECK(vkAllocateDescriptorSets(m_Device, &alloc, &m_Table));
        VkDescriptorUpdateTemplateEntry entry{0, 0, 32, VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK, 0, 1};
        VkDescriptorUpdateTemplateCreateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_UPDATE_TEMPLATE_CREATE_INFO};
        info.descriptorUpdateEntryCount = 1;
        info.pDescriptorUpdateEntries = &entry;
        info.descriptorSetLayout = set;
        MODERN_CHECK(MODERN_DEVICE(vkCreateDescriptorUpdateTemplate)(m_Device, &info, nullptr, &m_Update));
        Defer(
            [this]()
            {
                MODERN_DEVICE(vkDestroyDescriptorUpdateTemplate)(m_Device, m_Update, nullptr);
            });
        m_Layout = Layout({set});

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("88_InlineUniform/Cloud.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        const float tones[3][8] = {{.06f, .22f, .49f, 0, 1, .74f, .42f, 0},
            {.13f, .06f, .32f, 0, .98f, .28f, .39f, 0}, {.01f, .08f, .17f, 0, .24f, .95f, .78f, 0}};
        MODERN_DEVICE(vkUpdateDescriptorSetWithTemplate)(m_Device, m_Table, m_Update, tones[m_Mode]);
        m_Stats = "32 inline bytes / 0 uniform buffers";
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
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
    }

private:
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkDescriptorUpdateTemplate      m_Update = VK_NULL_HANDLE;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<InlineUniformDemo>(cmdLine);
}
