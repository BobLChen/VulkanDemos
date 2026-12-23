#include "../common/modern/Lab.h"

using namespace modern;

class AddressCommands final : public Lab
{
public:
    explicit AddressCommands(const std::vector<std::string>& args)
        : Lab(args, "114  /  Address Commands", "Device address commands / copy memory indirect",
              "Direct\0Indirect\0Stripe shuffle\0", 3)
    {
        profile.Need(profile.v12.bufferDeviceAddress, "bufferDeviceAddress");
        Extension("VK_KHR_device_address_commands");
        profile.Attach(dac);
        profile.Need(dac.deviceAddressCommands, "deviceAddressCommands");
        Extension("VK_KHR_copy_memory_indirect");
        profile.Attach(copy);
        profile.Need(copy.indirectMemoryCopy, "indirectMemoryCopy");
    }

    VkPhysicalDeviceDeviceAddressCommandsFeaturesKHR dac{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_ADDRESS_COMMANDS_FEATURES_KHR};
    VkPhysicalDeviceCopyMemoryIndirectFeaturesKHR copy{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COPY_MEMORY_INDIRECT_FEATURES_KHR};

    static constexpr uint32 count = 64;
    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkDescriptorSet table;
    Buffer *from, *to, *jobs, *groups;

    void Build() override
    {
        const auto flags = VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
        from = NewBuffer(count*4,flags | VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
        to = NewBuffer(count*4,flags | VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        jobs = NewBuffer(count*sizeof(VkCopyMemoryIndirectCommandKHR),flags | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT);
        VkDispatchIndirectCommand size{(extent.width+7)/8,(extent.height+7)/8,1};
        groups = NewBuffer(sizeof(size), flags | VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT, &size);
        MODERN_CHECK(from->Map());
        MODERN_CHECK(to->Map());
        MODERN_CHECK(jobs->Map());
        auto set = SetLayout({{0,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr},
                              {1,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr}});
        table = Allocate(set, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1},{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1}});
        WriteImage(table,0,canvas);
        WriteBuffer(table,1,to);
        layout = Layout({set});
        pipeline = Compute(layout,"114_AddressCommands/Columns.comp");
    }

    uint32 Source(uint32 i) const { return mode == 2 ? (i*11+frame)%count : i; }

    void Record(VkCommandBuffer cmd) override
    {
        const auto src=Address(from), dst=Address(to);
        for (uint32 i=0; i<count; ++i) {
            static_cast<uint32*>(from->mapped)[i] = (i+frame)%count;
            static_cast<VkCopyMemoryIndirectCommandKHR*>(jobs->mapped)[i] = {src+Source(i)*4, dst+i*4, 4};
        }
        if (mode == 0) {
            VkDeviceMemoryCopyKHR region{VK_STRUCTURE_TYPE_DEVICE_MEMORY_COPY_KHR};
            region.srcRange = {src, count*4};
            region.dstRange = {dst, count*4};
            region.srcFlags = VK_ADDRESS_COMMAND_FULLY_BOUND_BIT_KHR;
            region.dstFlags = VK_ADDRESS_COMMAND_FULLY_BOUND_BIT_KHR | VK_ADDRESS_COMMAND_STORAGE_BUFFER_USAGE_BIT_KHR;
            VkCopyDeviceMemoryInfoKHR transfer{VK_STRUCTURE_TYPE_COPY_DEVICE_MEMORY_INFO_KHR};
            transfer.regionCount = 1;
            transfer.pRegions = &region;
            MODERN_DEVICE(vkCmdCopyMemoryKHR)(cmd,&transfer);
        } else {
            VkCopyMemoryIndirectInfoKHR transfer{VK_STRUCTURE_TYPE_COPY_MEMORY_INDIRECT_INFO_KHR};
            transfer.copyCount = count;
            transfer.copyAddressRange = {Address(jobs),jobs->size,sizeof(VkCopyMemoryIndirectCommandKHR)};
            MODERN_DEVICE(vkCmdCopyMemoryIndirectKHR)(cmd,&transfer);
        }
        Barrier(cmd,VK_PIPELINE_STAGE_2_COPY_BIT | VK_PIPELINE_STAGE_2_COPY_INDIRECT_BIT_KHR,VK_ACCESS_2_TRANSFER_WRITE_BIT,
                VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
                VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_HOST_READ_BIT);
        Canvas(cmd,VK_IMAGE_LAYOUT_GENERAL);
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pipeline);
        vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,layout,0,1,&table,0,nullptr);
        const auto p=Params();
        vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_ALL,0,sizeof(p),&p);
        VkDispatchIndirect2InfoKHR dispatch{VK_STRUCTURE_TYPE_DISPATCH_INDIRECT_2_INFO_KHR};
        dispatch.addressRange = {Address(groups),groups->size};
        dispatch.addressFlags = VK_ADDRESS_COMMAND_FULLY_BOUND_BIT_KHR;
        MODERN_DEVICE(vkCmdDispatchIndirect2KHR)(cmd,&dispatch);
        stats = "64 addresses / 256 bytes";
    }

    bool CheckResult() override
    {
        for (uint32 i=0; i<count; ++i)
            if (static_cast<uint32*>(to->mapped)[i] != (Source(i)+frame)%count) return false;
        return true;
    }
};

MODERN_DEMO(AddressCommands)
