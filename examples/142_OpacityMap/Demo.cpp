#include "../common/modern/Lab.h"
#include "../common/modern/Trace.h"

using namespace modern;

class OpacityMap final : public Trace
{
public:
    explicit OpacityMap(const std::vector<std::string>& args)
        : Trace(args, "142  /  Opacity Map", "VK_KHR_opacity_micromap",
              "Cutout\0Surface ID\0Wireframe\0", 3)
    {
        RequirePipeline();
        for (const auto& arg:args) if (arg=="--predecessor") ext=true;
        if (ext) {
            Extension("VK_EXT_opacity_micromap");
            profile.Attach(previous);
            profile.Need(previous.micromap,"micromap");
        } else {
            Extension("VK_KHR_device_address_commands");
            profile.Attach(addressCommands);
            profile.Need(addressCommands.deviceAddressCommands,"deviceAddressCommands");
            Extension("VK_KHR_opacity_micromap");
            profile.Attach(opacity);
            profile.Need(opacity.micromap,"micromap");
        }
    }

    bool ext=false;
    VkPhysicalDeviceOpacityMicromapFeaturesEXT previous{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPACITY_MICROMAP_FEATURES_EXT};
    VkAccelerationStructureTrianglesOpacityMicromapEXT extLink{
        VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_TRIANGLES_OPACITY_MICROMAP_EXT};
    VkMicromapUsageEXT extUsage{24,3,VK_OPACITY_MICROMAP_FORMAT_2_STATE_EXT};
    VkPhysicalDeviceDeviceAddressCommandsFeaturesKHR addressCommands{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_ADDRESS_COMMANDS_FEATURES_KHR};
    VkPhysicalDeviceOpacityMicromapFeaturesKHR opacity{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPACITY_MICROMAP_FEATURES_KHR};

    VkAccelerationStructureTrianglesOpacityMicromapKHR link{
        VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_TRIANGLES_OPACITY_MICROMAP_KHR};

    VkDeviceAddress Upload(const void* source,VkDeviceSize length)
    {
        auto* data=NewBuffer(length+127,ext?VK_BUFFER_USAGE_MICROMAP_BUILD_INPUT_READ_ONLY_BIT_EXT |
            VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT:input);
        MODERN_CHECK(data->Map());
        auto address=Address(data);
        auto aligned=(address+127)&~VkDeviceAddress(127);
        std::memcpy(static_cast<uint8*>(data->mapped)+(aligned-address),source,size_t(length));
        return aligned;
    }

