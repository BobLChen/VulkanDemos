#include "../common/modern/Lab.h"
#include "../common/modern/DeviceMemory.h"

using namespace modern;

class PageableMemory final : public DeviceMemory
{
public:
    explicit PageableMemory(const std::vector<std::string>& args)
        : DeviceMemory(args, "123  /  Pageable Memory", "Zero initialize / pageable device local memory",
              "Low priority\0Balanced\0High priority\0", 3)
    {
        profile.Core14();
        profile.Need(profile.v14.maintenance5, "maintenance5");
        profile.Need(profile.v12.bufferDeviceAddress, "bufferDeviceAddress");
        Extension("VK_EXT_memory_priority");
        profile.Attach(priority);
        profile.Need(priority.memoryPriority, "memoryPriority");
        Extension("VK_EXT_pageable_device_local_memory");
        profile.Attach(page);
        profile.Need(page.pageableDeviceLocalMemory, "pageableDeviceLocalMemory");
        Extension("VK_EXT_zero_initialize_device_memory");
        profile.Attach(zero);
        profile.Need(zero.zeroInitializeDeviceMemory, "zeroInitializeDeviceMemory");
    }

    VkPhysicalDeviceMemoryPriorityFeaturesEXT priority{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_PRIORITY_FEATURES_EXT};
    VkPhysicalDevicePageableDeviceLocalMemoryFeaturesEXT page{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PAGEABLE_DEVICE_LOCAL_MEMORY_FEATURES_EXT};
    VkPhysicalDeviceZeroInitializeDeviceMemoryFeaturesEXT zero{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ZERO_INITIALIZE_DEVICE_MEMORY_FEATURES_EXT};

    Allocation data;
    Buffer* readback;
    VkDescriptorSet table;
    VkPipelineLayout layout;
    VkPipeline pipeline;
    static constexpr uint32 cells = 256;
    bool clean = false;

    void Build() override
    {
        VkMemoryPriorityAllocateInfoEXT hint{VK_STRUCTURE_TYPE_MEMORY_PRIORITY_ALLOCATE_INFO_EXT};
        hint.priority = 0.5f;
        data = AllocateBuffer(cells*4,VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT |
            VK_BUFFER_USAGE_2_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_2_TRANSFER_DST_BIT,
            false,~0u,VK_MEMORY_ALLOCATE_ZERO_INITIALIZE_BIT_EXT,&hint);
        readback = NewBuffer(data.size,VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        MODERN_CHECK(readback->Map());
        auto set=SetLayout({{0,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr},
                            {1,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr}});
        table=Allocate(set,{{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1},{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1}});
        WriteImage(table,0,canvas);
        VkDescriptorBufferInfo info{data.buffer,0,data.size};
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet=table;
        write.dstBinding=1;
        write.descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        write.descriptorCount=1;
        write.pBufferInfo=&info;
        vkUpdateDescriptorSets(m_Device,1,&write,0,nullptr);
        layout=Layout({set});
        pipeline=Compute(layout,"123_PageableMemory/Pages.comp");
    }

    void Record(VkCommandBuffer cmd) override
    {
        MODERN_DEVICE(vkSetDeviceMemoryPriorityEXT)(m_Device,data.memory,.1f+float(mode)*.4f);
        if (!frame) {
            VkBufferCopy range{0,0,data.size};
            vkCmdCopyBuffer(cmd,data.buffer,readback->buffer,1,&range);
            Barrier(cmd,VK_PIPELINE_STAGE_2_COPY_BIT,VK_ACCESS_2_TRANSFER_READ_BIT|VK_ACCESS_2_TRANSFER_WRITE_BIT,
                VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT|VK_PIPELINE_STAGE_2_HOST_BIT,
                VK_ACCESS_2_TRANSFER_WRITE_BIT|VK_ACCESS_2_HOST_READ_BIT);
        }
        vkCmdFillBuffer(cmd,data.buffer,0,data.size,0);
        Barrier(cmd,VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT,VK_ACCESS_2_TRANSFER_WRITE_BIT,
                VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT,VK_ACCESS_2_TRANSFER_WRITE_BIT);
        const uint32 n=8u+uint32(value*16);
        vkCmdFillBuffer(cmd,data.buffer,4*((frame*5+mode*64)%(cells-n)),n*4,1);
        Barrier(cmd,VK_PIPELINE_STAGE_2_ALL_TRANSFER_BIT,VK_ACCESS_2_TRANSFER_WRITE_BIT,
                VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,VK_ACCESS_2_SHADER_READ_BIT);
        Canvas(cmd,VK_IMAGE_LAYOUT_GENERAL);
        Dispatch(cmd,pipeline,layout,table);
    }

    void AfterPresent() override
    {
        if (!frame) {
            auto* words=static_cast<const uint32*>(readback->mapped);
            clean=std::all_of(words,words+cells,[](uint32 word) { return word==0; });
        }
        stats=std::string(clean?"256/256 zero":"Zero check failed")+" / priority "+std::to_string(.1f+.4f*mode);
    }
    bool CheckResult() override { return clean; }
};

MODERN_DEMO(PageableMemory)
