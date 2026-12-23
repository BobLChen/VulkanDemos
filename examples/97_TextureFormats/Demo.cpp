#include "../common/modern/Lab.h"

using namespace modern;

// 比较各格式上传所需的字节数。手机端按 ASTC 压缩块填充，
// 桌面端把颜色打包为 16 位纹素。
class TextureFormatsDemo final : public Lab
{
public:
    explicit TextureFormatsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "97  /  Texture Formats", "Format features 2 / A4R4G4B4 / ASTC HDR",
              "RGBA8\0RGBA4444\0Third format\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
#if !PLATFORM_ANDROID
        apiVersion = VK_API_VERSION_1_4;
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
        supported.pNext = &supportedVulkan13;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan13.textureCompressionASTC_HDR)
        {
            return "textureCompressionASTC_HDR";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan13.textureCompressionASTC_HDR = VK_TRUE;
        return nullptr;
#else
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan13Features supportedVulkan13 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceVulkan14Features supportedVulkan14 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedVulkan14;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan14.maintenance5)
        {
            return "maintenance5";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan14.maintenance5 = VK_TRUE;
        return nullptr;
#endif
    }

    struct Sample
    {
        VkFormat format;
        const char* name;
        Texture* tex;
        Buffer* stage;
        VkDescriptorSet set;
    };

    Sample m_Samples[3] = {{VK_FORMAT_R8G8B8A8_UNORM, "RGBA8"}, {VK_FORMAT_A4R4G4B4_UNORM_PACK16, "A4R4G4B4"},
#if PLATFORM_ANDROID
        {VK_FORMAT_ASTC_4x4_SFLOAT_BLOCK, "ASTC HDR 4x4"}
#else
        {VK_FORMAT_A1B5G5R5_UNORM_PACK16, "A1B5G5R5"}
#endif
    };
    static constexpr uint32 n = 256;

    virtual void Build() override
    {
        auto binding =
            SetLayout({{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
        for (int i = 0; i < 3; ++i)
        {
            auto& s = m_Samples[i];
            VkFormatProperties3 f{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3};
            VkFormatProperties2 format{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2, &f};
            MODERN_INSTANCE(vkGetPhysicalDeviceFormatProperties2)(m_Gpu, s.format, &format);
            constexpr auto need = VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT;
            if ((f.optimalTilingFeatures & need) != need)
            {
                throw std::runtime_error(s.name);
            }
            s.tex = NewImage(s.format, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, {n, n});
            const bool hdr = s.format == VK_FORMAT_ASTC_4x4_SFLOAT_BLOCK;
            const int bytes = hdr ? 1 : i == 0 ? 4 : 2;
            s.stage = NewBuffer(n * n * bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
            MODERN_CHECK(s.stage->Map());
            auto* out = static_cast<uint16*>(s.stage->mapped);
            // A constant-colour HDR ASTC block stores four binary16 components.
            const int side = hdr ? n / 4 : n;
            for (int y = 0; y < side; ++y)
            {
                for (int x = 0; x < side; ++x)
                {
                    uint32 r = x * 256 / side, g = y * 256 / side, b = 255 - ((r + g) / 2);
                    if (hdr)
                    {
                        *out++ = 0xfffc;
                        *out++ = 0xffff;
                        *out++ = 0xffff;
                        *out++ = 0xffff;
                        for (uint32 c : {r, g, b})
                        {
                            *out++ = uint16(0x3000 + c * 16);
                        }
                        *out++ = 0x3c00;
                    }
                    else if (i == 0)
                    {
                        *out++ = uint16(r | g << 8);
                        *out++ = uint16(b | 0xff00);
                    }
                    else if (i == 1)
                    {
                        *out++ = uint16(0xf000 | (r >> 4) << 8 | (g >> 4) << 4 | b >> 4);
                    }
                    else
                    {
                        *out++ = uint16(0x8000 | (b >> 3) << 10 | (g >> 3) << 5 | r >> 3);
                    }
                }
            }
            s.set = Allocate(binding, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1}});
            WriteImage(s.set, 0, s.tex, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        }
        m_Layout = Layout({binding});

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("97_TextureFormats/Palette.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        if (!m_Frame)
        {
            for (const auto& s : m_Samples)
            {
                Transition(cmd, s.tex->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                VkBufferImageCopy2 region{VK_STRUCTURE_TYPE_BUFFER_IMAGE_COPY_2};
                region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
                region.imageExtent = {n, n, 1};
                VkCopyBufferToImageInfo2 copy{VK_STRUCTURE_TYPE_COPY_BUFFER_TO_IMAGE_INFO_2};
                copy.srcBuffer = s.stage->buffer;
                copy.dstImage = s.tex->image;
                copy.dstImageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
                copy.regionCount = 1;
                copy.pRegions = &region;
                MODERN_DEVICE(vkCmdCopyBufferToImage2)(cmd, &copy);
                Transition(cmd, s.tex->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            }
        }
        const auto& s = m_Samples[m_Mode];
        m_Stats = std::string(s.name) + " / " + std::to_string(s.stage->size / 1024) + " KB";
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
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Layout, 0, 1, &s.set, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
    }

private:
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<TextureFormatsDemo>(cmdLine);
}