    void BuildExt(VkAccelerationStructureGeometryKHR& geometry,VkDeviceAddress data,VkDeviceAddress triangles)
    {
        VkMicromapBuildInfoEXT info{VK_STRUCTURE_TYPE_MICROMAP_BUILD_INFO_EXT};
        info.type=VK_MICROMAP_TYPE_OPACITY_MICROMAP_EXT;
        info.mode=VK_BUILD_MICROMAP_MODE_BUILD_EXT;
        info.usageCountsCount=1;
        info.pUsageCounts=&extUsage;
        info.data.deviceAddress=data;
        info.triangleArray.deviceAddress=triangles;
        info.triangleArrayStride=sizeof(VkMicromapTriangleEXT);
        VkMicromapBuildSizesInfoEXT sizes{VK_STRUCTURE_TYPE_MICROMAP_BUILD_SIZES_INFO_EXT};
        MODERN_DEVICE(vkGetMicromapBuildSizesEXT)(m_Device,VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,&info,&sizes);
        auto* storage=NewBuffer(sizes.micromapSize,VK_BUFFER_USAGE_MICROMAP_STORAGE_BIT_EXT |
            VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,nullptr,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VkMicromapCreateInfoEXT create{VK_STRUCTURE_TYPE_MICROMAP_CREATE_INFO_EXT};
        create.type=info.type;
        create.buffer=storage->buffer;
        create.size=sizes.micromapSize;
        MODERN_CHECK(MODERN_DEVICE(vkCreateMicromapEXT)(m_Device,&create,nullptr,&extLink.micromap));
        Defer([this]() { MODERN_DEVICE(vkDestroyMicromapEXT)(m_Device,extLink.micromap,nullptr); });
        VkDeviceSize align=Properties<VkPhysicalDeviceAccelerationStructurePropertiesKHR>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR).minAccelerationStructureScratchOffsetAlignment;
        auto* scratch=NewBuffer(sizes.buildScratchSize+align,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
            VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,nullptr,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        info.scratchData.deviceAddress=(Address(scratch)+align-1)&~(align-1);
        info.dstMicromap=extLink.micromap;
        std::unique_ptr<vk_demo::DVKCommandBuffer> batch(vk_demo::DVKCommandBuffer::Create(m_VulkanDevice,m_CommandPool));
        batch->Begin();
        MODERN_DEVICE(vkCmdBuildMicromapsEXT)(batch->cmdBuffer,1,&info);
        Barrier(batch->cmdBuffer,VK_PIPELINE_STAGE_2_MICROMAP_BUILD_BIT_EXT,VK_ACCESS_2_MICROMAP_WRITE_BIT_EXT,
            VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,VK_ACCESS_2_MICROMAP_READ_BIT_EXT);
        batch->Submit();
        extLink.indexType=VK_INDEX_TYPE_NONE_KHR;
        extLink.usageCountsCount=1;
        extLink.pUsageCounts=&extUsage;
        geometry.geometry.triangles.pNext=&extLink;
    }

    void Triangles(VkAccelerationStructureGeometryKHR& geometry) override
    {
        constexpr uint32 count=24;
        VkMicromapTriangleKHR triangles[count]{};
        uint32 bits[count*2]{};
        for (uint32 i=0;i<count;++i) {
            // Level 3 gives 64 one-bit microtriangles, or 8 bytes per face.
            triangles[i]={8*i,3,VK_OPACITY_MICROMAP_FORMAT_2_STATE_KHR};
            bits[2*i]=i%2 ? 0x3c3cc3c3u : 0xf0f00f0fu;
            bits[2*i+1]=~bits[2*i];
        }
        if (ext) {
            BuildExt(geometry,Upload(bits,sizeof(bits)),Upload(triangles,sizeof(triangles)));
            return;
        }
        VkMicromapUsageKHR usage{count,3,VK_OPACITY_MICROMAP_FORMAT_2_STATE_KHR};
        VkAccelerationStructureGeometryMicromapDataKHR map{
            VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_MICROMAP_DATA_KHR};
        map.usageCountsCount=1;
        map.pUsageCounts=&usage;
        map.data=Upload(bits,sizeof(bits));
        map.triangleArray=Upload(triangles,sizeof(triangles));
        map.triangleArrayStride=sizeof(triangles[0]);
        VkAccelerationStructureGeometryKHR source{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR,&map};
        source.geometryType=VK_GEOMETRY_TYPE_MICROMAP_KHR;
        VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
        info.type=VK_ACCELERATION_STRUCTURE_TYPE_OPACITY_MICROMAP_KHR;
        info.geometryCount=1;
        info.pGeometries=&source;
        VkAccelerationStructureBuildSizesInfoKHR sizes{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
        MODERN_DEVICE(vkGetAccelerationStructureBuildSizesKHR)(m_Device,
            VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR,&info,nullptr,&sizes);
        auto* storage=NewBuffer(sizes.accelerationStructureSize+255,VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR |
            VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,nullptr,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VkAccelerationStructureCreateInfo2KHR create{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_2_KHR};
        create.type=info.type;
        create.addressRange={(Address(storage)+255)&~VkDeviceAddress(255),sizes.accelerationStructureSize};
        MODERN_CHECK(MODERN_DEVICE(vkCreateAccelerationStructure2KHR)(m_Device,&create,nullptr,&link.micromap));
        Defer([this]() { MODERN_DEVICE(vkDestroyAccelerationStructureKHR)(m_Device,link.micromap,nullptr); });
        VkDeviceSize align=Properties<VkPhysicalDeviceAccelerationStructurePropertiesKHR>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR).minAccelerationStructureScratchOffsetAlignment;
        auto* scratch=NewBuffer(sizes.buildScratchSize+align,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
            VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,nullptr,VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        info.scratchData.deviceAddress=(Address(scratch)+align-1)&~(align-1);
        info.dstAccelerationStructure=link.micromap;
        const VkAccelerationStructureBuildRangeInfoKHR* range=nullptr;
        std::unique_ptr<vk_demo::DVKCommandBuffer> batch(vk_demo::DVKCommandBuffer::Create(m_VulkanDevice,m_CommandPool));
        batch->Begin();
        MODERN_DEVICE(vkCmdBuildAccelerationStructuresKHR)(batch->cmdBuffer,1,&info,&range);
        Barrier(batch->cmdBuffer,VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
            VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
            VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
        batch->Submit();
        link.indexType=VK_INDEX_TYPE_NONE_KHR;
        geometry.geometry.triangles.pNext=&link;
    }

    void Build() override
    {
        Pipeline("101_TracePipeline/Camera.rgen","101_TracePipeline/Sky.rmiss","142_OpacityMap/Facet.rchit",
                 VK_PIPELINE_CREATE_RAY_TRACING_OPACITY_MICROMAP_BIT_KHR);
        stats=ext?"EXT / 1,536 opacity bits":"KHR / 1,536 opacity bits";
    }
};

MODERN_DEMO(OpacityMap)
