#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

// 分别追踪亮度和色度平面。转换对象同时连接图像视图与采样器，布局中固定对应的不可变采样器。
class PlanarColorDemo final : public Images
{
public:
    explicit PlanarColorDemo(const std::vector<std::string>& cmdLine)
        : Images(cmdLine, "98  /  Planar Color", "Y′CbCr 4:4:4 / maintenance4", "BT.601\0BT.709\0BT.2020\0", 3)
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
        VkPhysicalDeviceVulkan11Features supportedVulkan11 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedVulkan11;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan11.samplerYcbcrConversion)
        {
            return "samplerYcbcrConversion";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan11.samplerYcbcrConversion = VK_TRUE;
        return nullptr;
    }

    static constexpr uint32 n = 256;

    virtual void Build() override
    {
        constexpr auto format = VK_FORMAT_G8_B8R8_2PLANE_444_UNORM;
        VkFormatProperties3 features{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3};
        VkFormatProperties2 props{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2, &features};
        MODERN_INSTANCE(vkGetPhysicalDeviceFormatProperties2)(m_Gpu, format, &props);
        if (!(features.optimalTilingFeatures & VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT))
        {
            throw std::runtime_error("No 4:4:4 sampling");
        }
        VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        info.imageType = VK_IMAGE_TYPE_2D;
        info.format = format;
        info.extent = {n, n, 1};
        info.mipLevels = info.arrayLayers = 1;
        info.samples = VK_SAMPLE_COUNT_1_BIT;
        info.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        VkDeviceImageMemoryRequirements requirements{VK_STRUCTURE_TYPE_DEVICE_IMAGE_MEMORY_REQUIREMENTS};
        requirements.pCreateInfo = &info;
        VkMemoryRequirements2 bytes{VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2};
        MODERN_DEVICE(vkGetDeviceImageMemoryRequirements)(m_Device, &requirements, &bytes);
        m_Stats = "2 full planes / " + std::to_string(bytes.memoryRequirements.size / 1024) + " KB";
        m_Image = CreateImage(info);
        std::vector<uint8> data(n * n * 3);
        for (uint32 y = 0; y < n; ++y)
        {
            for (uint32 x = 0; x < n; ++x)
            {
                const int i = y * n + x;
                data[i] = uint8(88 + (x / 32 % 2) * 29 + (y / 32 % 2) * 34);
                data[n * n + i * 2] = uint8(x);
                data[n * n + i * 2 + 1] = uint8(y);
            }
        }
        m_Source = NewBuffer(data.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, data.data());
        const VkSamplerYcbcrModelConversion models[] = {VK_SAMPLER_YCBCR_MODEL_CONVERSION_YCBCR_601,
            VK_SAMPLER_YCBCR_MODEL_CONVERSION_YCBCR_709, VK_SAMPLER_YCBCR_MODEL_CONVERSION_YCBCR_2020};
        for (int i = 0; i < 3; ++i)
        {
            VkSamplerYcbcrConversionCreateInfo c{VK_STRUCTURE_TYPE_SAMPLER_YCBCR_CONVERSION_CREATE_INFO};
            c.format = format;
            c.ycbcrModel = models[i];
            c.xChromaOffset = c.yChromaOffset =
                (features.optimalTilingFeatures & VK_FORMAT_FEATURE_2_MIDPOINT_CHROMA_SAMPLES_BIT)
                    ? VK_CHROMA_LOCATION_MIDPOINT
                    : VK_CHROMA_LOCATION_COSITED_EVEN;
            VkSamplerYcbcrConversion conv;
            MODERN_CHECK(MODERN_DEVICE(vkCreateSamplerYcbcrConversion)(m_Device, &c, nullptr, &conv));
            Defer(
                [this, conv]()
                {
                    MODERN_DEVICE(vkDestroySamplerYcbcrConversion)(m_Device, conv, nullptr);
                });
            VkSamplerYcbcrConversionInfo ci{VK_STRUCTURE_TYPE_SAMPLER_YCBCR_CONVERSION_INFO, nullptr, conv};
            VkSamplerCreateInfo samplerInfo{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO, &ci};
            samplerInfo.addressModeU = samplerInfo.addressModeV = samplerInfo.addressModeW =
                VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
            auto sampler = Sampler(samplerInfo);
            auto view = View(m_Image, format, VK_IMAGE_VIEW_TYPE_2D, &ci);
            auto set = SetLayout(
                {{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, &sampler}});
            m_Tables[i] = Allocate(set, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 3}});
            WriteView(m_Tables[i], 0, view, sampler);
            m_Layouts[i] = Layout({set});

            GraphicsPipelineState passesState;
            passesState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
            passesState.stages[1].module = Module("98_PlanarColor/Chroma.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
            passesState.pipeline.layout = m_Layouts[i];
            MODERN_CHECK(vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &passesState.pipeline, nullptr,
                &m_Passes[i]));
            Own(m_Passes[i]);
        }
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        if (m_Frame == 0)
        {
            Transition(cmd, m_Image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            VkBufferImageCopy planes[2] = {};
            for (uint32 i = 0; i < 2; ++i)
            {
                planes[i].bufferOffset = n * n * i;
                planes[i].imageSubresource = {
                    VkImageAspectFlags(i ? VK_IMAGE_ASPECT_PLANE_1_BIT : VK_IMAGE_ASPECT_PLANE_0_BIT), 0, 0, 1};
                planes[i].imageExtent = {n, n, 1};
            }
            vkCmdCopyBufferToImage(cmd, m_Source->buffer, m_Image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 2, planes);
            Transition(cmd, m_Image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        }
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

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Passes[m_Mode]);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Layouts[m_Mode], 0, 1, &m_Tables[m_Mode], 0,
            nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layouts[m_Mode], VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
    }

private:
    VkImage                         m_Image = VK_NULL_HANDLE;
    Buffer*                         m_Source = nullptr;
    VkPipelineLayout                m_Layouts[3] = {};
    VkPipeline                      m_Passes[3] = {};
    VkDescriptorSet                 m_Tables[3] = {};
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<PlanarColorDemo>(cmdLine);
}
