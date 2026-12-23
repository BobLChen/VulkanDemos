#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"
#include <algorithm>
#include <cmath>

using namespace modern;

class OpticalFlow final : public Images
{
public:
    explicit OpticalFlow(const std::vector<std::string>& args)
        : Images(args, "147  /  Optical Flow", "NV_optical_flow / signed 10.5 vectors",
              "Input\0Reference\0Flow\0", 3)
    {
        profile.extraQueues=VK_QUEUE_OPTICAL_FLOW_BIT_NV;
        Extension("VK_NV_optical_flow");
        profile.Attach(flow);
        profile.Need(flow.opticalFlow, "opticalFlow");
    }

    VkPhysicalDeviceOpticalFlowFeaturesNV flow{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPTICAL_FLOW_FEATURES_NV};

    static constexpr uint32 w=512,h=288,grid=4,total=(w/grid)*(h/grid);
    VkDescriptorSet table;
    VkPipelineLayout layout;
    VkPipeline pipeline;
    int median=0;

    void Format(VkOpticalFlowUsageFlagsNV usage,VkFormat required)
    {
        auto query=MODERN_INSTANCE(vkGetPhysicalDeviceOpticalFlowImageFormatsNV);
        VkOpticalFlowImageFormatInfoNV format{VK_STRUCTURE_TYPE_OPTICAL_FLOW_IMAGE_FORMAT_INFO_NV};
        format.usage=usage;
        uint32 count=0;
        MODERN_CHECK(query(gpu,&format,&count,nullptr));
        std::vector<VkOpticalFlowImageFormatPropertiesNV> formats(count,
            {VK_STRUCTURE_TYPE_OPTICAL_FLOW_IMAGE_FORMAT_PROPERTIES_NV});
        MODERN_CHECK(query(gpu,&format,&count,formats.data()));
        for (const auto& entry:formats) if (entry.format==required) return;
        throw std::runtime_error("Optical flow format not available");
    }

    void Build() override
    {
        auto props=Properties<VkPhysicalDeviceOpticalFlowPropertiesNV>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPTICAL_FLOW_PROPERTIES_NV);
        if (!(props.supportedOutputGridSizes & VK_OPTICAL_FLOW_GRID_SIZE_4X4_BIT_NV) ||
            w<props.minWidth || h<props.minHeight || w>props.maxWidth || h>props.maxHeight)
            throw std::runtime_error("Optical flow grid or size not supported");
        uint32 count=0;
        vkGetPhysicalDeviceQueueFamilyProperties(gpu,&count,nullptr);
        std::vector<VkQueueFamilyProperties> families(count);
        vkGetPhysicalDeviceQueueFamilyProperties(gpu,&count,families.data());
        uint32 family=0;
        for (;family<count;++family) {
            auto flags=families[family].queueFlags;
            if ((flags & VK_QUEUE_OPTICAL_FLOW_BIT_NV) && (flags & VK_QUEUE_TRANSFER_BIT)) break;
        }
        if (family==count) throw std::runtime_error("Need flow queue with transfer capability");
        Format(VK_OPTICAL_FLOW_USAGE_INPUT_BIT_NV,VK_FORMAT_R8_UNORM);
        Format(VK_OPTICAL_FLOW_USAGE_OUTPUT_BIT_NV,VK_FORMAT_R16G16_SFIXED5_NV);

        VkImage images[3];
        VkImageView views[3];
        for (int i=0;i<3;++i) {
            bool result=i==2;
            VkOpticalFlowImageFormatInfoNV usage{VK_STRUCTURE_TYPE_OPTICAL_FLOW_IMAGE_FORMAT_INFO_NV};
            usage.usage=result?VK_OPTICAL_FLOW_USAGE_OUTPUT_BIT_NV:VK_OPTICAL_FLOW_USAGE_INPUT_BIT_NV;
            VkImageCreateInfo image{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,&usage};
            image.imageType=VK_IMAGE_TYPE_2D;
            image.format=result?VK_FORMAT_R16G16_SFIXED5_NV:VK_FORMAT_R8_UNORM;
            image.extent=result?VkExtent3D{w/grid,h/grid,1}:VkExtent3D{w,h,1};
            image.mipLevels=image.arrayLayers=1;
            image.samples=VK_SAMPLE_COUNT_1_BIT;
            image.usage=result?(VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_STORAGE_BIT):
                               (VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT);
            images[i]=CreateImage(image);
            views[i]=View(images[i],image.format,VK_IMAGE_VIEW_TYPE_2D);
        }
        VkOpticalFlowSessionCreateInfoNV create{VK_STRUCTURE_TYPE_OPTICAL_FLOW_SESSION_CREATE_INFO_NV};
        create.width=w; create.height=h;
        create.imageFormat=VK_FORMAT_R8_UNORM;
        create.flowVectorFormat=VK_FORMAT_R16G16_SFIXED5_NV;
        create.outputGridSize=VK_OPTICAL_FLOW_GRID_SIZE_4X4_BIT_NV;
        create.performanceLevel=VK_OPTICAL_FLOW_PERFORMANCE_LEVEL_SLOW_NV;
        VkOpticalFlowSessionNV session;
        MODERN_CHECK(MODERN_DEVICE(vkCreateOpticalFlowSessionNV)(m_Device,&create,nullptr,&session));
        Defer([this,session]() { MODERN_DEVICE(vkDestroyOpticalFlowSessionNV)(m_Device,session,nullptr); });
        const VkOpticalFlowSessionBindingPointNV points[]={VK_OPTICAL_FLOW_SESSION_BINDING_POINT_INPUT_NV,
            VK_OPTICAL_FLOW_SESSION_BINDING_POINT_REFERENCE_NV,VK_OPTICAL_FLOW_SESSION_BINDING_POINT_FLOW_VECTOR_NV};
        for (int i=0;i<3;++i) MODERN_CHECK(MODERN_DEVICE(vkBindOpticalFlowSessionImageNV)(
            m_Device,session,points[i],views[i],VK_IMAGE_LAYOUT_GENERAL));

