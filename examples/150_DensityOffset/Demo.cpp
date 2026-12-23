#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

class DensityOffset final : public Images
{
public:
    explicit DensityOffset(const std::vector<std::string>& args)
        : Images(args, "150  /  Density Offset", "QCOM_fragment_density_map_offset",
              "Center\0Negative X\0Positive X\0", 3)
    {
#if PLATFORM_ANDROID
        Extension("VK_EXT_fragment_density_map");
        Extension("VK_QCOM_fragment_density_map_offset");
        profile.Attach(density);
        profile.Need(density.fragmentDensityMap,"fragmentDensityMap");
        profile.Attach(move);
        profile.Need(move.fragmentDensityMapOffset,"fragmentDensityMapOffset");
#endif
    }


    VkPipelineLayout layout;
    VkPipeline display;
#if PLATFORM_ANDROID
    VkPhysicalDeviceFragmentDensityMapFeaturesEXT density{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_FEATURES_EXT};
    VkPhysicalDeviceFragmentDensityMapOffsetFeaturesQCOM move{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_OFFSET_FEATURES_QCOM};
    VkRenderPass pass;
    VkFramebuffer framebuffer;
    VkPipeline pattern;
    VkPipelineLayout first;
    VkDescriptorSet table;
    VkImage target;
    int step=0;

