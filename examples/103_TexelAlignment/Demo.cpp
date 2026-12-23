#include "../common/modern/Lab.h"

using namespace modern;

class TexelAlignment final : public Lab
{
public:
    explicit TexelAlignment(const std::vector<std::string>& args)
        : Lab(args, "103  /  Texel Alignment", "texelBufferAlignment / non-semantic debug info",
              "Lookup\0Scanlines\0Contour\0", 3)
    {
    }


    VkDescriptorSet table;
    VkPipelineLayout layout;
    VkPipeline pipeline;

    void Build() override
    {
        const auto p = Properties<VkPhysicalDeviceVulkan13Properties>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_PROPERTIES);
        const VkDeviceSize offset = p.uniformTexelBufferOffsetSingleTexelAlignment ? 4 :
            std::max<VkDeviceSize>(4, p.uniformTexelBufferOffsetAlignmentBytes);
        std::vector<uint8> bytes(offset + 1024);
        for (int i = 0; i < 256; ++i) {
            auto* rgba = bytes.data() + offset + i*4;
            rgba[0] = uint8(i);
            rgba[1] = uint8(255 - std::abs(i-128)*1.9f);
            rgba[2] = uint8(255-i);
            rgba[3] = 255;
        }
        auto* palettes = NewBuffer(bytes.size(), VK_BUFFER_USAGE_UNIFORM_TEXEL_BUFFER_BIT, bytes.data());
        VkBufferViewCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_VIEW_CREATE_INFO};
        info.buffer = palettes->buffer;
        info.format = VK_FORMAT_R8G8B8A8_UNORM;
        info.offset = offset;
        info.range = 1024;
        VkBufferView view;
        MODERN_CHECK(vkCreateBufferView(m_Device, &info, nullptr, &view));
        Defer([this, view]() { vkDestroyBufferView(m_Device, view, nullptr); });
        auto binding = SetLayout({{0,VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr}});
        table = Allocate(binding, {{VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER,1}});
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet = table;
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER;
        write.pTexelBufferView = &view;
        vkUpdateDescriptorSets(m_Device, 1, &write, 0, nullptr);
        layout = Layout({binding});
        pipeline = Graphics(layout, "73_DynamicRendering/Screen.vert", "103_TexelAlignment/Curve.frag");
        stats = std::to_string(offset) + " byte offset / 256 texels";
    }

    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        Draw(cmd, pipeline, layout, 3, 1, table);
        End(cmd);
    }
};

MODERN_DEMO(TexelAlignment)
