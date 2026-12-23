#include "../common/modern/Lab.h"

using namespace modern;

class IndexedLines final : public Lab
{
public:
    explicit IndexedLines(const std::vector<std::string>& args)
        : Lab(args, "93  /  Indexed Lines", "Line rasterization / divisor / indexTypeUint8",
              "Bresenham\0Rectangle\0Shared tint\0", 3)
    {
#if PLATFORM_ANDROID
        Extension("VK_EXT_line_rasterization");
        Extension("VK_EXT_index_type_uint8");
        Extension("VK_EXT_vertex_attribute_divisor");
        profile.Attach(lines);
        profile.Attach(indices);
        profile.Attach(divisors);
        profile.Need(lines.rectangularLines, "rectangularLines");
        profile.Need(lines.bresenhamLines, "bresenhamLines");
        profile.Need(indices.indexTypeUint8, "indexTypeUint8");
        profile.Need(divisors.vertexAttributeInstanceRateDivisor, "vertexAttributeInstanceRateDivisor");
        profile.Need(divisors.vertexAttributeInstanceRateZeroDivisor, "vertexAttributeInstanceRateZeroDivisor");
#else
        profile.Core14();
        profile.Need(profile.v14.rectangularLines, "rectangularLines");
        profile.Need(profile.v14.bresenhamLines, "bresenhamLines");
        profile.Need(profile.v14.indexTypeUint8, "indexTypeUint8");
        profile.Need(profile.v14.vertexAttributeInstanceRateDivisor, "vertexAttributeInstanceRateDivisor");
        profile.Need(profile.v14.vertexAttributeInstanceRateZeroDivisor, "vertexAttributeInstanceRateZeroDivisor");
        profile.Need(profile.v14.maintenance5, "maintenance5");
#endif
    }

#if PLATFORM_ANDROID
    VkPhysicalDeviceLineRasterizationFeaturesEXT lines{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINE_RASTERIZATION_FEATURES_EXT};
    VkPhysicalDeviceIndexTypeUint8FeaturesEXT indices{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INDEX_TYPE_UINT8_FEATURES_EXT};
    VkPhysicalDeviceVertexAttributeDivisorFeaturesEXT divisors{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_DIVISOR_FEATURES_EXT};
#endif
    VkPipelineLayout layout;
    VkPipeline pipelines[3];
    Buffer *indexBuffer, *colors;

    void Build() override
    {
        uint8 path[129];
        for (int i = 0; i <= 128; ++i) path[i] = uint8(i % 128);
        indexBuffer = NewBuffer(sizeof(path), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, path);
        float tones[32];
        for (int i = 0; i < 32; ++i) tones[i] = float(i) / 32.f;
        colors = NewBuffer(sizeof(tones), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, tones);
        layout = Layout();
        Raster r;
        r.topology = VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
        r.bindings.push_back({0, sizeof(float), VK_VERTEX_INPUT_RATE_INSTANCE});
        r.attributes.push_back({0, 0, VK_FORMAT_R32_SFLOAT, 0});
        VkVertexInputBindingDivisorDescriptionEXT frequency{0, 4};
        VkPipelineVertexInputDivisorStateCreateInfoEXT divider{
            VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_DIVISOR_STATE_CREATE_INFO_EXT};
        divider.vertexBindingDivisorCount = 1;
        divider.pVertexBindingDivisors = &frequency;
        r.vertexNext = &divider;
        VkPipelineRasterizationLineStateCreateInfoEXT line{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_LINE_STATE_CREATE_INFO_EXT};
        r.rasterNext = &line;
        for (int i = 0; i < 3; ++i) {
            frequency.divisor = i == 2 ? 0 : 4;
            line.lineRasterizationMode = i == 0 ? VK_LINE_RASTERIZATION_MODE_BRESENHAM_EXT :
                                                   VK_LINE_RASTERIZATION_MODE_RECTANGULAR_EXT;
            pipelines[i] = Graphics(layout, "93_IndexedLines/Orbit.vert", "93_IndexedLines/Orbit.frag", r);
        }
    }

    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelines[mode]);
        const auto p = Params();
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        VkDeviceSize zero = 0;
        vkCmdBindVertexBuffers(cmd, 0, 1, &colors->buffer, &zero);
#if PLATFORM_ANDROID
        vkCmdBindIndexBuffer(cmd, indexBuffer->buffer, 0, VK_INDEX_TYPE_UINT8_EXT);
#else
        MODERN_DEVICE(vkCmdBindIndexBuffer2)(cmd, indexBuffer->buffer, 0, indexBuffer->size, VK_INDEX_TYPE_UINT8);
#endif
        vkCmdDrawIndexed(cmd, 129, 128, 0, 0, 0);
        End(cmd);
        stats = mode == 2 ? "Divisor 0 / shared" : "Divisor 4 / 32 tints";
    }
};

MODERN_DEMO(IndexedLines)