    void Density()
    {
        auto limits=Properties<VkPhysicalDeviceFragmentDensityMapPropertiesEXT>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_PROPERTIES_EXT);
        auto unit=limits.minFragmentDensityTexelSize;
        auto snap=Properties<VkPhysicalDeviceFragmentDensityMapOffsetPropertiesQCOM>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_DENSITY_MAP_OFFSET_PROPERTIES_QCOM).fragmentDensityOffsetGranularity;
        if (!unit.width || !unit.height || !snap.width) throw std::runtime_error("Invalid density granularity");
        const uint32 w=(extent.width+unit.width-1)/unit.width;
        const uint32 h=(extent.height+unit.height-1)/unit.height;
        step=int(snap.width*(1+extent.width/(6*snap.width)));
        const uint32 pad=(uint32(step)+unit.width-1)/unit.width;
        const uint32 width=w+2*pad;
        std::vector<uint8> values(width*h*2);
        for (uint32 y=0;y<h;++y) for (uint32 x=0;x<width;++x) {
            float u=(float(x)+.5f-float(width)*.5f)/w,v=(float(y)+.5f)/h-.5f;
            float r=u*u+v*v*.32f;
            uint8 rate=r<.02f?255:r<.058f?128:64;
            values[(y*width+x)*2]=values[(y*width+x)*2+1]=rate;
        }
        VkImageCreateInfo image{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        image.flags=VK_IMAGE_CREATE_FRAGMENT_DENSITY_MAP_OFFSET_BIT_QCOM;
        image.imageType=VK_IMAGE_TYPE_2D;
        image.format=VK_FORMAT_R8G8_UNORM;
        image.extent={width,h,1};
        image.mipLevels=image.arrayLayers=1;
        image.samples=VK_SAMPLE_COUNT_1_BIT;
        image.usage=VK_IMAGE_USAGE_FRAGMENT_DENSITY_MAP_BIT_EXT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        auto map=CreateImage(image);
        auto densityView=View(map,image.format,VK_IMAGE_VIEW_TYPE_2D);
        auto* staging=NewBuffer(values.size(),VK_BUFFER_USAGE_TRANSFER_SRC_BIT,values.data());
        std::unique_ptr<vk_demo::DVKCommandBuffer> upload(vk_demo::DVKCommandBuffer::Create(m_VulkanDevice,m_CommandPool));
        upload->Begin();
        Transition(upload->cmdBuffer,map,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkBufferImageCopy area{};
        area.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
        area.imageExtent=image.extent;
        vkCmdCopyBufferToImage(upload->cmdBuffer,staging->buffer,map,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&area);
        Transition(upload->cmdBuffer,map,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_FRAGMENT_DENSITY_MAP_OPTIMAL_EXT);
        upload->Submit();

        image.format=VK_FORMAT_R8G8B8A8_UNORM;
        image.usage=VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        image.flags|=VK_IMAGE_CREATE_SUBSAMPLED_BIT_EXT;
        image.extent={extent.width,extent.height,1};
        target=CreateImage(image);
        auto colorView=View(target,image.format,VK_IMAGE_VIEW_TYPE_2D);
        VkAttachmentDescription attachments[2]{};
        for (auto& a:attachments) {
            a.samples=VK_SAMPLE_COUNT_1_BIT;
            a.stencilLoadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            a.stencilStoreOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
        }
        attachments[0].format=image.format;
        attachments[0].loadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        attachments[0].storeOp=VK_ATTACHMENT_STORE_OP_STORE;
        attachments[0].initialLayout=attachments[0].finalLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        attachments[1].format=VK_FORMAT_R8G8_UNORM;
        attachments[1].loadOp=VK_ATTACHMENT_LOAD_OP_LOAD;
        attachments[1].storeOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
        attachments[1].initialLayout=attachments[1].finalLayout=VK_IMAGE_LAYOUT_FRAGMENT_DENSITY_MAP_OPTIMAL_EXT;
        VkAttachmentReference color{0,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
        VkRenderPassFragmentDensityMapCreateInfoEXT fdm{VK_STRUCTURE_TYPE_RENDER_PASS_FRAGMENT_DENSITY_MAP_CREATE_INFO_EXT};
        fdm.fragmentDensityMapAttachment={1,VK_IMAGE_LAYOUT_FRAGMENT_DENSITY_MAP_OPTIMAL_EXT};
        VkSubpassDescription sub{};
        sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;
        sub.colorAttachmentCount=1;
        sub.pColorAttachments=&color;
        VkRenderPassCreateInfo create{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,&fdm};
        create.attachmentCount=2;
        create.pAttachments=attachments;
        create.subpassCount=1;
        create.pSubpasses=&sub;
        MODERN_CHECK(vkCreateRenderPass(m_Device,&create,nullptr,&pass));
        Defer([this]() { vkDestroyRenderPass(m_Device,pass,nullptr); });
        VkImageView views[]={colorView,densityView};
        VkFramebufferCreateInfo fb{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fb.renderPass=pass;
        fb.width=extent.width;
        fb.height=extent.height;
        fb.layers=1;
        fb.attachmentCount=2;
        fb.pAttachments=views;
        MODERN_CHECK(vkCreateFramebuffer(m_Device,&fb,nullptr,&framebuffer));
        Defer([this]() { vkDestroyFramebuffer(m_Device,framebuffer,nullptr); });
        Raster r;
        r.renderPass=pass;
        first=Layout();
        pattern=Graphics(first,"73_DynamicRendering/Screen.vert","150_DensityOffset/Rate.frag",r);
        VkSamplerCreateInfo sampler{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        sampler.flags=VK_SAMPLER_CREATE_SUBSAMPLED_BIT_EXT;
        sampler.magFilter=sampler.minFilter=VK_FILTER_LINEAR;
        sampler.addressModeU=sampler.addressModeV=sampler.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        auto texture=Sampler(sampler);
        auto set=SetLayout({{0,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT,&texture}});
        table=Allocate(set,{{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1}});
        WriteView(table,0,colorView,texture);
        layout=Layout({set});
        display=Graphics(layout,"73_DynamicRendering/Screen.vert","150_DensityOffset/Display.frag");
    }
#endif

    void Build() override
    {
#if PLATFORM_ANDROID
        Density();
#else
        layout=Layout();
        display=Graphics(layout,"73_DynamicRendering/Screen.vert","150_DensityOffset/Reference.frag");
        stats="Reference / density zones only";
#endif
    }

    void Record(VkCommandBuffer cmd) override
    {
#if PLATFORM_ANDROID
        VkOffset2D shift{mode==0?0:mode==1?-step:step,0};
        Transition(cmd,target,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderPassBeginInfo begin{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
        begin.renderPass=pass;
        begin.framebuffer=framebuffer;
        begin.renderArea.extent=extent;
        VkSubpassBeginInfo sub{VK_STRUCTURE_TYPE_SUBPASS_BEGIN_INFO};
        MODERN_DEVICE(vkCmdBeginRenderPass2)(cmd,&begin,&sub);
        Viewport(cmd);
        Draw(cmd,pattern,first);
        VkSubpassFragmentDensityMapOffsetEndInfoQCOM info{VK_STRUCTURE_TYPE_SUBPASS_FRAGMENT_DENSITY_MAP_OFFSET_END_INFO_QCOM};
        info.fragmentDensityOffsetCount=1;
        info.pFragmentDensityOffsets=&shift;
        VkSubpassEndInfo end{VK_STRUCTURE_TYPE_SUBPASS_END_INFO,&info};
        MODERN_DEVICE(vkCmdEndRenderPass2)(cmd,&end);
        Transition(cmd,target,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        stats="QCOM offset "+std::to_string(shift.x)+" px";
        Begin(cmd);
        Draw(cmd,display,layout,3,1,table);
#else
        Begin(cmd);
        Draw(cmd,display,layout);
#endif
        End(cmd);
    }
};

MODERN_DEMO(DensityOffset)
