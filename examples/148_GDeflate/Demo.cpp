#include "../common/modern/Lab.h"
#include "../common/modern/DeviceMemory.h"

using namespace modern;

class GDeflate final : public DeviceMemory
{
public:
    explicit GDeflate(const std::vector<std::string>& args)
        : DeviceMemory(args, "148  /  GDeflate", "EXT_memory_decompression / NV_memory_decompression",
              "EXT direct\0NV direct\0EXT indirect\0", 3)
#include <cstring>
    {
        profile.Core14();
        profile.Need(profile.v14.maintenance5, "maintenance5");
        profile.Need(profile.v12.bufferDeviceAddress, "bufferDeviceAddress");
        Extension("VK_NV_memory_decompression");
        Extension("VK_EXT_memory_decompression");
        profile.Attach(feature);
        profile.Need(feature.memoryDecompression, "memoryDecompression");
    }

    VkPhysicalDeviceMemoryDecompressionFeaturesEXT feature{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_DECOMPRESSION_FEATURES_EXT};

    static constexpr uint32 bytes=32*(1+128);
    static constexpr auto method=VK_MEMORY_DECOMPRESSION_METHOD_GDEFLATE_1_0_BIT_EXT;
    VkPipeline pipeline;
    VkPipelineLayout layout;
    VkDescriptorSet table;
    Allocation source,dest,job,count;
    VkDecompressMemoryRegionEXT region{};
    uint32 matched=0;

    static uint32 Byte(uint32 index) { return ((index%32)*27+3)%139; }
    static uint32 Reverse(uint32 value,uint32 bits)
    {
        uint32 result=0;
        for (uint32 i=0;i<bits;++i) result=(result<<1)|((value>>i)&1);
        return result;
    }
    // One final fixed-code GDeflate block. Each lane emits a literal, a
    // 128-byte match at distance 32, then lane 0 emits the zero EOB code.
    void Tile(uint32* words)
    {
        for (uint32 i=0;i<96;++i) words[i]=0;
        for (uint32 i=0;i<32;++i) {
            uint32 code=Reverse(48+Byte(i),8);
            code|=Reverse(192,8)<<8; // Length symbol 280
            code|=13u<<16;           // 115 + 13
            code|=Reverse(9,5)<<20;  // Distance symbol 9
            code|=7u<<25;            // 25 + 7
            words[i]=i==0?(3u | (code<<3)):code;
        }
    }

    void Build() override
    {
        auto limits=Properties<VkPhysicalDeviceMemoryDecompressionPropertiesEXT>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MEMORY_DECOMPRESSION_PROPERTIES_EXT);
        if (!(limits.decompressionMethods & method)) throw std::runtime_error("Need GDeflate 1.0");
        const auto usage=VK_BUFFER_USAGE_2_MEMORY_DECOMPRESSION_BIT_EXT | VK_BUFFER_USAGE_2_STORAGE_BUFFER_BIT;
        source=AllocateBuffer(96*4,usage,true);
        dest=AllocateBuffer(bytes,usage,true);
        Tile(static_cast<uint32*>(source.cpu));
        region={source.address,dest.address,source.size,dest.size};
        job=AllocateBuffer(sizeof(region),VK_BUFFER_USAGE_2_INDIRECT_BUFFER_BIT,true);
        count=AllocateBuffer(4,VK_BUFFER_USAGE_2_INDIRECT_BUFFER_BIT,true);
        *static_cast<VkDecompressMemoryRegionEXT*>(job.cpu)=region;
        *static_cast<uint32*>(count.cpu)=1;
        auto set=SetLayout({{0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_FRAGMENT_BIT}});
        table=Allocate(set,{{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1}});
        VkDescriptorBufferInfo buffer{dest.buffer,0,dest.size};
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet=table;
        write.descriptorCount=1;
        write.descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        write.pBufferInfo=&buffer;
        vkUpdateDescriptorSets(m_Device,1,&write,0,nullptr);
        layout=Layout({set});
        pipeline=Graphics(layout,"73_DynamicRendering/Screen.vert","148_GDeflate/Rows.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        std::memset(dest.cpu,0xff,bytes);
        if (mode==0) {
            VkDecompressMemoryInfoEXT info{VK_STRUCTURE_TYPE_DECOMPRESS_MEMORY_INFO_EXT};
            info.decompressionMethod=method;
            info.regionCount=1;
            info.pRegions=&region;
            MODERN_DEVICE(vkCmdDecompressMemoryEXT)(cmd,&info);
        } else if (mode==1) {
            VkDecompressMemoryRegionNV nv{source.address,dest.address,source.size,dest.size,method};
            MODERN_DEVICE(vkCmdDecompressMemoryNV)(cmd,1,&nv);
        } else {
            MODERN_DEVICE(vkCmdDecompressMemoryIndirectCountEXT)(cmd,method,job.address,count.address,1,sizeof(region));
        }
        Barrier(cmd,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,VK_ACCESS_2_MEMORY_WRITE_BIT,
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
            VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_HOST_READ_BIT);
        Begin(cmd);
        Draw(cmd,pipeline,layout,3,1,table);
        End(cmd);
    }

    void AfterPresent() override
    {
        matched=0;
        for (uint32 i=0;i<bytes;++i) matched+=static_cast<uint8*>(dest.cpu)[i]==Byte(i);
        stats="384 B to 4128 B / "+std::to_string(matched)+" match";
    }
    bool CheckResult() override { return matched==bytes; }
};

MODERN_DEMO(GDeflate)
