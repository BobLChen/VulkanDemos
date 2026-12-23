#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

// 同一张带多级纹理的图像创建三个视图。着色器始终请求 LOD 0，
// 观察各视图怎样限制最低级别。
class MinimumLodDemo final : public Images
{
public:
    explicit MinimumLodDemo(const std::vector<std::string>& cmdLine)
        : Images(cmdLine, "107  /  Minimum Lod", "VK_EXT_image_view_min_lod", "All levels\0LOD 2.5\0LOD 5\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_image_view_min_lod");
#if !PLATFORM_ANDROID
        deviceExtensions.push_back("VK_EXT_custom_border_color");
        deviceExtensions.push_back("VK_EXT_border_color_swizzle");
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
        VkPhysicalDeviceImageViewMinLodFeaturesEXT supportedLod = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_VIEW_MIN_LOD_FEATURES_EXT};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedLod;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedLod.minLod)
        {
            return "minLod";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Lod.minLod = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Lod;
        m_Lod.pNext = &m_Vulkan13;
        return nullptr;
#else
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan13Features supportedVulkan13 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceImageViewMinLodFeaturesEXT supportedLod = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_VIEW_MIN_LOD_FEATURES_EXT};
        VkPhysicalDeviceBorderColorSwizzleFeaturesEXT supportedBorder = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BORDER_COLOR_SWIZZLE_FEATURES_EXT};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedLod;
        supportedLod.pNext = &supportedBorder;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedLod.minLod)
        {
            return "minLod";
        }
        if (!supportedBorder.borderColorSwizzle)
        {
            return "borderColorSwizzle";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Lod.minLod = VK_TRUE;
        m_Border.borderColorSwizzle = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Lod;
        m_Lod.pNext = &m_Border;
        m_Border.pNext = &m_Vulkan13;
        return nullptr;
#endif
    }

    virtual void Build() override
    {
        std::vector<uint8> bytes(256 * 256 * 4);
        for (int y = 0; y < 256; ++y)
        {
            for (int x = 0; x < 256; ++x)
            {
                auto* p = bytes.data() + 4 * (y * 256 + x);
                const int frequency = 1 << ((x / 64) + (y / 128));
                const bool checker = (x / frequency + y / frequency) % 2;
                p[0] = checker ? 246 : 24;
                p[1] = checker ? 97 : 196;
                p[2] = checker ? 39 : 227;
                p[3] = 255;
            }
        }
        std::unique_ptr<vk_demo::DVKCommandBuffer> upload(
            vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool));
        auto* tex = Texture::Create2D(bytes.data(), uint32(bytes.size()), VK_FORMAT_R8G8B8A8_UNORM, 256, 256,
            m_VulkanDevice, upload.get());
        Defer(
            [tex]()
            {
                delete tex;
            });
        auto set =
            SetLayout({{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
        VkSamplerCreateInfo settings{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        settings.addressModeU = settings.addressModeV = settings.addressModeW =
            VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
        settings.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
        settings.maxLod = float(tex->mipLevels - 1);
        settings.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
#if !PLATFORM_ANDROID
        VkSamplerBorderColorComponentMappingCreateInfoEXT map{
            VK_STRUCTURE_TYPE_SAMPLER_BORDER_COLOR_COMPONENT_MAPPING_CREATE_INFO_EXT};
        map.components = {VK_COMPONENT_SWIZZLE_ZERO, VK_COMPONENT_SWIZZLE_G, VK_COMPONENT_SWIZZLE_B,
            VK_COMPONENT_SWIZZLE_A};
        settings.pNext = &map;
#endif
        const auto sampler = Sampler(settings);
        for (int i = 0; i < 3; ++i)
        {
            VkImageViewMinLodCreateInfoEXT minimum{VK_STRUCTURE_TYPE_IMAGE_VIEW_MIN_LOD_CREATE_INFO_EXT};
            minimum.minLod = float(i) * 2.5f;
            auto view = View(tex->image, tex->format, VK_IMAGE_VIEW_TYPE_2D, &minimum, uint32(tex->mipLevels));
            m_Views[i] = Allocate(set, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1}});
            WriteView(m_Views[i], 0, view, sampler);
        }
        m_Layout = Layout({set});

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("107_MinimumLod/Mips.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
        m_Stats = "One mip chain / 3 image views";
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
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Layout, 0, 1, &m_Views[m_Mode], 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
    }

private:
#if !PLATFORM_ANDROID
    VkPhysicalDeviceBorderColorSwizzleFeaturesEXT m_Border{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BORDER_COLOR_SWIZZLE_FEATURES_EXT};
#endif
    VkPhysicalDeviceImageViewMinLodFeaturesEXT m_Lod{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_VIEW_MIN_LOD_FEATURES_EXT};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Views[3] = {};
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<MinimumLodDemo>(cmdLine);
}
