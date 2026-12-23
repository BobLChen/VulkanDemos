#include "../common/modern/Lab.h"
#include "Vulkan/VulkanSwapChain.h"
#include <cmath>

using namespace modern;

class FragmentBounds final : public Lab
{
public:
    explicit FragmentBounds(const std::vector<std::string>& args)
        : Lab(args, "154  /  Fragment Bounds", "AMD fragment tests / EXT atomic float2",
              "Disc\0Ellipse\0Diamond\0", 3)
    {
        profile.Need(profile.v13.shaderDemoteToHelperInvocation,"shaderDemoteToHelperInvocation");
        profile.Need(profile.root.features.fragmentStoresAndAtomics, "fragmentStoresAndAtomics");
        Extension("VK_EXT_shader_atomic_float");
        Extension("VK_EXT_shader_atomic_float2");
        profile.Attach(atomic);
        profile.Need(atomic.shaderBufferFloat32AtomicMinMax, "shaderBufferFloat32AtomicMinMax");
        Extension("VK_AMD_shader_early_and_late_fragment_tests");
        profile.Attach(test);
        profile.Need(test.shaderEarlyAndLateFragmentTests, "shaderEarlyAndLateFragmentTests");
        Extension("VK_EXT_frame_boundary");
        profile.Attach(boundary);
        profile.Need(boundary.frameBoundary, "frameBoundary");
        Extension("VK_AMD_gpa_interface");
    }

    VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT atomic{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT_2_FEATURES_EXT};
    VkPhysicalDeviceShaderEarlyAndLateFragmentTestsFeaturesAMD test{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_EARLY_AND_LATE_FRAGMENT_TESTS_FEATURES_AMD};
    VkPhysicalDeviceFrameBoundaryFeaturesEXT boundary{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAME_BOUNDARY_FEATURES_EXT};

    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkDescriptorSet table;
    Buffer* bounds;
    Texture* depth;
    VkFrameBoundaryEXT label{VK_STRUCTURE_TYPE_FRAME_BOUNDARY_EXT};
    uint32 blocks=0;
    bool matched=false;

    void Build() override
    {
        auto counters=Properties<VkPhysicalDeviceGpaPropertiesAMD>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GPA_PROPERTIES_AMD);
        blocks=counters.perfBlockCount;
        label.flags=VK_FRAME_BOUNDARY_FRAME_END_BIT_EXT;
        label.imageCount=1;
        label.pImages=&canvas->image;
        bounds=NewBuffer(8,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        MODERN_CHECK(bounds->Map());
        auto set=SetLayout({{0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_FRAGMENT_BIT}});
        table=Allocate(set,{{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1}});
        WriteBuffer(table,0,bounds);
        layout=Layout({set});
        depth=NewImage(VK_FORMAT_D32_SFLOAT,VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,extent,
                       VK_SAMPLE_COUNT_1_BIT,VK_IMAGE_ASPECT_DEPTH_BIT);
        Raster r;
        r.depth=true;
        pipeline=Graphics(layout,"73_DynamicRendering/Screen.vert","154_FragmentBounds/Bounds.frag",r);
    }

    void Record(VkCommandBuffer cmd) override
    {
        label.frameID=frame+1;
        GetVulkanRHI()->GetSwapChain()->SetPresentInfo(&label);
        auto* values=static_cast<float*>(bounds->mapped);
        values[0]=1;
        values[1]=0;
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
        Draw(cmd,pipeline,layout,3,1,table);
        End(cmd);
        Barrier(cmd,VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,VK_ACCESS_2_SHADER_WRITE_BIT,
                VK_PIPELINE_STAGE_2_HOST_BIT,VK_ACCESS_2_HOST_READ_BIT);
    }

    void AfterPresent() override
    {
        auto* values=static_cast<float*>(bounds->mapped);
        float span=values[1]-values[0];
        float expected=(mode==1?1.62f:1.f)*.68f*extent.height/extent.width;
        if (expected>1) expected=1;
        matched=std::abs(span-expected)<.014f;
        stats="Width "+std::to_string(span)+" / GPA blocks "+std::to_string(blocks);
    }
    bool CheckResult() override { return matched; }
};

MODERN_DEMO(FragmentBounds)
