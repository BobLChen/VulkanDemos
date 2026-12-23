#include "../common/modern/Lab.h"
#include "../common/modern/Rays.h"

using namespace modern;

// 分别提取库和最终管线中的三个组句柄。按相同组顺序逐字节比较，再把最终句柄排入绑定表。
class RayLibraryDemo final : public Rays
{
public:
    explicit RayLibraryDemo(const std::vector<std::string>& cmdLine)
        : Rays(cmdLine, "141  /  Ray Library", "EXT_pipeline_library_group_handles", "Jade\0Gold\0Edge light\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_deferred_host_operations");
        deviceExtensions.push_back("VK_KHR_acceleration_structure");
        deviceExtensions.push_back("VK_KHR_ray_tracing_pipeline");
        deviceExtensions.push_back("VK_KHR_ray_tracing_position_fetch");
        deviceExtensions.push_back("VK_KHR_pipeline_library");
        deviceExtensions.push_back("VK_EXT_pipeline_library_group_handles");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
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
        VkPhysicalDevicePipelineLibraryGroupHandlesFeaturesEXT supportedGroups = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_LIBRARY_GROUP_HANDLES_FEATURES_EXT};
        supported.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedAcceleration;
        supportedAcceleration.pNext = &supportedRt;
        supportedRt.pNext = &supportedFetch;
        supportedFetch.pNext = &supportedGroups;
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
        if (!supportedGroups.pipelineLibraryGroupHandles)
        {
            return "pipelineLibraryGroupHandles";
        }

        m_Vulkan12.bufferDeviceAddress = VK_TRUE;
        m_Acceleration.accelerationStructure = VK_TRUE;
        m_Rt.rayTracingPipeline = VK_TRUE;
        m_Fetch.rayTracingPositionFetch = VK_TRUE;
        m_Groups.pipelineLibraryGroupHandles = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Acceleration;
        m_Acceleration.pNext = &m_Rt;
        m_Rt.pNext = &m_Fetch;
        m_Fetch.pNext = &m_Groups;
        m_Groups.pNext = &m_Vulkan13;
        return nullptr;
    }

    void CreatePipeline(VkRayTracingPipelineCreateInfoKHR& info)
    {
        VkRayTracingPipelineInterfaceCreateInfoKHR api{
            VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_INTERFACE_CREATE_INFO_KHR};
        api.maxPipelineRayPayloadSize = 16;
        api.maxPipelineRayHitAttributeSize = 8;
        info.pLibraryInterface = &api;
        info.flags = VK_PIPELINE_CREATE_LIBRARY_BIT_KHR;
        VkPipeline library;
        MODERN_CHECK(MODERN_DEVICE(vkCreateRayTracingPipelinesKHR)(m_Device, VK_NULL_HANDLE, m_PipelineCache, 1,
            &info, nullptr, &library));
        Own(library);
        auto limits = Properties<VkPhysicalDeviceRayTracingPipelinePropertiesKHR>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR);
        auto query = MODERN_DEVICE(vkGetRayTracingShaderGroupHandlesKHR);
        std::vector<uint8> before(3 * limits.shaderGroupHandleSize), after(before.size());
        MODERN_CHECK(query(m_Device, library, 0, 3, before.size(), before.data()));

        VkPipelineLibraryCreateInfoKHR link{VK_STRUCTURE_TYPE_PIPELINE_LIBRARY_CREATE_INFO_KHR};
        link.libraryCount = 1;
        link.pLibraries = &library;
        info.pLibraryInfo = &link;
        info.flags = 0;
        info.stageCount = info.groupCount = 0;
        info.pStages = nullptr;
        info.pGroups = nullptr;
        MODERN_CHECK(MODERN_DEVICE(vkCreateRayTracingPipelinesKHR)(m_Device, VK_NULL_HANDLE, m_PipelineCache, 1,
            &info, nullptr, &m_Pipeline));
        Own(m_Pipeline);
        MODERN_CHECK(query(m_Device, m_Pipeline, 0, 3, after.size(), after.data()));
        if (before != after)
        {
            throw std::runtime_error("Ray library shader handles changed on link");
        }
        m_Stats = "3 of 3 shader handles stable";
    }

    virtual void Build() override
    {
        CreateRayPipeline("101_TracePipeline/Camera.rgen", "101_TracePipeline/Sky.rmiss",
            "141_RayLibrary/Finish.rchit");
    }

    void CreateRayPipeline(const char* ray, const char* sky, const char* surface, VkPipelineCreateFlags flags = 0)
    {
        Scene(VK_SHADER_STAGE_RAYGEN_BIT_KHR, VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_DATA_ACCESS_BIT_KHR);
        const VkShaderStageFlagBits kinds[] = {VK_SHADER_STAGE_RAYGEN_BIT_KHR, VK_SHADER_STAGE_MISS_BIT_KHR,
            VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR};
        const char* files[] = {ray, sky, surface};
        VkPipelineShaderStageCreateInfo stages[3] = {};
        VkRayTracingShaderGroupCreateInfoKHR shaderGroups[3] = {};
        for (uint32 i = 0; i < 3; ++i)
        {
            stages[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            stages[i].stage = kinds[i];
            stages[i].module = Module(files[i], kinds[i]);
            stages[i].pName = "main";
            auto& group = shaderGroups[i];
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
        info.pGroups = shaderGroups;
        info.maxPipelineRayRecursionDepth = 1;
        info.layout = m_Layout;
        info.flags = flags;
        CreatePipeline(info);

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
    VkPhysicalDeviceAccelerationStructureFeaturesKHR m_Acceleration{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
    VkPhysicalDeviceRayTracingPipelineFeaturesKHR m_Rt{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR};
    VkPhysicalDeviceRayTracingPositionFetchFeaturesKHR m_Fetch{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_POSITION_FETCH_FEATURES_KHR};
    VkPhysicalDevicePipelineLibraryGroupHandlesFeaturesEXT m_Groups{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_LIBRARY_GROUP_HANDLES_FEATURES_EXT};
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkStridedDeviceAddressRegionKHR m_RayGen{};
    VkStridedDeviceAddressRegionKHR m_Miss{};
    VkStridedDeviceAddressRegionKHR m_Hit{};
    VkStridedDeviceAddressRegionKHR m_Callable{};
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<RayLibraryDemo>(cmdLine);
}
