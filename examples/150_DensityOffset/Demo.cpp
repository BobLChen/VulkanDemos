#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

// 先对齐密度图的偏移步长和边缘余量，再提交偏移。手机使用扩展路径，桌面绘制参考图。
class DensityOffsetDemo final : public Images
{
public:
    explicit DensityOffsetDemo(const std::vector<std::string>& cmdLine)
        : Images(cmdLine, "150  /  Density Offset", "QCOM_fragment_density_map_offset",
              "Center\0Negative X\0Positive X\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
#if PLATFORM_ANDROID
        deviceExtensions.push_back("VK_EXT_fragment_density_map");
        deviceExtensions.push_back("VK_QCOM_fragment_density_map_offset");
#endif
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
#if PLATFORM_ANDROID
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan13Features supportedVulkan13 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceFragmentDensityMapFeaturesEXT supportedDensity = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_FEATURES_EXT};
        VkPhysicalDeviceFragmentDensityMapOffsetFeaturesQCOM supportedMove = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_OFFSET_FEATURES_QCOM};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedDensity;
        supportedDensity.pNext = &supportedMove;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedDensity.fragmentDensityMap)
        {
            return "fragmentDensityMap";
        }
        if (!supportedMove.fragmentDensityMapOffset)
        {
            return "fragmentDensityMapOffset";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Density.fragmentDensityMap = VK_TRUE;
        m_Move.fragmentDensityMapOffset = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Density;
        m_Density.pNext = &m_Move;
        m_Move.pNext = &m_Vulkan13;
        return nullptr;
#else
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan13Features supportedVulkan13 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        supported.pNext = &supportedVulkan13;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        return nullptr;
#endif
    }

