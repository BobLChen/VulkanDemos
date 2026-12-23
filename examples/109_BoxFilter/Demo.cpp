#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

class BoxFilter final : public Images
{
public:
    explicit BoxFilter(const std::vector<std::string>& args)
        : Images(args, "109  /  Box Filter", "Box filter / tile properties",
              "1 x 1\0" "4 x 4\0" "8 x 8\0", 3)
    {
#if PLATFORM_ANDROID
        Extension("VK_QCOM_image_processing");
        Extension("VK_QCOM_tile_properties");
        profile.Attach(filter);
        profile.Attach(tile);
        profile.Need(filter.textureBoxFilter,"textureBoxFilter");
        profile.Need(tile.tileProperties,"tileProperties");
#endif
    }

#if PLATFORM_ANDROID
    VkPhysicalDeviceImageProcessingFeaturesQCOM filter{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_PROCESSING_FEATURES_QCOM};
    VkPhysicalDeviceTilePropertiesFeaturesQCOM tile{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TILE_PROPERTIES_FEATURES_QCOM};
#endif
    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkDescriptorSet table;

    void Build() override
    {
        std::vector<uint8> bytes(256*256*4);
        for (int y=0; y<256; ++y) for (int x=0; x<256; ++x) {
            auto* p = bytes.data()+4*(y*256+x);
            const int frequency=1<<((x/64)+(y/128));
            const bool checker=(x/frequency+y/frequency)%2;
            p[0]=checker ? 246 : 24;
            p[1]=checker ? 97 : 196;
            p[2]=checker ? 39 : 227;
            p[3]=255;
        }
        std::unique_ptr<vk_demo::DVKCommandBuffer> upload(vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool));
        auto* tex=Texture::Create2D(bytes.data(), uint32(bytes.size()), VK_FORMAT_R8G8B8A8_UNORM,
                                    256, 256, m_VulkanDevice, upload.get());
        Defer([tex]() { delete tex; });
        VkSamplerCreateInfo info{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        info.addressModeU = info.addressModeV = info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
#if PLATFORM_ANDROID
        auto limit = Properties<VkPhysicalDeviceImageProcessingPropertiesQCOM>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_PROCESSING_PROPERTIES_QCOM).maxBoxFilterBlockSize;
        if (limit.width < 8 || limit.height < 8) throw std::runtime_error("8 x 8 filter unavailable");
        VkFormatProperties3 f{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3};
        VkFormatProperties2 props{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2, &f};
        MODERN_INSTANCE(vkGetPhysicalDeviceFormatProperties2)(gpu, tex->format, &props);
        if (!(f.optimalTilingFeatures & VK_FORMAT_FEATURE_2_BOX_FILTER_SAMPLED_BIT_QCOM))
            throw std::runtime_error("RGBA8 QCOM box filter unsupported");
        info.flags = VK_SAMPLER_CREATE_IMAGE_PROCESSING_BIT_QCOM;
        const char* fragment = "109_BoxFilter/Qcom.frag";
#else
        const char* fragment = "109_BoxFilter/Reference.frag";
        stats = "Reference / explicit texel average";
#endif
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
        table = Allocate(set, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1}});
        WriteView(table, 0, tex->descriptorInfo.imageView, Sampler(info));
        layout = Layout({set});
        pipeline = Graphics(layout, "73_DynamicRendering/Screen.vert", fragment);
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo color{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        color.imageView = canvas->descriptorInfo.imageView;
        color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo pass{VK_STRUCTURE_TYPE_RENDERING_INFO};
        pass.renderArea.extent = extent;
        pass.layerCount = pass.colorAttachmentCount = 1;
        pass.pColorAttachments = &color;
#if PLATFORM_ANDROID
        if (!frame) {
            VkTilePropertiesQCOM props{VK_STRUCTURE_TYPE_TILE_PROPERTIES_QCOM};
            MODERN_CHECK(MODERN_DEVICE(vkGetDynamicRenderingTilePropertiesQCOM)(m_Device, &pass, &props));
            stats = "QCOM box / tile " + std::to_string(props.tileSize.width) + " x " +
                    std::to_string(props.tileSize.height);
        }
#endif
        beginRendering(cmd, &pass);
        Viewport(cmd);
        Draw(cmd, pipeline, layout, 3, 1, table);
        End(cmd);
    }
};

MODERN_DEMO(BoxFilter)
