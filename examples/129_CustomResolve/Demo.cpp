#include "../common/modern/Lab.h"

using namespace modern;

// 对照源管线的四个样本与解析管线的单样本输出。在同一渲染区间内建立按像素划分的读取依赖。
class CustomResolveDemo final : public Lab
{
public:
    explicit CustomResolveDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "129  /  Custom Resolve", "VK_EXT_custom_resolve / unused attachments",
              "Mean\0Brightest\0Sample spread\0", 3)
    {
        apiVersion = VK_API_VERSION_1_4;
        deviceExtensions.push_back("VK_EXT_custom_resolve");
        deviceExtensions.push_back("VK_EXT_dynamic_rendering_unused_attachments");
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
        VkPhysicalDeviceCustomResolveFeaturesEXT supportedCustom = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUSTOM_RESOLVE_FEATURES_EXT};
        VkPhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT supportedUnused = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_UNUSED_ATTACHMENTS_FEATURES_EXT};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedVulkan14;
        supportedVulkan14.pNext = &supportedCustom;
        supportedCustom.pNext = &supportedUnused;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan14.dynamicRenderingLocalRead)
        {
            return "dynamicRenderingLocalRead";
        }
        if (!supported.features.sampleRateShading)
        {
            return "sampleRateShading";
        }
        if (!supportedCustom.customResolve)
        {
            return "customResolve";
        }
        if (!supportedUnused.dynamicRenderingUnusedAttachments)
        {
            return "dynamicRenderingUnusedAttachments";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan14.dynamicRenderingLocalRead = VK_TRUE;
        m_DeviceFeatures.features.sampleRateShading = VK_TRUE;
        m_Custom.customResolve = VK_TRUE;
        m_Unused.dynamicRenderingUnusedAttachments = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Custom;
        m_Custom.pNext = &m_Unused;
        m_Unused.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        constexpr auto format = VK_FORMAT_R8G8B8A8_UNORM;
        m_Ms = NewImage(format, VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, m_Extent,
            VK_SAMPLE_COUNT_4_BIT);
        auto table = SetLayout({{0, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1, VK_SHADER_STAGE_FRAGMENT_BIT}});
        m_Set = Allocate(table, {{VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1}});
        WriteImage(m_Set, 0, m_Ms, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, VK_IMAGE_LAYOUT_RENDERING_LOCAL_READ);
        m_SourceLayout = Layout();
        m_ResolveLayout = Layout({table});

        // Slot 1 is declared in the pipeline but left unbound at render time.
        GraphicsPipelineState pipelineState;
        const VkFormat colorFormats[2] = {format, format};
        pipelineState.rendering.colorAttachmentCount = 2;
        pipelineState.rendering.pColorAttachmentFormats = colorFormats;
        const VkPipelineColorBlendAttachmentState colorBlends[] = {pipelineState.colorBlend,
            pipelineState.colorBlend};
        pipelineState.blend.attachmentCount = 2;
        pipelineState.blend.pAttachments = colorBlends;
        pipelineState.multisample.rasterizationSamples = VK_SAMPLE_COUNT_4_BIT;

        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("129_CustomResolve/Samples.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_SourceLayout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Source));
        Own(m_Source);
        const VkFormat formats[] = {format, VK_FORMAT_UNDEFINED};
        VkCustomResolveCreateInfoEXT info{VK_STRUCTURE_TYPE_CUSTOM_RESOLVE_CREATE_INFO_EXT};
        info.customResolve = VK_TRUE;
        info.colorAttachmentCount = 2;
        info.pColorAttachmentFormats = formats;
        pipelineState.rendering.pNext = &info;
        pipelineState.multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("129_CustomResolve/Combine.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_ResolveLayout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Resolve));
        Own(m_Resolve);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        Transition(cmd, m_Ms->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_RENDERING_LOCAL_READ);
        VkRenderingAttachmentInfo colors[2]{};
        colors[0].sType = colors[1].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        colors[0].imageView = m_Ms->imageView;
        colors[0].imageLayout = VK_IMAGE_LAYOUT_RENDERING_LOCAL_READ;
        colors[0].resolveMode = VK_RESOLVE_MODE_CUSTOM_BIT_EXT;
        colors[0].resolveImageView = m_Canvas->imageView;
        colors[0].resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colors[0].loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        colors[0].storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        VkRenderingInfo pass{VK_STRUCTURE_TYPE_RENDERING_INFO};
        pass.flags = VK_RENDERING_CUSTOM_RESOLVE_BIT_EXT;
        pass.renderArea.extent = m_Extent;
        pass.layerCount = 1;
        pass.colorAttachmentCount = 2;
        pass.pColorAttachments = colors;
        vkCmdBeginRendering(cmd, &pass);
        Viewport(cmd);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Source);
        const Push sourceParams = Params();
        vkCmdPushConstants(cmd, m_SourceLayout, VK_SHADER_STAGE_ALL, 0, sizeof(sourceParams), &sourceParams);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        VkMemoryBarrier2 memory{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        memory.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        memory.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        memory.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        memory.dstAccessMask = VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT;
        VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dep.dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;
        dep.memoryBarrierCount = 1;
        dep.pMemoryBarriers = &memory;
        vkCmdPipelineBarrier2(cmd, &dep);
        MODERN_DEVICE(vkCmdBeginCustomResolveEXT)(cmd, nullptr);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Resolve);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_ResolveLayout, 0, 1, &m_Set, 0, nullptr);
        const Push resolveParams = Params();
        vkCmdPushConstants(cmd, m_ResolveLayout, VK_SHADER_STAGE_ALL, 0, sizeof(resolveParams), &resolveParams);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
        m_Stats = "4 samples to 1 / slot 1 unbound";
    }

private:
    VkPhysicalDeviceCustomResolveFeaturesEXT m_Custom{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUSTOM_RESOLVE_FEATURES_EXT};
    VkPhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT m_Unused{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_UNUSED_ATTACHMENTS_FEATURES_EXT};
    VkPipelineLayout                m_SourceLayout = VK_NULL_HANDLE;
    VkPipelineLayout                m_ResolveLayout = VK_NULL_HANDLE;
    VkPipeline                      m_Source = VK_NULL_HANDLE;
    VkPipeline                      m_Resolve = VK_NULL_HANDLE;
    Texture*                        m_Ms = nullptr;
    VkDescriptorSet                 m_Set = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<CustomResolveDemo>(cmdLine);
}
