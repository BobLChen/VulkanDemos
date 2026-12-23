#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

class DepthTransfer final : public Images
{
public:
    explicit DepthTransfer(const std::vector<std::string>& args)
        : Images(args, "133  /  Depth Transfer", "KHR_maintenance8 / NV_linear_color_attachment",
              "Depth\0Contours\0Slope\0", 3)
    {
        Extension("VK_KHR_maintenance8");
        profile.Attach(maintenance);
        profile.Need(maintenance.maintenance8, "maintenance8");
        Extension("VK_NV_linear_color_attachment");
        profile.Attach(linear);
        profile.Need(linear.linearColorAttachment, "linearColorAttachment");
    }

    VkPhysicalDeviceMaintenance8FeaturesKHR maintenance{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_8_FEATURES_KHR};
    VkPhysicalDeviceLinearColorAttachmentFeaturesNV linear{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINEAR_COLOR_ATTACHMENT_FEATURES_NV};

    VkPipelineLayout generateLayout,displayLayout;
    VkPipeline generate,display;
    VkImage height;
    VkImageView view;
    Texture* depth;
    VkDescriptorSet set;

    void Build() override
    {
        VkFormatProperties3 fmt{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3};
        VkFormatProperties2 props{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2,&fmt};
        MODERN_INSTANCE(vkGetPhysicalDeviceFormatProperties2)(gpu,VK_FORMAT_R32_SFLOAT,&props);
        if (!(fmt.linearTilingFeatures & VK_FORMAT_FEATURE_2_LINEAR_COLOR_ATTACHMENT_BIT_NV))
            throw std::runtime_error("R32_SFLOAT linear color not supported");
        VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        info.imageType=VK_IMAGE_TYPE_2D;
        info.format=VK_FORMAT_R32_SFLOAT;
        info.extent={extent.width,extent.height,1};
        info.mipLevels=info.arrayLayers=1;
        info.samples=VK_SAMPLE_COUNT_1_BIT;
        info.tiling=VK_IMAGE_TILING_LINEAR;
        info.usage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
        height=CreateImage(info);
        view=View(height,info.format,VK_IMAGE_VIEW_TYPE_2D);
        VkImageSubresource layer{VK_IMAGE_ASPECT_COLOR_BIT,0,0};
        VkSubresourceLayout sub{};
        vkGetImageSubresourceLayout(m_Device,height,&layer,&sub);
        stats="Linear pitch "+std::to_string(sub.rowPitch)+" B / D32";
        depth=NewImage(VK_FORMAT_D32_SFLOAT,VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                       extent,VK_SAMPLE_COUNT_1_BIT,VK_IMAGE_ASPECT_DEPTH_BIT);
        auto table=SetLayout({{0,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT}});
        set=Allocate(table,{{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1}});
        VkSamplerCreateInfo sample{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        WriteView(set,0,depth->imageView,Sampler(sample));
        generateLayout=Layout();
        displayLayout=Layout({table});
        Raster r;
        r.formats={info.format};
        generate=Graphics(generateLayout,"73_DynamicRendering/Screen.vert","133_DepthTransfer/Height.frag",r);
        display=Graphics(displayLayout,"73_DynamicRendering/Screen.vert","133_DepthTransfer/Inspect.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        Transition(cmd,height,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo target{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        target.imageView=view;
        target.imageLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        target.loadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        target.storeOp=VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo pass{VK_STRUCTURE_TYPE_RENDERING_INFO};
        pass.renderArea.extent=extent;
        pass.layerCount=1;
        pass.colorAttachmentCount=1;
        pass.pColorAttachments=&target;
        beginRendering(cmd,&pass);
        Viewport(cmd);
        Draw(cmd,generate,generateLayout);
        End(cmd);
        Transition(cmd,height,target.imageLayout,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        Transition(cmd,depth->image,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_ASPECT_DEPTH_BIT);
        VkImageCopy copy{};
        copy.srcSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
        copy.dstSubresource={VK_IMAGE_ASPECT_DEPTH_BIT,0,0,1};
        copy.extent={extent.width,extent.height,1};
        vkCmdCopyImage(cmd,height,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                       depth->image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&copy);
        Transition(cmd,depth->image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,VK_IMAGE_ASPECT_DEPTH_BIT);
        Begin(cmd);
        Draw(cmd,display,displayLayout,3,1,set);
        End(cmd);
    }
};

MODERN_DEMO(DepthTransfer)
