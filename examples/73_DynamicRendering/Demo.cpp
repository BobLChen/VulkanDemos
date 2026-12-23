#include "../common/modern/Lab.h"

using namespace modern;

class DynamicRendering final : public Lab
{
public:
    explicit DynamicRendering(const std::vector<std::string>& args)
        : Lab(args, "73  /  Dynamic Rendering", "vkCmdBeginRendering / EndRendering",
              "Panorama\0Diptych\0Triptych\0", 3)
    {}

    VkPipelineLayout layout;
    VkPipeline mountains;

    void Build() override
    {
        layout = Layout();
        mountains = Graphics(layout, "73_DynamicRendering/Screen.vert", "73_DynamicRendering/Sunset.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        // One format-compatible pipeline. Select the target view and render area at draw time.
        Begin(cmd);
        const uint32 panels = mode + 1;
        const uint32 gap = mode ? uint32(6 + value * 13) : 0;
        for (uint32 i = 0; i < panels; ++i) {
            const uint32 left = extent.width * i / panels + gap;
            const uint32 width = extent.width * (i + 1) / panels - left - gap;
            Viewport(cmd, left, gap, width, extent.height - 2 * gap);
            auto params = Params();
            params.aspect = float(width) / (extent.height - 2 * gap);
            params.data[0] = float(i);
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, mountains);
            vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
            vkCmdDraw(cmd, 3, 1, 0, 0);
        }
        End(cmd);
    }
};

MODERN_DEMO(DynamicRendering)