        std::vector<uint8> pair(2*w*h);
        for (int y=0;y<int(h);++y) for (int x=0;x<int(w);++x) {
            int dx=x-int(w/2),dy=y-int(h/2);
            int level=(dx*dx+dy*dy<97*97) ? 164 : 58;
            pair[y*w+x]=uint8(level+int(25*std::sin(x*.19+y*.12))+int(24*std::cos(y*.29-x*.095))
                              +int((uint32(x*97+y*53)*2654435761u)>>27));
            pair[w*h+y*w+(x+8)%w]=pair[y*w+x];
        }
        auto* upload=NewBuffer(pair.size(),VK_BUFFER_USAGE_TRANSFER_SRC_BIT,pair.data());
        auto* result=NewBuffer(total*4,VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        MODERN_CHECK(result->Map());
        VkQueue queue;
        vkGetDeviceQueue(m_Device,family,0,&queue);
        VkCommandPool pool;
        VkCommandPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        poolInfo.queueFamilyIndex=family;
        MODERN_CHECK(vkCreateCommandPool(m_Device,&poolInfo,nullptr,&pool));
        Defer([this,pool]() { vkDestroyCommandPool(m_Device,pool,nullptr); });
        VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        alloc.commandPool=pool;
        alloc.commandBufferCount=1;
        VkCommandBuffer cmd;
        MODERN_CHECK(vkAllocateCommandBuffers(m_Device,&alloc,&cmd));
        VkCommandBufferBeginInfo start{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        MODERN_CHECK(vkBeginCommandBuffer(cmd,&start));
        VkBufferImageCopy region{};
        region.imageSubresource={VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
        region.imageExtent={w,h,1};
        for (int i=0;i<2;++i) {
            region.bufferOffset=i*w*h;
            Transition(cmd,images[i],VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(cmd,upload->buffer,images[i],VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,1,&region);
            Transition(cmd,images[i],VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,VK_IMAGE_LAYOUT_GENERAL);
        }
        Transition(cmd,images[2],VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_GENERAL);
        VkOpticalFlowExecuteInfoNV run{VK_STRUCTURE_TYPE_OPTICAL_FLOW_EXECUTE_INFO_NV};
        run.flags=VK_OPTICAL_FLOW_EXECUTE_DISABLE_TEMPORAL_HINTS_BIT_NV;
        MODERN_DEVICE(vkCmdOpticalFlowExecuteNV)(cmd,session,&run);
        Transition(cmd,images[2],VK_IMAGE_LAYOUT_GENERAL,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        region.bufferOffset=0;
        region.imageExtent={w/grid,h/grid,1};
        vkCmdCopyImageToBuffer(cmd,images[2],VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,result->buffer,1,&region);
        Barrier(cmd,VK_PIPELINE_STAGE_2_COPY_BIT,VK_ACCESS_2_TRANSFER_WRITE_BIT,
                VK_PIPELINE_STAGE_2_HOST_BIT,VK_ACCESS_2_HOST_READ_BIT);
        MODERN_CHECK(vkEndCommandBuffer(cmd));
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount=1;
        submit.pCommandBuffers=&cmd;
        MODERN_CHECK(vkQueueSubmit(queue,1,&submit,VK_NULL_HANDLE));
        MODERN_CHECK(vkQueueWaitIdle(queue));
        auto* vectors=static_cast<int16_t*>(result->mapped);
        std::vector<int> dx(total);
        for (uint32 i=0;i<total;++i) dx[i]=vectors[2*i];
        std::nth_element(dx.begin(),dx.begin()+total/2,dx.end());
        median=dx[total/2];
        stats="Median X "+std::to_string(float(median)/32.f)+" px / shift 8";
        auto set=SetLayout({{0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_FRAGMENT_BIT},
                            {1,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_FRAGMENT_BIT}});
        table=Allocate(set,{{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,2}});
        WriteBuffer(table,0,NewBuffer(pair.size(),VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,pair.data()));
        WriteBuffer(table,1,NewBuffer(total*4,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,result->mapped));
        layout=Layout({set});
        pipeline=Graphics(layout,"73_DynamicRendering/Screen.vert","147_OpticalFlow/Motion.frag");
    }
    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        Draw(cmd,pipeline,layout,3,1,table);
        End(cmd);
    }
    bool CheckResult() override { return std::abs(std::abs(median)-8*32)<=32; }
};

MODERN_DEMO(OpticalFlow)
