#include "../common/modern/Lab.h"

using namespace modern;

class ClipVolumes final : public Lab
{
public:
    explicit ClipVolumes(const std::vector<std::string>& args)
        : Lab(args, "106  /  Clip Volumes", "VK_EXT_depth_clip_control / depth clip enable",
              "Vulkan [0,1]\0Signed [-1,1]\0Clamp\0", 3)
    {
        profile.Need(profile.root.features.depthClamp, "depthClamp");
        Extension("VK_EXT_depth_clip_control");
        profile.Attach(clip);
        profile.Need(clip.depthClipControl, "depthClipControl");
        Extension("VK_EXT_depth_clip_enable");
        profile.Attach(enable);
        profile.Need(enable.depthClipEnable, "depthClipEnable");
    }

    VkPhysicalDeviceDepthClipControlFeaturesEXT clip{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLIP_CONTROL_FEATURES_EXT};
    VkPhysicalDeviceDepthClipEnableFeaturesEXT enable{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLIP_ENABLE_FEATURES_EXT};

    VkPipelineLayout layout;
    VkPipeline pipelines[3];
    void Build() override
    {
        layout = Layout();
        Raster r;
        VkPipelineViewportDepthClipControlCreateInfoEXT coords{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_DEPTH_CLIP_CONTROL_CREATE_INFO_EXT};
        VkPipelineRasterizationDepthClipStateCreateInfoEXT clipState{
            VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_DEPTH_CLIP_STATE_CREATE_INFO_EXT};
        r.viewportNext = &coords;
        r.rasterNext = &clipState;
        for (int i = 0; i < 3; ++i) {
            r.clampDepth = i == 2;
            coords.negativeOneToOne = i == 1;
            clipState.depthClipEnable = i != 2;
            pipelines[i] = Graphics(layout, "106_ClipVolumes/Ribbons.vert", "106_ClipVolumes/Ribbons.frag", r);
        }
    }

    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        Draw(cmd, pipelines[mode], layout, 6, 28);
        End(cmd);
        stats = mode == 2 ? "Clamp, clipping disabled" : "Clip before rasterization";
    }
};

MODERN_DEMO(ClipVolumes)
