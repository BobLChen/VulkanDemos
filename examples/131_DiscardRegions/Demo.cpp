#include "../common/modern/Lab.h"

using namespace modern;

class DiscardRegions final : public Lab
{
public:
    explicit DiscardRegions(const std::vector<std::string>& args)
        : Lab(args, "131  /  Discard Regions", "VK_EXT_discard_rectangles / NV_scissor_exclusive",
              "Keep windows\0Cut windows\0Cut center\0", 3)
    {
        Extension("VK_EXT_discard_rectangles");
        Extension("VK_NV_scissor_exclusive");
        profile.Attach(exclude);
        profile.Need(exclude.exclusiveScissor, "exclusiveScissor");
    }

    VkPhysicalDeviceExclusiveScissorFeaturesNV exclude{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXCLUSIVE_SCISSOR_FEATURES_NV};

    VkPipelineLayout layout;
    VkPipeline pipeline;

    void Build() override
    {
        layout = Layout();
        Raster r;
        VkPipelineDiscardRectangleStateCreateInfoEXT discard{VK_STRUCTURE_TYPE_PIPELINE_DISCARD_RECTANGLE_STATE_CREATE_INFO_EXT};
        discard.discardRectangleCount=2;
        r.pipelineNext=&discard;
        VkPipelineViewportExclusiveScissorStateCreateInfoNV scissor{
            VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_EXCLUSIVE_SCISSOR_STATE_CREATE_INFO_NV};
        scissor.exclusiveScissorCount=1;
        r.viewportNext=&scissor;
        for (auto state : {VK_DYNAMIC_STATE_DISCARD_RECTANGLE_EXT,VK_DYNAMIC_STATE_DISCARD_RECTANGLE_ENABLE_EXT,
                           VK_DYNAMIC_STATE_DISCARD_RECTANGLE_MODE_EXT,VK_DYNAMIC_STATE_EXCLUSIVE_SCISSOR_NV,
                           VK_DYNAMIC_STATE_EXCLUSIVE_SCISSOR_ENABLE_NV}) r.dynamic.push_back(state);
        pipeline = Graphics(layout, "73_DynamicRendering/Screen.vert", "131_DiscardRegions/Scene.frag", r);
    }

    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        const int w=extent.width,h=extent.height;
        const uint32 width=uint32(w*(.14f+.19f*value)),height=uint32(.56f*h);
        VkRect2D holes[]={{{w/4-int(width/2),int(.22f*h)},{width,height}},
                          {{3*w/4-int(width/2),int(.22f*h)},{width,height}}};
        VkRect2D center={{w/2-int(width/2),int(.22f*h)},{width,height}};
        MODERN_DEVICE(vkCmdSetDiscardRectangleEnableEXT)(cmd,mode!=2);
        MODERN_DEVICE(vkCmdSetDiscardRectangleModeEXT)(cmd,mode==0?
            VK_DISCARD_RECTANGLE_MODE_INCLUSIVE_EXT:VK_DISCARD_RECTANGLE_MODE_EXCLUSIVE_EXT);
        MODERN_DEVICE(vkCmdSetDiscardRectangleEXT)(cmd,0,2,holes);
        VkBool32 enable=mode==2;
        MODERN_DEVICE(vkCmdSetExclusiveScissorEnableNV)(cmd,0,1,&enable);
        MODERN_DEVICE(vkCmdSetExclusiveScissorNV)(cmd,0,1,&center);
        Draw(cmd, pipeline, layout);
        End(cmd);
    }
};

MODERN_DEMO(DiscardRegions)
