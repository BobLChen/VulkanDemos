#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

class AttachmentFeedback final : public Images
{
public:
    explicit AttachmentFeedback(const std::vector<std::string>& args)
        : Images(args, "128  /  Attachment Feedback", "Attachment feedback loop / dynamic aspect",
              "Mirror\0Kaleidoscope\0Scan lines\0", 3)
    {
        Extension("VK_EXT_attachment_feedback_loop_layout");
        profile.Attach(loop);
        profile.Need(loop.attachmentFeedbackLoopLayout, "attachmentFeedbackLoopLayout");
        Extension("VK_EXT_attachment_feedback_loop_dynamic_state");
        profile.Attach(dynamic);
        profile.Need(dynamic.attachmentFeedbackLoopDynamicState, "attachmentFeedbackLoopDynamicState");
    }

    VkPhysicalDeviceAttachmentFeedbackLoopLayoutFeaturesEXT loop{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ATTACHMENT_FEEDBACK_LOOP_LAYOUT_FEATURES_EXT};
    VkPhysicalDeviceAttachmentFeedbackLoopDynamicStateFeaturesEXT dynamic{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ATTACHMENT_FEEDBACK_LOOP_DYNAMIC_STATE_FEATURES_EXT};

    VkPipelineLayout firstLayout,secondLayout;
    VkPipeline pattern,feedback;
    Texture* sheet;
    VkDescriptorSet set;
    static constexpr auto layout=VK_IMAGE_LAYOUT_ATTACHMENT_FEEDBACK_LOOP_OPTIMAL_EXT;

    void Build() override
    {
        sheet=NewImage(VK_FORMAT_R8G8B8A8_UNORM,VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT |
              VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_ATTACHMENT_FEEDBACK_LOOP_BIT_EXT |
              VK_IMAGE_USAGE_TRANSFER_SRC_BIT);
        auto table=SetLayout({{0,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT}});
        set=Allocate(table,{{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1}});
        VkSamplerCreateInfo nearest{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        WriteView(set,0,sheet->imageView,Sampler(nearest),layout);
        firstLayout=Layout();
        secondLayout=Layout({table});
        pattern=Graphics(firstLayout,"73_DynamicRendering/Screen.vert","128_AttachmentFeedback/Pattern.frag");
        Raster r;
        r.dynamic.push_back(VK_DYNAMIC_STATE_ATTACHMENT_FEEDBACK_LOOP_ENABLE_EXT);
        feedback=Graphics(secondLayout,"73_DynamicRendering/Screen.vert","128_AttachmentFeedback/Fold.frag",r);
    }

    void Record(VkCommandBuffer cmd) override
    {
        Transition(cmd,sheet->image,VK_IMAGE_LAYOUT_UNDEFINED,layout);
        VkRenderingAttachmentInfo target{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        target.imageView=sheet->imageView;
        target.imageLayout=layout;
        target.loadOp=VK_ATTACHMENT_LOAD_OP_CLEAR;
        target.storeOp=VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo pass{VK_STRUCTURE_TYPE_RENDERING_INFO};
        pass.renderArea.extent=extent;
        pass.layerCount=1;
        pass.colorAttachmentCount=1;
        pass.pColorAttachments=&target;
        beginRendering(cmd,&pass);
        Viewport(cmd);
        Draw(cmd,pattern,firstLayout);
        End(cmd);

        // No texel read by this draw is in its write region.
        Barrier(cmd,VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                VK_ACCESS_2_SHADER_SAMPLED_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT |
                VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT);
        target.loadOp=VK_ATTACHMENT_LOAD_OP_LOAD;
        uint32 split=extent.width/2;
        pass.renderArea={{int32(split),0},{extent.width-split,extent.height}};
        beginRendering(cmd,&pass);
        vkCmdSetScissor(cmd,0,1,&pass.renderArea);
        MODERN_DEVICE(vkCmdSetAttachmentFeedbackLoopEnableEXT)(cmd,VK_IMAGE_ASPECT_COLOR_BIT);
        Draw(cmd,feedback,secondLayout,3,1,set);
        End(cmd);

        Transition(cmd,sheet->image,layout,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        Canvas(cmd,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkImageCopy region{};
        region.srcSubresource=region.dstSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
        region.extent={extent.width,extent.height,1};
        vkCmdCopyImage(cmd,sheet->image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            canvas->image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&region);
        stats="Source left / feedback right";
    }
};

MODERN_DEMO(AttachmentFeedback)
