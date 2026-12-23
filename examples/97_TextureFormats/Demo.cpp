#include "../common/modern/Lab.h"

using namespace modern;

class TextureFormats final : public Lab
{
public:
    explicit TextureFormats(const std::vector<std::string>& args)
        : Lab(args, "97  /  Texture Formats", "Format features 2 / A4R4G4B4 / ASTC HDR",
              "RGBA8\0RGBA4444\0Third format\0", 3)
    {
#if PLATFORM_ANDROID
        profile.Need(profile.v13.textureCompressionASTC_HDR, "textureCompressionASTC_HDR");
#else
        profile.Core14();
        profile.Need(profile.v14.maintenance5, "maintenance5");
#endif
    }

    struct Sample { VkFormat format; const char* name; Texture* tex; Buffer* stage; VkDescriptorSet set; };
    Sample samples[3] = {
        {VK_FORMAT_R8G8B8A8_UNORM, "RGBA8"},
        {VK_FORMAT_A4R4G4B4_UNORM_PACK16, "A4R4G4B4"},
#if PLATFORM_ANDROID
        {VK_FORMAT_ASTC_4x4_SFLOAT_BLOCK, "ASTC HDR 4x4"}
#else
        {VK_FORMAT_A1B5G5R5_UNORM_PACK16, "A1B5G5R5"}
#endif
    };
    static constexpr uint32 n = 256;
    VkPipelineLayout layout;
    VkPipeline pipeline;

    void Build() override
    {
        auto binding = SetLayout({{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
        for (int i = 0; i < 3; ++i) {
            auto& s = samples[i];
            VkFormatProperties3 f{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3};
            VkFormatProperties2 format{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2, &f};
            MODERN_INSTANCE(vkGetPhysicalDeviceFormatProperties2)(gpu, s.format, &format);
            constexpr auto need = VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT | VK_FORMAT_FEATURE_2_TRANSFER_DST_BIT;
            if ((f.optimalTilingFeatures & need) != need) throw std::runtime_error(s.name);
            s.tex = NewImage(s.format, VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, {n,n});
            const bool hdr = s.format == VK_FORMAT_ASTC_4x4_SFLOAT_BLOCK;
            const int bytes = hdr ? 1 : i == 0 ? 4 : 2;
            s.stage = NewBuffer(n * n * bytes, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
            MODERN_CHECK(s.stage->Map());
            auto* out = static_cast<uint16*>(s.stage->mapped);
            // A constant-colour HDR ASTC block stores four binary16 components.
            const int side = hdr ? n/4 : n;
            for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x) {
                uint32 r = x*256/side, g = y*256/side, b = 255-((r+g)/2);
                if (hdr) {
                    *out++ = 0xfffc;
                    *out++ = 0xffff;
                    *out++ = 0xffff;
                    *out++ = 0xffff;
                    for (uint32 c : {r,g,b}) *out++ = uint16(0x3000 + c*16);
                    *out++ = 0x3c00;
                } else if (i == 0) {
                    *out++ = uint16(r | g << 8);
                    *out++ = uint16(b | 0xff00);
                } else if (i == 1) {
                    *out++ = uint16(0xf000 | (r>>4)<<8 | (g>>4)<<4 | b>>4);
                } else {
                    *out++ = uint16(0x8000 | (b>>3)<<10 | (g>>3)<<5 | r>>3);
                }
            }
            s.set = Allocate(binding, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1}});
            WriteImage(s.set, 0, s.tex, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        }
        layout = Layout({binding});
        pipeline = Graphics(layout, "73_DynamicRendering/Screen.vert", "97_TextureFormats/Palette.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        if (!frame) for (const auto& s : samples) {
            Transition(cmd, s.tex->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            VkBufferImageCopy2 region{VK_STRUCTURE_TYPE_BUFFER_IMAGE_COPY_2};
            region.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
            region.imageExtent = {n,n,1};
            VkCopyBufferToImageInfo2 copy{VK_STRUCTURE_TYPE_COPY_BUFFER_TO_IMAGE_INFO_2};
            copy.srcBuffer = s.stage->buffer;
            copy.dstImage = s.tex->image;
            copy.dstImageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            copy.regionCount = 1;
            copy.pRegions = &region;
            MODERN_DEVICE(vkCmdCopyBufferToImage2)(cmd, &copy);
            Transition(cmd, s.tex->image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        }
        const auto& s = samples[mode];
        stats = std::string(s.name) + " / " + std::to_string(s.stage->size / 1024) + " KB";
        Begin(cmd);
        Draw(cmd, pipeline, layout, 3, 1, s.set);
        End(cmd);
    }
};

MODERN_DEMO(TextureFormats)
