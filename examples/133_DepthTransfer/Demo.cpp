#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

// 从线性颜色图生成高度，保存写入结果，再把颜色方面复制到深度方面。留意格式与布局约束。
class DepthTransferDemo final : public Images
{
public:
    explicit DepthTransferDemo(const std::vector<std::string>& cmdLine)
        : Images(cmdLine, "133  /  Depth Transfer", "KHR_maintenance8 / NV_linear_color_attachment",
              "Depth\0Contours\0Slope\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_maintenance8");
        deviceExtensions.push_back("VK_NV_linear_color_attachment");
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
        VkPhysicalDeviceMaintenance8FeaturesKHR supportedMaintenance = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_8_FEATURES_KHR};
        VkPhysicalDeviceLinearColorAttachmentFeaturesNV supportedLinear = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINEAR_COLOR_ATTACHMENT_FEATURES_NV};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedMaintenance;
        supportedMaintenance.pNext = &supportedLinear;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedMaintenance.maintenance8)
        {
            return "maintenance8";
        }
        if (!supportedLinear.linearColorAttachment)
        {
            return "linearColorAttachment";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Maintenance.maintenance8 = VK_TRUE;
        m_Linear.linearColorAttachment = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Maintenance;
        m_Maintenance.pNext = &m_Linear;
        m_Linear.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        VkFormatProperties3 fmt{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3};
        VkFormatProperties2 props{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2, &fmt};
        MODERN_INSTANCE(vkGetPhysicalDeviceFormatProperties2)(m_Gpu, VK_FORMAT_R32_SFLOAT, &props);
        if (!(fmt.linearTilingFeatures & VK_FORMAT_FEATURE_2_LINEAR_COLOR_ATTACHMENT_BIT_NV))
        {
            throw std::runtime_error("R32_SFLOAT linear color not supported");
        }
        VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        info.imageType = VK_IMAGE_TYPE_2D;
        info.format = VK_FORMAT_R32_SFLOAT;
        info.extent = {m_Extent.width, m_Extent.height, 1};
        info.mipLevels = info.arrayLayers = 1;
        info.samples = VK_SAMPLE_COUNT_1_BIT;
        info.tiling = VK_IMAGE_TILING_LINEAR;
        info.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        m_Height = CreateImage(info);
        m_View = View(m_Height, info.format, VK_IMAGE_VIEW_TYPE_2D);
        VkImageSubresource layer{VK_IMAGE_ASPECT_COLOR_BIT, 0, 0};
        VkSubresourceLayout sub{};
        vkGetImageSubresourceLayout(m_Device, m_Height, &layer, &sub);
        m_Stats = "Linear pitch " + std::to_string(sub.rowPitch) + " B / D32";
        m_Depth = NewImage(VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
            m_Extent, VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        auto table = SetLayout({{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT}});
        m_Set = Allocate(table, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1}});
        VkSamplerCreateInfo sample{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        WriteView(m_Set, 0, m_Depth->imageView, Sampler(sample));
        m_GenerateLayout = Layout();
        m_DisplayLayout = Layout({table});
        GraphicsPipelineState pipelineState;
        pipelineState.colorFormat = info.format;

        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("133_DepthTransfer/Height.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_GenerateLayout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Generate));
        Own(m_Generate);

        GraphicsPipelineState displayState;
        displayState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        displayState.stages[1].module = Module("133_DepthTransfer/Inspect.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        displayState.pipeline.layout = m_DisplayLayout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &displayState.pipeline, nullptr, &m_Display));
        Own(m_Display);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        Transition(cmd, m_Height, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo target{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        target.imageView = m_View;
        target.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        target.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        target.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo pass{VK_STRUCTURE_TYPE_RENDERING_INFO};
        pass.renderArea.extent = m_Extent;
        pass.layerCount = 1;
        pass.colorAttachmentCount = 1;
        pass.pColorAttachments = &target;
        vkCmdBeginRendering(cmd, &pass);
        Viewport(cmd);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Generate);
        const Push generateParams = Params();
        vkCmdPushConstants(cmd, m_GenerateLayout, VK_SHADER_STAGE_ALL, 0, sizeof(generateParams), &generateParams);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
        Transition(cmd, m_Height, target.imageLayout, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        Transition(cmd, m_Depth->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_IMAGE_ASPECT_DEPTH_BIT);
        VkImageCopy copy{};
        copy.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        copy.dstSubresource = {VK_IMAGE_ASPECT_DEPTH_BIT, 0, 0, 1};
        copy.extent = {m_Extent.width, m_Extent.height, 1};
        vkCmdCopyImage(cmd, m_Height, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, m_Depth->image,
            VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &copy);
        Transition(cmd, m_Depth->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_ASPECT_DEPTH_BIT);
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
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_DisplayLayout, 0, 1, &m_Set, 0, nullptr);
        const Push displayParams = Params();
        vkCmdPushConstants(cmd, m_DisplayLayout, VK_SHADER_STAGE_ALL, 0, sizeof(displayParams), &displayParams);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
    }

private:
    VkPhysicalDeviceMaintenance8FeaturesKHR m_Maintenance{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_8_FEATURES_KHR};
    VkPhysicalDeviceLinearColorAttachmentFeaturesNV m_Linear{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINEAR_COLOR_ATTACHMENT_FEATURES_NV};
    VkPipelineLayout                m_GenerateLayout = VK_NULL_HANDLE;
    VkPipelineLayout                m_DisplayLayout = VK_NULL_HANDLE;
    VkPipeline                      m_Generate = VK_NULL_HANDLE;
    VkPipeline                      m_Display = VK_NULL_HANDLE;
    VkImage                         m_Height = VK_NULL_HANDLE;
    VkImageView                     m_View = VK_NULL_HANDLE;
    Texture*                        m_Depth = nullptr;
    VkDescriptorSet                 m_Set = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<DepthTransferDemo>(cmdLine);
}
