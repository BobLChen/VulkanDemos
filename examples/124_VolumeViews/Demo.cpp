#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

class VolumeViews final : public Images
{
public:
    explicit VolumeViews(const std::vector<std::string>& args)
        : Images(args, "124  /  Volume Views", "3D sliced views / unified layouts / extended flags",
              "Plane 6\0Volume window\0Combine\0", 3)
    {
        Extension("VK_EXT_image_2d_view_of_3d");
        profile.Attach(plane);
        profile.Need(plane.image2DViewOf3D, "image2DViewOf3D");
        profile.Need(plane.sampler2DViewOf3D, "sampler2DViewOf3D");
        Extension("VK_EXT_image_sliced_view_of_3d");
        profile.Attach(volume);
        profile.Need(volume.imageSlicedViewOf3D, "imageSlicedViewOf3D");
        Extension("VK_KHR_extended_flags");
        profile.Attach(extended);
        profile.Need(extended.extendedFlags, "extendedFlags");
        Extension("VK_KHR_unified_image_layouts");
        profile.Attach(unify);
        profile.Need(unify.unifiedImageLayouts, "unifiedImageLayouts");
        Extension("VK_KHR_maintenance11");
        profile.Attach(m11);
        profile.Need(m11.maintenance11, "maintenance11");
    }

    VkPhysicalDeviceImage2DViewOf3DFeaturesEXT plane{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_2D_VIEW_OF_3D_FEATURES_EXT};
    VkPhysicalDeviceImageSlicedViewOf3DFeaturesEXT volume{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_SLICED_VIEW_OF_3D_FEATURES_EXT};
    VkPhysicalDeviceExtendedFlagsFeaturesKHR extended{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_FLAGS_FEATURES_KHR};
    VkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR unify{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_UNIFIED_IMAGE_LAYOUTS_FEATURES_KHR};
    VkPhysicalDeviceMaintenance11FeaturesKHR m11{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_11_FEATURES_KHR};

    VkImage image;
    VkPipelineLayout layout;
    VkDescriptorSet table;
    VkPipeline pipeline;
    Buffer* data;
    static constexpr uint32 side=128, slices=16;

    void Build() override
    {
        auto query=MODERN_INSTANCE(vkGetPhysicalDeviceQueueFamilyProperties2);
        uint32 count=0;
        query(gpu,&count,nullptr);
        std::vector<VkQueueFamilyProperties2> families(count,{VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2});
        VkQueueFamilyOptimalImageTransferGranularityPropertiesKHR optimal{
            VK_STRUCTURE_TYPE_QUEUE_FAMILY_OPTIMAL_IMAGE_TRANSFER_GRANULARITY_PROPERTIES_KHR};
        families.at(m_VulkanDevice->GetGraphicsQueue()->GetFamilyIndex()).pNext=&optimal;
        query(gpu,&count,families.data());
        auto dim=optimal.optimalImageTransferGranularity;
        stats="Optimal transfer "+std::to_string(dim.width)+" x "+std::to_string(dim.height)+" x "+
              std::to_string(dim.depth);

        VkImageCreateFlags2CreateInfoKHR flags{VK_STRUCTURE_TYPE_IMAGE_CREATE_FLAGS_2_CREATE_INFO_KHR};
        flags.flags=VK_IMAGE_CREATE_2_2D_VIEW_COMPATIBLE_BIT_EXT;
        VkImageUsageFlags2CreateInfoKHR usage{VK_STRUCTURE_TYPE_IMAGE_USAGE_FLAGS_2_CREATE_INFO_KHR,&flags};
        usage.usage=VK_IMAGE_USAGE_2_TRANSFER_DST_BIT_KHR | VK_IMAGE_USAGE_2_SAMPLED_BIT_KHR | VK_IMAGE_USAGE_2_STORAGE_BIT_KHR;
        VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,&usage};
        info.imageType=VK_IMAGE_TYPE_3D;
        info.format=VK_FORMAT_R8G8B8A8_UNORM;
        info.extent={side,side,slices};
        info.mipLevels=info.arrayLayers=1;
        info.samples=VK_SAMPLE_COUNT_1_BIT;
        image=CreateImage(info);
        std::vector<uint8> texels(side*side*slices*4);
        for (int z=0;z<16;++z) for (int y=0;y<128;++y) for (int x=0;x<128;++x) {
            auto* p=&texels[4*(z*side*side+y*side+x)];
            p[0]=uint8((x^y)+z*8);
            p[1]=uint8(x*2);
            p[2]=uint8((y*2+z*24)%256);
            p[3]=255;
        }
        data=NewBuffer(texels.size(),VK_BUFFER_USAGE_TRANSFER_SRC_BIT,texels.data());
        auto planeView=View(image,info.format,VK_IMAGE_VIEW_TYPE_2D,nullptr,1,1,6);
        VkImageViewSlicedCreateInfoEXT section{VK_STRUCTURE_TYPE_IMAGE_VIEW_SLICED_CREATE_INFO_EXT};
        section.sliceOffset=4;
        section.sliceCount=8;
        auto window=View(image,info.format,VK_IMAGE_VIEW_TYPE_3D,&section);
        VkSamplerCreateInfo nearest{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        auto sampler=Sampler(nearest);
        auto set=SetLayout({{0,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr},
                            {1,VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr},
                            {2,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr}});
        table=Allocate(set,{{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,2},{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,1}});
        WriteImage(table,0,canvas);
        WriteView(table,1,planeView,sampler,VK_IMAGE_LAYOUT_GENERAL);
        WriteView(table,2,window,VK_NULL_HANDLE,VK_IMAGE_LAYOUT_GENERAL,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
        layout=Layout({set});
        pipeline=Compute(layout,"124_VolumeViews/Volume.comp");
    }

    void Record(VkCommandBuffer cmd) override
    {
        if (!frame) {
            Transition(cmd,image,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_GENERAL);
            VkBufferImageCopy copy{};
            copy.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
            copy.imageExtent={side,side,slices};
            vkCmdCopyBufferToImage(cmd,data->buffer,image,VK_IMAGE_LAYOUT_GENERAL,1,&copy);
            Barrier(cmd,VK_PIPELINE_STAGE_2_COPY_BIT,VK_ACCESS_2_TRANSFER_WRITE_BIT,
                    VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,VK_ACCESS_2_SHADER_READ_BIT);
        }
        Canvas(cmd,VK_IMAGE_LAYOUT_GENERAL);
        Dispatch(cmd,pipeline,layout,table);
    }
};

MODERN_DEMO(VolumeViews)
