#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

class PlanarColor final : public Images
{
public:
    explicit PlanarColor(const std::vector<std::string>& args)
        : Images(args, "98  /  Planar Color", "Y′CbCr 4:4:4 / maintenance4",
              "BT.601\0BT.709\0BT.2020\0", 3)
    {
        profile.Need(profile.v11.samplerYcbcrConversion, "samplerYcbcrConversion");
    }


    static constexpr uint32 n = 256;
    VkImage image;
    Buffer* source;
    VkPipelineLayout layouts[3];
    VkPipeline passes[3];
    VkDescriptorSet tables[3];

    void Build() override
    {
        constexpr auto format = VK_FORMAT_G8_B8R8_2PLANE_444_UNORM;
        VkFormatProperties3 features{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3};
        VkFormatProperties2 props{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2, &features};
        MODERN_INSTANCE(vkGetPhysicalDeviceFormatProperties2)(gpu, format, &props);
        if (!(features.optimalTilingFeatures & VK_FORMAT_FEATURE_2_SAMPLED_IMAGE_BIT))
            throw std::runtime_error("No 4:4:4 sampling");
        VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        info.imageType = VK_IMAGE_TYPE_2D;
        info.format = format;
        info.extent = {n,n,1};
        info.mipLevels = info.arrayLayers = 1;
        info.samples = VK_SAMPLE_COUNT_1_BIT;
        info.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        VkDeviceImageMemoryRequirements requirements{VK_STRUCTURE_TYPE_DEVICE_IMAGE_MEMORY_REQUIREMENTS};
        requirements.pCreateInfo = &info;
        VkMemoryRequirements2 bytes{VK_STRUCTURE_TYPE_MEMORY_REQUIREMENTS_2};
        MODERN_DEVICE(vkGetDeviceImageMemoryRequirements)(m_Device, &requirements, &bytes);
        stats = "2 full planes / " + std::to_string(bytes.memoryRequirements.size/1024) + " KB";
        image = CreateImage(info);
        std::vector<uint8> data(n*n*3);
        for (uint32 y = 0; y < n; ++y) for (uint32 x = 0; x < n; ++x) {
            const int i = y*n+x;
            data[i] = uint8(88 + (x/32 % 2)*29 + (y/32 % 2)*34);
            data[n*n+i*2] = uint8(x);
            data[n*n+i*2+1] = uint8(y);
        }
        source = NewBuffer(data.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, data.data());
        const VkSamplerYcbcrModelConversion models[] = {VK_SAMPLER_YCBCR_MODEL_CONVERSION_YCBCR_601,
            VK_SAMPLER_YCBCR_MODEL_CONVERSION_YCBCR_709, VK_SAMPLER_YCBCR_MODEL_CONVERSION_YCBCR_2020};
        for (int i = 0; i < 3; ++i) {
            VkSamplerYcbcrConversionCreateInfo c{VK_STRUCTURE_TYPE_SAMPLER_YCBCR_CONVERSION_CREATE_INFO};
            c.format = format;
            c.ycbcrModel = models[i];
            c.xChromaOffset = c.yChromaOffset = (features.optimalTilingFeatures & VK_FORMAT_FEATURE_2_MIDPOINT_CHROMA_SAMPLES_BIT)
                ? VK_CHROMA_LOCATION_MIDPOINT : VK_CHROMA_LOCATION_COSITED_EVEN;
            VkSamplerYcbcrConversion conv;
            MODERN_CHECK(MODERN_DEVICE(vkCreateSamplerYcbcrConversion)(m_Device, &c, nullptr, &conv));
            Defer([this, conv]() { MODERN_DEVICE(vkDestroySamplerYcbcrConversion)(m_Device, conv, nullptr); });
            VkSamplerYcbcrConversionInfo ci{VK_STRUCTURE_TYPE_SAMPLER_YCBCR_CONVERSION_INFO, nullptr, conv};
            VkSamplerCreateInfo samplerInfo{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO, &ci};
            samplerInfo.addressModeU = samplerInfo.addressModeV = samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
            auto sampler = Sampler(samplerInfo);
            auto view = View(image, format, VK_IMAGE_VIEW_TYPE_2D, &ci);
            auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, &sampler}});
            tables[i] = Allocate(set, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 3}});
            WriteView(tables[i], 0, view, sampler);
            layouts[i] = Layout({set});
            passes[i] = Graphics(layouts[i], "73_DynamicRendering/Screen.vert", "98_PlanarColor/Chroma.frag");
        }
    }

    void Record(VkCommandBuffer cmd) override
    {
        if (frame == 0) {
            Transition(cmd, image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            VkBufferImageCopy planes[2] = {};
            for (uint32 i = 0; i < 2; ++i) {
                planes[i].bufferOffset = n*n*i;
                planes[i].imageSubresource = {VkImageAspectFlags(i ? VK_IMAGE_ASPECT_PLANE_1_BIT : VK_IMAGE_ASPECT_PLANE_0_BIT), 0,0,1};
                planes[i].imageExtent = {n,n,1};
            }
            vkCmdCopyBufferToImage(cmd, source->buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 2, planes);
            Transition(cmd, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        }
        Begin(cmd);
        Draw(cmd, passes[mode], layouts[mode], 3, 1, tables[mode]);
        End(cmd);
    }
};

MODERN_DEMO(PlanarColor)
