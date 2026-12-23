#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

class CubeSeams final : public Images
{
public:
    explicit CubeSeams(const std::vector<std::string>& args)
        : Images(args, "132  /  Cube Seams", "EXT_non_seamless_cube_map / NVX_image_view_handle",
              "Seamless\0Clamp faces\0Difference\0", 3)
    {
        Extension("VK_EXT_non_seamless_cube_map");
        profile.Attach(cube);
        profile.Need(cube.nonSeamlessCubeMap, "nonSeamlessCubeMap");
        Extension("VK_NVX_image_view_handle");
    }

    VkPhysicalDeviceNonSeamlessCubeMapFeaturesEXT cube{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_NON_SEAMLESS_CUBE_MAP_FEATURES_EXT};

    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkImage image;
    VkDescriptorSet set;

    void Build() override
    {
        VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        info.flags=VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
        info.imageType=VK_IMAGE_TYPE_2D;
        info.format=VK_FORMAT_R8G8B8A8_UNORM;
        info.extent={4,4,1};
        info.mipLevels=1;
        info.arrayLayers=6;
        info.samples=VK_SAMPLE_COUNT_1_BIT;
        info.usage=VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        image=CreateImage(info);
        auto view=View(image,info.format,VK_IMAGE_VIEW_TYPE_CUBE,nullptr,1,6);
        auto table=SetLayout({{0,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT},
                              {1,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_FRAGMENT_BIT}});
        set=Allocate(table,{{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,2}});
        VkSamplerCreateInfo sampling{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        sampling.magFilter=sampling.minFilter=VK_FILTER_LINEAR;
        sampling.addressModeU=sampling.addressModeV=sampling.addressModeW=VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        uint32 handles[2]{};
        for (uint32 i=0;i<2;++i) {
            if (i) sampling.flags=VK_SAMPLER_CREATE_NON_SEAMLESS_CUBE_MAP_BIT_EXT;
            auto sampler=Sampler(sampling);
            WriteView(set,i,view,sampler);
            VkImageViewHandleInfoNVX query{VK_STRUCTURE_TYPE_IMAGE_VIEW_HANDLE_INFO_NVX};
            query.imageView=view;
            query.descriptorType=VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            query.sampler=sampler;
            handles[i]=MODERN_DEVICE(vkGetImageViewHandleNVX)(m_Device,&query);
        }
        stats=handles[0]==handles[1]?"NVX handles shared":"Two NVX handles";
        layout=Layout({table});
        pipeline=Graphics(layout,"73_DynamicRendering/Screen.vert","132_CubeSeams/Cube.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        if (!frame) {
            VkImageMemoryBarrier2 change{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
            change.srcQueueFamilyIndex=change.dstQueueFamilyIndex=VK_QUEUE_FAMILY_IGNORED;
            change.dstStageMask=VK_PIPELINE_STAGE_2_CLEAR_BIT;
            change.dstAccessMask=VK_ACCESS_2_TRANSFER_WRITE_BIT;
            change.newLayout=VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            change.image=image;
            change.subresourceRange={VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,6};
            VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
            dep.imageMemoryBarrierCount=1;
            dep.pImageMemoryBarriers=&change;
            pipelineBarrier2(cmd,&dep);
            const VkClearColorValue inks[]={{{1,.32f,.12f,1}},{{.23f,.30f,.94f,1}},{{.12f,.88f,.6f,1}},
                                            {{.84f,.2f,.56f,1}},{{.08f,.68f,1,1}},{{1,.76f,.2f,1}}};
            for (uint32 i=0;i<6;++i) {
                VkImageSubresourceRange face{VK_IMAGE_ASPECT_COLOR_BIT,0,1,i,1};
                vkCmdClearColorImage(cmd,image,change.newLayout,&inks[i],1,&face);
            }
            change.srcStageMask=change.dstStageMask;
            change.srcAccessMask=change.dstAccessMask;
            change.dstStageMask=VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
            change.dstAccessMask=VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
            change.oldLayout=change.newLayout;
            change.newLayout=VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            pipelineBarrier2(cmd,&dep);
        }
        Begin(cmd);
        Draw(cmd,pipeline,layout,3,1,set);
        End(cmd);
    }
};

MODERN_DEMO(CubeSeams)
