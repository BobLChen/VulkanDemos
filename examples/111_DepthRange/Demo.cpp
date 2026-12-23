#include "../common/modern/Lab.h"

using namespace modern;

class DepthRange final : public Lab
{
public:
    explicit DepthRange(const std::vector<std::string>& args)
        : Lab(args, "111  /  Depth Range", "Depth clamp range / depth bias control",
              "Viewport clamp\0Custom clamp\0Bias\0", 3)
    {
        profile.Need(profile.root.features.depthClamp, "depthClamp");
        for (const auto& arg:args) if (arg=="--predecessor") ext=true;
        Extension(ext?"VK_EXT_depth_clamp_zero_one":"VK_KHR_depth_clamp_zero_one");
        profile.Attach(zero);
        profile.Need(zero.depthClampZeroOne, "depthClampZeroOne");
        Extension("VK_EXT_depth_clamp_control");
        profile.Attach(clamp);
        profile.Need(clamp.depthClampControl, "depthClampControl");
        Extension("VK_EXT_depth_bias_control");
        profile.Attach(bias);
        profile.Need(bias.depthBiasControl, "depthBiasControl");
        profile.Need(bias.leastRepresentableValueForceUnormRepresentation, "leastRepresentableValueForceUnormRepresentation");
        profile.Need(bias.depthBiasExact, "depthBiasExact");
    }

    VkPhysicalDeviceDepthClampZeroOneFeaturesKHR zero{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_ZERO_ONE_FEATURES_KHR};
    VkPhysicalDeviceDepthClampControlFeaturesEXT clamp{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_CLAMP_CONTROL_FEATURES_EXT};
    VkPhysicalDeviceDepthBiasControlFeaturesEXT bias{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEPTH_BIAS_CONTROL_FEATURES_EXT};

    bool ext=false;
    VkPipelineLayout layout;
    VkPipeline pipeline, bounded;
    Texture* depth;
    uint32 coverage[3] = {};

    bool CheckResult() override
    {
        coverage[mode] = changedPixels;
        if (!coverage[0] || !coverage[1] || !coverage[2]) return true;
        return coverage[1] > coverage[0] && coverage[0] > coverage[2];
    }

    void Build() override
    {
        depth = NewImage(VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, extent,
                         VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        layout = Layout();
        Raster r;
        VkPipelineViewportDepthClampControlCreateInfoEXT ranges{
            VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_DEPTH_CLAMP_CONTROL_CREATE_INFO_EXT};
        ranges.depthClampMode = VK_DEPTH_CLAMP_MODE_VIEWPORT_RANGE_EXT;
        r.viewportNext = &ranges;
        r.depth = r.clampDepth = r.biasDepth = true;
        r.dynamic.push_back(VK_DYNAMIC_STATE_DEPTH_BIAS);
        pipeline = Graphics(layout, "106_ClipVolumes/Ribbons.vert", "111_DepthRange/Depth.frag", r);
        const VkDepthClampRangeEXT range{.15f,.58f};
        ranges.depthClampMode = VK_DEPTH_CLAMP_MODE_USER_DEFINED_RANGE_EXT;
        ranges.pDepthClampRange = &range;
        bounded = Graphics(layout, "106_ClipVolumes/Ribbons.vert", "111_DepthRange/Depth.frag", r);
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        Transition(cmd, depth->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                   VK_IMAGE_ASPECT_DEPTH_BIT);
        VkRenderingAttachmentInfo color{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        color.imageView = canvas->imageView;
        color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        color.clearValue.color = {{.014f,.025f,.06f,1.f}};
        VkRenderingAttachmentInfo z{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        z.imageView = depth->imageView;
        z.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        z.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        z.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        z.clearValue.depthStencil = {.65f,0};
        VkRenderingInfo render{VK_STRUCTURE_TYPE_RENDERING_INFO};
        render.renderArea.extent = extent;
        render.layerCount = render.colorAttachmentCount = 1;
        render.pColorAttachments = &color;
        render.pDepthAttachment = &z;
        beginRendering(cmd, &render);
        Viewport(cmd);
        VkDepthBiasRepresentationInfoEXT representation{VK_STRUCTURE_TYPE_DEPTH_BIAS_REPRESENTATION_INFO_EXT};
        representation.depthBiasRepresentation = VK_DEPTH_BIAS_REPRESENTATION_LEAST_REPRESENTABLE_VALUE_FORCE_UNORM_EXT;
        representation.depthBiasExact = VK_TRUE;
        VkDepthBiasInfoEXT offset{VK_STRUCTURE_TYPE_DEPTH_BIAS_INFO_EXT, &representation};
        offset.depthBiasConstantFactor = mode == 2 ? 2300000.f : 0.f;
        MODERN_DEVICE(vkCmdSetDepthBias2EXT)(cmd, &offset);
        Draw(cmd, mode == 1 ? bounded : pipeline, layout, 6, 28);
        End(cmd);
        stats = std::string(ext ? "EXT" : "KHR") + " / D32 / less than 0.65";
    }
};

MODERN_DEMO(DepthRange)
