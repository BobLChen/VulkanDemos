#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

class MinimumLod final : public Images
{
public:
    explicit MinimumLod(const std::vector<std::string>& args)
        : Images(args, "107  /  Minimum Lod", "VK_EXT_image_view_min_lod",
              "All levels\0LOD 2.5\0LOD 5\0", 3)
    {
        Extension("VK_EXT_image_view_min_lod");
        profile.Attach(lod);
        profile.Need(lod.minLod, "minLod");
#if !PLATFORM_ANDROID
        Extension("VK_EXT_custom_border_color");
        Extension("VK_EXT_border_color_swizzle");
        profile.Attach(border);
        profile.Need(border.borderColorSwizzle, "borderColorSwizzle");
#endif
    }

#if !PLATFORM_ANDROID
    VkPhysicalDeviceBorderColorSwizzleFeaturesEXT border{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BORDER_COLOR_SWIZZLE_FEATURES_EXT};
#endif
    VkPhysicalDeviceImageViewMinLodFeaturesEXT lod{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_VIEW_MIN_LOD_FEATURES_EXT};

    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkDescriptorSet views[3];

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
        auto set=SetLayout({{0,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr}});
        VkSamplerCreateInfo settings{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        settings.addressModeU=settings.addressModeV=settings.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
        settings.mipmapMode=VK_SAMPLER_MIPMAP_MODE_LINEAR;
        settings.maxLod=float(tex->mipLevels-1);
        settings.borderColor=VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;
#if !PLATFORM_ANDROID
        VkSamplerBorderColorComponentMappingCreateInfoEXT map{
            VK_STRUCTURE_TYPE_SAMPLER_BORDER_COLOR_COMPONENT_MAPPING_CREATE_INFO_EXT};
        map.components={VK_COMPONENT_SWIZZLE_ZERO,VK_COMPONENT_SWIZZLE_G,VK_COMPONENT_SWIZZLE_B,VK_COMPONENT_SWIZZLE_A};
        settings.pNext=&map;
#endif
        const auto sampler=Sampler(settings);
        for (int i=0; i<3; ++i) {
            VkImageViewMinLodCreateInfoEXT minimum{VK_STRUCTURE_TYPE_IMAGE_VIEW_MIN_LOD_CREATE_INFO_EXT};
            minimum.minLod=float(i)*2.5f;
            auto view=View(tex->image, tex->format, VK_IMAGE_VIEW_TYPE_2D, &minimum, uint32(tex->mipLevels));
            views[i]=Allocate(set, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1}});
            WriteView(views[i],0,view,sampler);
        }
        layout=Layout({set});
        pipeline=Graphics(layout,"73_DynamicRendering/Screen.vert","107_MinimumLod/Mips.frag");
        stats="One mip chain / 3 image views";
    }

    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        Draw(cmd,pipeline,layout,3,1,views[mode]);
        End(cmd);
    }
};

MODERN_DEMO(MinimumLod)
