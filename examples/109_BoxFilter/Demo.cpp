#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

// 比较移动端窗口滤波和桌面逐项求平均。移动端额外查询当前渲染配置对应的图块尺寸。
class BoxFilterDemo final : public Images
{
public:
    explicit BoxFilterDemo(const std::vector<std::string>& cmdLine)
        : Images(cmdLine, "109  /  Box Filter", "Box filter / tile properties",
              "1 x 1\0"
              "4 x 4\0"
              "8 x 8\0",
              3)
    {
        apiVersion = VK_API_VERSION_1_3;
#if PLATFORM_ANDROID
        deviceExtensions.push_back("VK_QCOM_image_processing");
        deviceExtensions.push_back("VK_QCOM_tile_properties");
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
        VkPhysicalDeviceImageProcessingFeaturesQCOM supportedFilter = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_PROCESSING_FEATURES_QCOM};
        VkPhysicalDeviceTilePropertiesFeaturesQCOM supportedTile = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TILE_PROPERTIES_FEATURES_QCOM};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedFilter;
        supportedFilter.pNext = &supportedTile;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedFilter.textureBoxFilter)
        {
            return "textureBoxFilter";
        }
        if (!supportedTile.tileProperties)
        {
            return "tileProperties";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Filter.textureBoxFilter = VK_TRUE;
        m_Tile.tileProperties = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Filter;
        m_Filter.pNext = &m_Tile;
        m_Tile.pNext = &m_Vulkan13;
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
        VkSamplerCreateInfo info{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        info.addressModeU = info.addressModeV = info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
#if PLATFORM_ANDROID
        auto limit = Properties<VkPhysicalDeviceImageProcessingPropertiesQCOM>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_PROCESSING_PROPERTIES_QCOM)
                         .maxBoxFilterBlockSize;
        if (limit.width < 8 || limit.height < 8)
        {
            throw std::runtime_error("8 x 8 filter unavailable");
        }
        VkFormatProperties3 f{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3};
        VkFormatProperties2 props{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2, &f};
        MODERN_INSTANCE(vkGetPhysicalDeviceFormatProperties2)(m_Gpu, tex->format, &props);
        if (!(f.optimalTilingFeatures & VK_FORMAT_FEATURE_2_BOX_FILTER_SAMPLED_BIT_QCOM))
        {
            throw std::runtime_error("RGBA8 QCOM box filter unsupported");
        }
        info.flags = VK_SAMPLER_CREATE_IMAGE_PROCESSING_BIT_QCOM;
        const char* fragment = "109_BoxFilter/Qcom.frag";
#else
        const char* fragment = "109_BoxFilter/Reference.frag";
        m_Stats = "Reference / explicit texel average";
#endif
        auto set =
            SetLayout({{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
        m_Table = Allocate(set, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1}});
        WriteView(m_Table, 0, tex->descriptorInfo.imageView, Sampler(info));
        m_Layout = Layout({set});

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module(fragment, VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo color{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        color.imageView = m_Canvas->descriptorInfo.imageView;
        color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo pass{VK_STRUCTURE_TYPE_RENDERING_INFO};
        pass.renderArea.extent = m_Extent;
        pass.layerCount = pass.colorAttachmentCount = 1;
        pass.pColorAttachments = &color;
#if PLATFORM_ANDROID
        if (!m_Frame)
        {
            VkTilePropertiesQCOM props{VK_STRUCTURE_TYPE_TILE_PROPERTIES_QCOM};
            MODERN_CHECK(MODERN_DEVICE(vkGetDynamicRenderingTilePropertiesQCOM)(m_Device, &pass, &props));
            m_Stats = "QCOM box / tile " + std::to_string(props.tileSize.width) + " x " +
                      std::to_string(props.tileSize.height);
        }
#endif
        vkCmdBeginRendering(cmd, &pass);
        Viewport(cmd);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
    }

private:
#if PLATFORM_ANDROID
    VkPhysicalDeviceImageProcessingFeaturesQCOM m_Filter{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_PROCESSING_FEATURES_QCOM};
    VkPhysicalDeviceTilePropertiesFeaturesQCOM m_Tile{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TILE_PROPERTIES_FEATURES_QCOM};
#endif
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<BoxFilterDemo>(cmdLine);
}