#if PLATFORM_ANDROID

    void Density()
    {
        auto limits = Properties<VkPhysicalDeviceFragmentDensityMapPropertiesEXT>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_PROPERTIES_EXT);
        auto unit = limits.minFragmentDensityTexelSize;
        auto snap = Properties<VkPhysicalDeviceFragmentDensityMapOffsetPropertiesQCOM>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_OFFSET_PROPERTIES_QCOM)
                        .fragmentDensityOffsetGranularity;
        if (!unit.width || !unit.height || !snap.width)
        {
            throw std::runtime_error("Invalid density granularity");
        }
        const uint32 w = (m_Extent.width + unit.width - 1) / unit.width;
        const uint32 h = (m_Extent.height + unit.height - 1) / unit.height;
        m_Step = int(snap.width * (1 + m_Extent.width / (6 * snap.width)));
        const uint32 pad = (uint32(m_Step) + unit.width - 1) / unit.width;
        const uint32 width = w + 2 * pad;
        std::vector<uint8> values(width * h * 2);
        for (uint32 y = 0; y < h; ++y)
        {
            for (uint32 x = 0; x < width; ++x)
            {
                float u = (float(x) + .5f - float(width) * .5f) / w, v = (float(y) + .5f) / h - .5f;
                float pipelineState = u * u + v * v * .32f;
                uint8 rate = pipelineState < .02f ? 255 : pipelineState < .058f ? 128 : 64;
                values[(y * width + x) * 2] = values[(y * width + x) * 2 + 1] = rate;
            }
        }
        VkImageCreateInfo image{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        image.flags = VK_IMAGE_CREATE_FRAGMENT_DENSITY_MAP_OFFSET_BIT_QCOM;
        image.imageType = VK_IMAGE_TYPE_2D;
        image.format = VK_FORMAT_R8G8_UNORM;
        image.extent = {width, h, 1};
        image.mipLevels = image.arrayLayers = 1;
        image.samples = VK_SAMPLE_COUNT_1_BIT;
        image.usage = VK_IMAGE_USAGE_FRAGMENT_DENSITY_MAP_BIT_EXT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        auto map = CreateImage(image);
        auto densityView = View(map, image.format, VK_IMAGE_VIEW_TYPE_2D);
        auto* staging = NewBuffer(values.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, values.data());
        std::unique_ptr<vk_demo::DVKCommandBuffer> upload(
            vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool));
        upload->Begin();
        Transition(upload->cmdBuffer, map, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkBufferImageCopy area{};
        area.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        area.imageExtent = image.extent;
        vkCmdCopyBufferToImage(upload->cmdBuffer, staging->buffer, map, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1,
            &area);
        Transition(upload->cmdBuffer, map, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_IMAGE_LAYOUT_FRAGMENT_DENSITY_MAP_OPTIMAL_EXT);
        upload->Submit();

        image.format = VK_FORMAT_R8G8B8A8_UNORM;
        image.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        image.flags |= VK_IMAGE_CREATE_SUBSAMPLED_BIT_EXT;
        image.extent = {m_Extent.width, m_Extent.height, 1};
        m_Target = CreateImage(image);
        auto colorView = View(m_Target, image.format, VK_IMAGE_VIEW_TYPE_2D);
        VkAttachmentDescription attachments[2]{};
        for (auto& a : attachments)
        {
            a.samples = VK_SAMPLE_COUNT_1_BIT;
            a.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            a.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        }
        attachments[0].format = image.format;
        attachments[0].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        attachments[0].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        attachments[0].initialLayout = attachments[0].finalLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        attachments[1].format = VK_FORMAT_R8G8_UNORM;
        attachments[1].loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
        attachments[1].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[1].initialLayout = attachments[1].finalLayout =
            VK_IMAGE_LAYOUT_FRAGMENT_DENSITY_MAP_OPTIMAL_EXT;
        VkAttachmentReference color{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkRenderPassFragmentDensityMapCreateInfoEXT fdm{
            VK_STRUCTURE_TYPE_RENDER_PASS_FRAGMENT_DENSITY_MAP_CREATE_INFO_EXT};
        fdm.fragmentDensityMapAttachment = {1, VK_IMAGE_LAYOUT_FRAGMENT_DENSITY_MAP_OPTIMAL_EXT};
        VkSubpassDescription sub{};
        sub.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        sub.colorAttachmentCount = 1;
        sub.pColorAttachments = &color;
        VkRenderPassCreateInfo create{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO, &fdm};
        create.attachmentCount = 2;
        create.pAttachments = attachments;
        create.subpassCount = 1;
        create.pSubpasses = &sub;
        MODERN_CHECK(vkCreateRenderPass(m_Device, &create, nullptr, &m_Pass));
        Defer(
            [this]()
            {
                vkDestroyRenderPass(m_Device, m_Pass, nullptr);
            });
        VkImageView views[] = {colorView, densityView};
        VkFramebufferCreateInfo fb{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fb.renderPass = m_Pass;
        fb.width = m_Extent.width;
        fb.height = m_Extent.height;
        fb.layers = 1;
        fb.attachmentCount = 2;
        fb.pAttachments = views;
        MODERN_CHECK(vkCreateFramebuffer(m_Device, &fb, nullptr, &m_Framebuffer));
        Defer(
            [this]()
            {
                vkDestroyFramebuffer(m_Device, m_Framebuffer, nullptr);
            });
        GraphicsPipelineState pipelineState;
        pipelineState.pipeline.renderPass = m_Pass;
        pipelineState.pipeline.pNext = nullptr;
        m_First = Layout();

        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("150_DensityOffset/Rate.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_First;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pattern));
        Own(m_Pattern);
        VkSamplerCreateInfo sampler{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        sampler.flags = VK_SAMPLER_CREATE_SUBSAMPLED_BIT_EXT;
        sampler.magFilter = sampler.minFilter = VK_FILTER_LINEAR;
        sampler.addressModeU = sampler.addressModeV = sampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        auto texture = Sampler(sampler);
        auto set = SetLayout(
            {{ 0,
                VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                1,
                VK_SHADER_STAGE_FRAGMENT_BIT,
                &texture }});
        m_Table = Allocate(set, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1}});
        WriteView(m_Table, 0, colorView, texture);
        m_Layout = Layout({set});

        GraphicsPipelineState displayState;
        displayState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        displayState.stages[1].module = Module("150_DensityOffset/Display.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        displayState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &displayState.pipeline, nullptr, &m_Display));
        Own(m_Display);
    }
#endif

    virtual void Build() override
    {
#if PLATFORM_ANDROID
        Density();
#else
        m_Layout = Layout();

        GraphicsPipelineState displayState;
        displayState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        displayState.stages[1].module = Module("150_DensityOffset/Reference.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        displayState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &displayState.pipeline, nullptr, &m_Display));
        Own(m_Display);
        m_Stats = "Reference / density zones only";
#endif
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
#if PLATFORM_ANDROID
        VkOffset2D shift{m_Mode == 0 ? 0 : m_Mode == 1 ? -m_Step : m_Step, 0};
        Transition(cmd, m_Target, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderPassBeginInfo begin{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        begin.renderPass = m_Pass;
        begin.framebuffer = m_Framebuffer;
        begin.renderArea.extent = m_Extent;
        VkSubpassBeginInfo sub{VK_STRUCTURE_TYPE_SUBPASS_BEGIN_INFO};
        MODERN_DEVICE(vkCmdBeginRenderPass2)(cmd, &begin, &sub);
        Viewport(cmd);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pattern);
        const Push patternParams = Params();
        vkCmdPushConstants(cmd, m_First, VK_SHADER_STAGE_ALL, 0, sizeof(patternParams), &patternParams);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        VkSubpassFragmentDensityMapOffsetEndInfoQCOM info{
            VK_STRUCTURE_TYPE_SUBPASS_FRAGMENT_DENSITY_MAP_OFFSET_END_INFO_QCOM};
        info.fragmentDensityOffsetCount = 1;
        info.pFragmentDensityOffsets = &shift;
        VkSubpassEndInfo end{VK_STRUCTURE_TYPE_SUBPASS_END_INFO, &info};
        MODERN_DEVICE(vkCmdEndRenderPass2)(cmd, &end);
        Transition(cmd, m_Target, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        m_Stats = "QCOM offset " + std::to_string(shift.x) + " px";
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

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Display);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push displayParams = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(displayParams), &displayParams);
        vkCmdDraw(cmd, 3, 1, 0, 0);

#else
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

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Display);
        const Push displayParams = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(displayParams), &displayParams);
        vkCmdDraw(cmd, 3, 1, 0, 0);

#endif
        vkCmdEndRendering(cmd);
    }

private:
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Display = VK_NULL_HANDLE;
#if PLATFORM_ANDROID
    VkPhysicalDeviceFragmentDensityMapFeaturesEXT m_Density{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_FEATURES_EXT};
    VkPhysicalDeviceFragmentDensityMapOffsetFeaturesQCOM m_Move{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_OFFSET_FEATURES_QCOM};
    VkRenderPass                    m_Pass = VK_NULL_HANDLE;
    VkFramebuffer                   m_Framebuffer = VK_NULL_HANDLE;
    VkPipeline                      m_Pattern = VK_NULL_HANDLE;
    VkPipelineLayout                m_First = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkImage                         m_Target = VK_NULL_HANDLE;
    int                             m_Step = 0;
#endif
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<DensityOffsetDemo>(cmdLine);
}
