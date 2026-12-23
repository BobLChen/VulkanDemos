#include "../common/modern/Lab.h"
#include "../common/modern/Rays.h"

using namespace modern;

// 先构建透明度微映射。Triangles 在构建底层结构前接入索引和映射，
// 决定哪些微三角形参与命中。
class OpacityMapDemo final : public Rays
{
public:
    explicit OpacityMapDemo(const std::vector<std::string>& cmdLine)
        : Rays(cmdLine, "142  /  Opacity Map", "VK_KHR_opacity_micromap", "Cutout\0Surface ID\0Wireframe\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_deferred_host_operations");
        deviceExtensions.push_back("VK_KHR_acceleration_structure");
        deviceExtensions.push_back("VK_KHR_ray_tracing_pipeline");
        deviceExtensions.push_back("VK_KHR_ray_tracing_position_fetch");
        for (const auto& arg : cmdLine)
        {
            if (arg == "--predecessor")
            {
                m_Ext = true;
            }
        }
        if (m_Ext)
        {
            deviceExtensions.push_back("VK_EXT_opacity_micromap");
        }
        else
        {
            deviceExtensions.push_back("VK_KHR_device_address_commands");
            deviceExtensions.push_back("VK_KHR_opacity_micromap");
        }
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        if (m_Ext)
        {
            VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
            VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
                VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
            VkPhysicalDeviceAccelerationStructureFeaturesKHR supportedAcceleration = {
                VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
            VkPhysicalDeviceRayTracingPipelineFeaturesKHR supportedRt = {
                VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR};
            VkPhysicalDeviceRayTracingPositionFetchFeaturesKHR supportedFetch = {
                VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_POSITION_FETCH_FEATURES_KHR};
            VkPhysicalDeviceOpacityMicromapFeaturesEXT supportedPrevious = {
                VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPACITY_MICROMAP_FEATURES_EXT};
            supported.pNext = &supportedVulkan12;
            supportedVulkan12.pNext = &supportedAcceleration;
            supportedAcceleration.pNext = &supportedRt;
            supportedRt.pNext = &supportedFetch;
            supportedFetch.pNext = &supportedPrevious;
            vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

            if (!supportedVulkan12.bufferDeviceAddress)
            {
                return "bufferDeviceAddress";
            }
            if (!supportedAcceleration.accelerationStructure)
            {
                return "accelerationStructure";
            }
            if (!supportedRt.rayTracingPipeline)
            {
                return "rayTracingPipeline";
            }
            if (!supportedFetch.rayTracingPositionFetch)
            {
                return "rayTracingPositionFetch";
            }
            if (!supportedPrevious.micromap)
            {
                return "micromap";
            }

            m_Vulkan12.bufferDeviceAddress = VK_TRUE;
            m_Acceleration.accelerationStructure = VK_TRUE;
            m_Rt.rayTracingPipeline = VK_TRUE;
            m_Fetch.rayTracingPositionFetch = VK_TRUE;
            m_Previous.micromap = VK_TRUE;

                m_DeviceFeatures.pNext = &m_Acceleration;
            m_Acceleration.pNext = &m_Rt;
            m_Rt.pNext = &m_Fetch;
            m_Fetch.pNext = &m_Previous;
            m_Previous.pNext = &m_Vulkan13;
            return nullptr;
        }

        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceAccelerationStructureFeaturesKHR supportedAcceleration = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
        VkPhysicalDeviceRayTracingPipelineFeaturesKHR supportedRt = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR};
        VkPhysicalDeviceRayTracingPositionFetchFeaturesKHR supportedFetch = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_POSITION_FETCH_FEATURES_KHR};
        VkPhysicalDeviceDeviceAddressCommandsFeaturesKHR supportedAddressCommands = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_ADDRESS_COMMANDS_FEATURES_KHR};
        VkPhysicalDeviceOpacityMicromapFeaturesKHR supportedOpacity = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPACITY_MICROMAP_FEATURES_KHR};
        supported.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedAcceleration;
        supportedAcceleration.pNext = &supportedRt;
        supportedRt.pNext = &supportedFetch;
        supportedFetch.pNext = &supportedAddressCommands;
        supportedAddressCommands.pNext = &supportedOpacity;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan12.bufferDeviceAddress)
        {
            return "bufferDeviceAddress";
        }
        if (!supportedAcceleration.accelerationStructure)
        {
            return "accelerationStructure";
        }
        if (!supportedRt.rayTracingPipeline)
        {
            return "rayTracingPipeline";
        }
        if (!supportedFetch.rayTracingPositionFetch)
        {
            return "rayTracingPositionFetch";
        }
        if (!supportedAddressCommands.deviceAddressCommands)
        {
            return "deviceAddressCommands";
        }
        if (!supportedOpacity.micromap)
        {
            return "micromap";
        }

        m_Vulkan12.bufferDeviceAddress = VK_TRUE;
        m_Acceleration.accelerationStructure = VK_TRUE;
        m_Rt.rayTracingPipeline = VK_TRUE;
        m_Fetch.rayTracingPositionFetch = VK_TRUE;
        m_AddressCommands.deviceAddressCommands = VK_TRUE;
        m_Opacity.micromap = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Acceleration;
        m_Acceleration.pNext = &m_Rt;
        m_Rt.pNext = &m_Fetch;
        m_Fetch.pNext = &m_AddressCommands;
        m_AddressCommands.pNext = &m_Opacity;
        m_Opacity.pNext = &m_Vulkan13;
        return nullptr;
    }

    VkDeviceAddress Upload(const void* source, VkDeviceSize length)
    {
        auto* data = NewBuffer(length + 127, m_Ext ? VK_BUFFER_USAGE_MICROMAP_BUILD_INPUT_READ_ONLY_BIT_EXT |
                                                         VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT
                                                   : input);
        MODERN_CHECK(data->Map());
        auto address = Address(data);
        auto aligned = (address + 127) & ~VkDeviceAddress(127);
        std::memcpy(static_cast<uint8*>(data->mapped) + (aligned - address), source, size_t(length));
        return aligned;
    }

    void BuildExt(VkAccelerationStructureGeometryKHR& geometry, VkDeviceAddress data, VkDeviceAddress triangles)
    {
        VkMicromapBuildInfoEXT info{VK_STRUCTURE_TYPE_MICROMAP_BUILD_INFO_EXT};
        info.type = VK_MICROMAP_TYPE_OPACITY_MICROMAP_EXT;
        info.mode = VK_BUILD_MICROMAP_MODE_BUILD_EXT;
        info.usageCountsCount = 1;
        info.pUsageCounts = &m_ExtUsage;
        info.data.deviceAddress = data;
        info.triangleArray.deviceAddress = triangles;
        info.triangleArrayStride = sizeof(VkMicromapTriangleEXT);
        VkMicromapBuildSizesInfoEXT sizes{VK_STRUCTURE_TYPE_MICROMAP_BUILD_SIZES_INFO_EXT};
        MODERN_DEVICE(
            vkGetMicromapBuildSizesEXT)(m_Device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &sizes);
        auto* storage = NewBuffer(sizes.micromapSize,
            VK_BUFFER_USAGE_MICROMAP_STORAGE_BIT_EXT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VkMicromapCreateInfoEXT create{VK_STRUCTURE_TYPE_MICROMAP_CREATE_INFO_EXT};
        create.type = info.type;
        create.buffer = storage->buffer;
        create.size = sizes.micromapSize;
        MODERN_CHECK(MODERN_DEVICE(vkCreateMicromapEXT)(m_Device, &create, nullptr, &m_ExtLink.micromap));
        Defer(
            [this]()
            {
                MODERN_DEVICE(vkDestroyMicromapEXT)(m_Device, m_ExtLink.micromap, nullptr);
            });
        VkDeviceSize align = Properties<VkPhysicalDeviceAccelerationStructurePropertiesKHR>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR)
                                 .minAccelerationStructureScratchOffsetAlignment;
        auto* scratch = NewBuffer(sizes.buildScratchSize + align,
            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        info.scratchData.deviceAddress = (Address(scratch) + align - 1) & ~(align - 1);
        info.dstMicromap = m_ExtLink.micromap;
        std::unique_ptr<vk_demo::DVKCommandBuffer> batch(
            vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool));
        batch->Begin();
        MODERN_DEVICE(vkCmdBuildMicromapsEXT)(batch->cmdBuffer, 1, &info);
        Barrier(batch->cmdBuffer, VK_PIPELINE_STAGE_2_MICROMAP_BUILD_BIT_EXT, VK_ACCESS_2_MICROMAP_WRITE_BIT_EXT,
            VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR, VK_ACCESS_2_MICROMAP_READ_BIT_EXT);
        batch->Submit();
        m_ExtLink.indexType = VK_INDEX_TYPE_NONE_KHR;
        m_ExtLink.usageCountsCount = 1;
        m_ExtLink.pUsageCounts = &m_ExtUsage;
        geometry.geometry.triangles.pNext = &m_ExtLink;
    }

    virtual void Triangles(VkAccelerationStructureGeometryKHR& geometry) override
    {
        constexpr uint32 count = 24;
        VkMicromapTriangleKHR triangles[count]{};
        uint32 bits[count * 2]{};
        for (uint32 i = 0; i < count; ++i)
        {
            // Level 3 gives 64 one-bit microtriangles, or 8 bytes per face.
            triangles[i] = {8 * i, 3, VK_OPACITY_MICROMAP_FORMAT_2_STATE_KHR};
            bits[2 * i] = i % 2 ? 0x3c3cc3c3u : 0xf0f00f0fu;
            bits[2 * i + 1] = ~bits[2 * i];
        }
        if (m_Ext)
        {
            BuildExt(geometry, Upload(bits, sizeof(bits)), Upload(triangles, sizeof(triangles)));
            return;
        }
        VkMicromapUsageKHR usage{count, 3, VK_OPACITY_MICROMAP_FORMAT_2_STATE_KHR};
        VkAccelerationStructureGeometryMicromapDataKHR map{
            VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_MICROMAP_DATA_KHR};
        map.usageCountsCount = 1;
        map.pUsageCounts = &usage;
        map.data = Upload(bits, sizeof(bits));
        map.triangleArray = Upload(triangles, sizeof(triangles));
        map.triangleArrayStride = sizeof(triangles[0]);
        VkAccelerationStructureGeometryKHR source{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR, &map};
        source.geometryType = VK_GEOMETRY_TYPE_MICROMAP_KHR;
        VkAccelerationStructureBuildGeometryInfoKHR info{
            VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
        info.type = VK_ACCELERATION_STRUCTURE_TYPE_OPACITY_MICROMAP_KHR;
        info.geometryCount = 1;
        info.pGeometries = &source;
        VkAccelerationStructureBuildSizesInfoKHR sizes{
            VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
        MODERN_DEVICE(vkGetAccelerationStructureBuildSizesKHR)(m_Device,
            VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, nullptr, &sizes);
        auto* storage = NewBuffer(sizes.accelerationStructureSize + 255,
            VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
            nullptr, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        VkAccelerationStructureCreateInfo2KHR create{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_2_KHR};
        create.type = info.type;
        create.addressRange = {(Address(storage) + 255) & ~VkDeviceAddress(255), sizes.accelerationStructureSize};
        MODERN_CHECK(
            MODERN_DEVICE(vkCreateAccelerationStructure2KHR)(m_Device, &create, nullptr, &m_Link.micromap));
        Defer(
            [this]()
            {
                MODERN_DEVICE(vkDestroyAccelerationStructureKHR)(m_Device, m_Link.micromap, nullptr);
            });
        VkDeviceSize align = Properties<VkPhysicalDeviceAccelerationStructurePropertiesKHR>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR)
                                 .minAccelerationStructureScratchOffsetAlignment;
        auto* scratch = NewBuffer(sizes.buildScratchSize + align,
            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, nullptr,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
        info.scratchData.deviceAddress = (Address(scratch) + align - 1) & ~(align - 1);
        info.dstAccelerationStructure = m_Link.micromap;
        const VkAccelerationStructureBuildRangeInfoKHR* range = nullptr;
        std::unique_ptr<vk_demo::DVKCommandBuffer> batch(
            vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool));
        batch->Begin();
        MODERN_DEVICE(vkCmdBuildAccelerationStructuresKHR)(batch->cmdBuffer, 1, &info, &range);
        Barrier(batch->cmdBuffer, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
            VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR,
            VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
            VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
        batch->Submit();
        m_Link.indexType = VK_INDEX_TYPE_NONE_KHR;
        geometry.geometry.triangles.pNext = &m_Link;
    }

    virtual void Build() override
    {
        CreateRayPipeline("101_TracePipeline/Camera.rgen", "101_TracePipeline/Sky.rmiss",
            "142_OpacityMap/Facet.rchit", VK_PIPELINE_CREATE_RAY_TRACING_OPACITY_MICROMAP_BIT_KHR);
        m_Stats = m_Ext ? "EXT / 1,536 opacity bits" : "KHR / 1,536 opacity bits";
    }

    void CreateRayPipeline(const char* ray, const char* sky, const char* surface, VkPipelineCreateFlags flags = 0)
    {
        Scene(VK_SHADER_STAGE_RAYGEN_BIT_KHR, VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_DATA_ACCESS_BIT_KHR);
        const VkShaderStageFlagBits kinds[] = {VK_SHADER_STAGE_RAYGEN_BIT_KHR, VK_SHADER_STAGE_MISS_BIT_KHR,
            VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR};
        const char* files[] = {ray, sky, surface};
        VkPipelineShaderStageCreateInfo stages[3] = {};
        VkRayTracingShaderGroupCreateInfoKHR groups[3] = {};
        for (uint32 i = 0; i < 3; ++i)
        {
            stages[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            stages[i].stage = kinds[i];
            stages[i].module = Module(files[i], kinds[i]);
            stages[i].pName = "main";
            auto& group = groups[i];
            group.sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR;
            group.type = i < 2 ? VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR
                               : VK_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT_GROUP_KHR;
            group.generalShader = i < 2 ? i : VK_SHADER_UNUSED_KHR;
            group.closestHitShader = i == 2 ? i : VK_SHADER_UNUSED_KHR;
            group.anyHitShader = group.intersectionShader = VK_SHADER_UNUSED_KHR;
        }
        VkRayTracingPipelineCreateInfoKHR info{VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_CREATE_INFO_KHR};
        info.stageCount = info.groupCount = 3;
        info.pStages = stages;
        info.pGroups = groups;
        info.maxPipelineRayRecursionDepth = 1;
        info.layout = m_Layout;
        info.flags = flags;
        MODERN_CHECK(MODERN_DEVICE(vkCreateRayTracingPipelinesKHR)(m_Device, VK_NULL_HANDLE, m_PipelineCache, 1,
            &info, nullptr, &m_Pipeline));
        Own(m_Pipeline);

        CreateShaderBindingTable();
    }

    void CreateShaderBindingTable()
    {
        auto props = Properties<VkPhysicalDeviceRayTracingPipelinePropertiesKHR>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR);
        // 驱动返回的句柄紧密相邻，绑定表中的每个区域还要满足基地址对齐。
        const VkDeviceSize align = props.shaderGroupBaseAlignment, bytes = props.shaderGroupHandleSize;
        const VkDeviceSize stride = (bytes + align - 1) & ~(align - 1);
        std::vector<uint8> handles(bytes * 3);
        MODERN_CHECK(MODERN_DEVICE(
            vkGetRayTracingShaderGroupHandlesKHR)(m_Device, m_Pipeline, 0, 3, handles.size(), handles.data()));
        auto* sbt = NewBuffer(3 * stride + align - 1,
            VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
        MODERN_CHECK(sbt->Map());
        auto address = Address(sbt);
        const auto start = (address + align - 1) & ~(align - 1);
        for (int i = 0; i < 3; ++i)
        {
            std::memcpy(static_cast<uint8*>(sbt->mapped) + (start - address) + i * stride,
                handles.data() + i * bytes, bytes);
        }
        m_RayGen = {start, stride, stride};
        m_Miss = {start + stride, stride, stride};
        m_Hit = {start + 2 * stride, stride, stride};
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const auto p = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        MODERN_DEVICE(
            vkCmdTraceRaysKHR)(cmd, &m_RayGen, &m_Miss, &m_Hit, &m_Callable, m_Extent.width, m_Extent.height, 1);
    }

private:
    bool                            m_Ext = false;
    VkPhysicalDeviceAccelerationStructureFeaturesKHR m_Acceleration{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
    VkPhysicalDeviceRayTracingPipelineFeaturesKHR m_Rt{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR};
    VkPhysicalDeviceRayTracingPositionFetchFeaturesKHR m_Fetch{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_POSITION_FETCH_FEATURES_KHR};
    VkPhysicalDeviceOpacityMicromapFeaturesEXT m_Previous{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPACITY_MICROMAP_FEATURES_EXT};
    VkAccelerationStructureTrianglesOpacityMicromapEXT m_ExtLink{
        VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_TRIANGLES_OPACITY_MICROMAP_EXT};
    VkMicromapUsageEXT              m_ExtUsage{24, 3, VK_OPACITY_MICROMAP_FORMAT_2_STATE_EXT};
    VkPhysicalDeviceDeviceAddressCommandsFeaturesKHR m_AddressCommands{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DEVICE_ADDRESS_COMMANDS_FEATURES_KHR};
    VkPhysicalDeviceOpacityMicromapFeaturesKHR m_Opacity{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_OPACITY_MICROMAP_FEATURES_KHR};
    VkAccelerationStructureTrianglesOpacityMicromapKHR m_Link{
        VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_TRIANGLES_OPACITY_MICROMAP_KHR};
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkStridedDeviceAddressRegionKHR m_RayGen{};
    VkStridedDeviceAddressRegionKHR m_Miss{};
    VkStridedDeviceAddressRegionKHR m_Hit{};
    VkStridedDeviceAddressRegionKHR m_Callable{};
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<OpacityMapDemo>(cmdLine);
}
