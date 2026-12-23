#include "../common/modern/Lab.h"
#include "../common/modern/Rays.h"

using namespace modern;

// 把三个着色器组的句柄按步幅排入绑定表，再比较 Record 中直接传参和从设备地址读取参数的两条路径。
class TracePipelineDemo final : public Rays
{
public:
    explicit TracePipelineDemo(const std::vector<std::string>& cmdLine)
        : Rays(cmdLine, "101  /  Trace Pipeline", "Ray tracing pipeline / position fetch / maintenance1",
              "Direct\0Indirect 2\0Triangle normals\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_deferred_host_operations");
        deviceExtensions.push_back("VK_KHR_acceleration_structure");
        deviceExtensions.push_back("VK_KHR_ray_tracing_pipeline");
        deviceExtensions.push_back("VK_KHR_ray_tracing_position_fetch");
        deviceExtensions.push_back("VK_KHR_ray_tracing_maintenance1");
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
        VkPhysicalDeviceRayTracingMaintenance1FeaturesKHR supportedMaint = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_MAINTENANCE_1_FEATURES_KHR};
        supported.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedAcceleration;
        supportedAcceleration.pNext = &supportedRt;
        supportedRt.pNext = &supportedFetch;
        supportedFetch.pNext = &supportedMaint;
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
        if (!supportedMaint.rayTracingMaintenance1)
        {
            return "rayTracingMaintenance1";
        }
        if (!supportedMaint.rayTracingPipelineTraceRaysIndirect2)
        {
            return "rayTracingPipelineTraceRaysIndirect2";
        }

        m_Vulkan12.bufferDeviceAddress = VK_TRUE;
        m_Acceleration.accelerationStructure = VK_TRUE;
        m_Rt.rayTracingPipeline = VK_TRUE;
        m_Fetch.rayTracingPositionFetch = VK_TRUE;
        m_Maint.rayTracingMaintenance1 = VK_TRUE;
        m_Maint.rayTracingPipelineTraceRaysIndirect2 = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Acceleration;
        m_Acceleration.pNext = &m_Rt;
        m_Rt.pNext = &m_Fetch;
        m_Fetch.pNext = &m_Maint;
        m_Maint.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        CreateRayPipeline("101_TracePipeline/Camera.rgen", "101_TracePipeline/Sky.rmiss",
            "101_TracePipeline/Crystal.rchit");
        VkTraceRaysIndirectCommand2KHR command{};
        command.raygenShaderRecordAddress = m_RayGen.deviceAddress;
        command.raygenShaderRecordSize = m_RayGen.size;
        command.missShaderBindingTableAddress = m_Miss.deviceAddress;
        command.missShaderBindingTableSize = m_Miss.size;
        command.missShaderBindingTableStride = m_Miss.stride;
        command.hitShaderBindingTableAddress = m_Hit.deviceAddress;
        command.hitShaderBindingTableSize = m_Hit.size;
        command.hitShaderBindingTableStride = m_Hit.stride;
        command.width = m_Extent.width;
        command.height = m_Extent.height;
        command.depth = 1;
        m_Address = Address(NewBuffer(sizeof(command),
            VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, &command));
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
        auto m_Address = Address(sbt);
        const auto start = (m_Address + align - 1) & ~(align - 1);
        for (int i = 0; i < 3; ++i)
        {
            std::memcpy(static_cast<uint8*>(sbt->mapped) + (start - m_Address) + i * stride,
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
        if (m_Mode == 0)
        {
            MODERN_DEVICE(
                vkCmdTraceRaysKHR)(cmd, &m_RayGen, &m_Miss, &m_Hit, &m_Callable, m_Extent.width, m_Extent.height, 1);
        }
        else
        {
            MODERN_DEVICE(vkCmdTraceRaysIndirect2KHR)(cmd, m_Address);
        }
        m_Stats = "Three SBT regions / stride " + std::to_string(m_Hit.stride);
    }

private:
    VkPhysicalDeviceAccelerationStructureFeaturesKHR m_Acceleration{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
    VkPhysicalDeviceRayTracingPipelineFeaturesKHR m_Rt{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR};
    VkPhysicalDeviceRayTracingPositionFetchFeaturesKHR m_Fetch{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_POSITION_FETCH_FEATURES_KHR};
    VkPhysicalDeviceRayTracingMaintenance1FeaturesKHR m_Maint{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_MAINTENANCE_1_FEATURES_KHR};
    VkDeviceAddress                 m_Address = 0;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkStridedDeviceAddressRegionKHR m_RayGen{};
    VkStridedDeviceAddressRegionKHR m_Miss{};
    VkStridedDeviceAddressRegionKHR m_Hit{};
    VkStridedDeviceAddressRegionKHR m_Callable{};
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<TracePipelineDemo>(cmdLine);
}
