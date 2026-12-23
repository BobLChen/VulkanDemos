#include "../common/modern/Lab.h"

using namespace modern;

class CustomResolve final : public Lab
{
public:
    explicit CustomResolve(const std::vector<std::string>& args)
        : Lab(args, "129  /  Custom Resolve", "VK_EXT_custom_resolve / unused attachments",
              "Mean\0Brightest\0Sample spread\0", 3)
    {
        profile.Core14();
        profile.Need(profile.v14.dynamicRenderingLocalRead, "dynamicRenderingLocalRead");
        profile.Need(profile.root.features.sampleRateShading, "sampleRateShading");
        Extension("VK_EXT_custom_resolve");
        profile.Attach(custom);
        profile.Need(custom.customResolve, "customResolve");
        Extension("VK_EXT_dynamic_rendering_unused_attachments");
        profile.Attach(unused);
        profile.Need(unused.dynamicRenderingUnusedAttachments, "dynamicRenderingUnusedAttachments");
    }

    VkPhysicalDeviceCustomResolveFeaturesEXT custom{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUSTOM_RESOLVE_FEATURES_EXT};
    VkPhysicalDeviceDynamicRenderingUnusedAttachmentsFeaturesEXT unused{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DYNAMIC_RENDERING_UNUSED_ATTACHMENTS_FEATURES_EXT};

    VkPipelineLayout sourceLayout,resolveLayout;
    VkPipeline source,resolve;
    Texture* ms;
    VkDescriptorSet set;

    void Build() override
    {
        constexpr auto format=VK_FORMAT_R8G8B8A8_UNORM;
        ms=NewImage(format,VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
                    extent,VK_SAMPLE_COUNT_4_BIT);
        auto table=SetLayout({{0,VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,1,VK_SHADER_STAGE_FRAGMENT_BIT}});
        set=Allocate(table,{{VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,1}});
        WriteImage(set,0,ms,VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT,VK_IMAGE_LAYOUT_RENDERING_LOCAL_READ);
        sourceLayout=Layout();
        resolveLayout=Layout({table});

        // Slot 1 is declared in the pipeline but left unbound at render time.
        Raster r;
        r.formats={format,format};
        r.samples=VK_SAMPLE_COUNT_4_BIT;
        source=Graphics(sourceLayout,"73_DynamicRendering/Screen.vert","129_CustomResolve/Samples.frag",r);
        const VkFormat formats[]={format,VK_FORMAT_UNDEFINED};
        VkCustomResolveCreateInfoEXT info{VK_STRUCTURE_TYPE_CUSTOM_RESOLVE_CREATE_INFO_EXT};
        info.customResolve=VK_TRUE;
        info.colorAttachmentCount=2;
        info.pColorAttachmentFormats=formats;
        r.pipelineNext=&info;
        r.samples=VK_SAMPLE_COUNT_1_BIT;
        resolve=Graphics(resolveLayout,"73_DynamicRendering/Screen.vert","129_CustomResolve/Combine.frag",r);
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        Transition(cmd,ms->image,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_RENDERING_LOCAL_READ);
        VkRenderingAttachmentInfo colors[2]{};
        colors[0].sType=colors[1].sType=VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        colors[0].imageView=ms->imageView;
        colors[0].imageLayout=VK_IMAGE_LAYOUT_RENDERING_LOCAL_READ;
        colors[0].resolveMode=VK_RESOLVE_MODE_CUSTOM_BIT_EXT;
        colors[0].resolveImageView=canvas->imageView;
        colors[0].resolveImageLayout=VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colors[0].loadOp=VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        colors[0].storeOp=VK_ATTACHMENT_STORE_OP_DONT_CARE;
        VkRenderingInfo pass{VK_STRUCTURE_TYPE_RENDERING_INFO};
        pass.flags=VK_RENDERING_CUSTOM_RESOLVE_BIT_EXT;
        pass.renderArea.extent=extent;
        pass.layerCount=1;
        pass.colorAttachmentCount=2;
        pass.pColorAttachments=colors;
        beginRendering(cmd,&pass);
        Viewport(cmd);
        Draw(cmd,source,sourceLayout);

        VkMemoryBarrier2 memory{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        memory.srcStageMask=VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        memory.srcAccessMask=VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        memory.dstStageMask=VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        memory.dstAccessMask=VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT;
        VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dep.dependencyFlags=VK_DEPENDENCY_BY_REGION_BIT;
        dep.memoryBarrierCount=1;
        dep.pMemoryBarriers=&memory;
        pipelineBarrier2(cmd,&dep);
        MODERN_DEVICE(vkCmdBeginCustomResolveEXT)(cmd,nullptr);
        Draw(cmd,resolve,resolveLayout,3,1,set);
        End(cmd);
        stats="4 samples to 1 / slot 1 unbound";
    }
};

MODERN_DEMO(CustomResolve)
