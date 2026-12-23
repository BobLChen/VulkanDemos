#include "../common/modern/Lab.h"

using namespace modern;

// 给三种尺寸查询设置不同的输入规模。这里返回的是存储和临时空间需求，
// 程序不会真正构建这些结构。
class AccelerationSizesDemo final : public Lab
{
public:
    explicit AccelerationSizesDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "143  /  Acceleration Sizes", "NV_cluster_acceleration_structure / partitioned AS",
              "Triangle clusters\0Cluster BLAS\0Partitioned TLAS\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_deferred_host_operations");
        deviceExtensions.push_back("VK_KHR_acceleration_structure");
        deviceExtensions.push_back("VK_NV_cluster_acceleration_structure");
        deviceExtensions.push_back("VK_NV_partitioned_acceleration_structure");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan13Features supportedVulkan13 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceAccelerationStructureFeaturesKHR supportedAcceleration = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
        VkPhysicalDeviceClusterAccelerationStructureFeaturesNV supportedClusters = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CLUSTER_ACCELERATION_STRUCTURE_FEATURES_NV};
        VkPhysicalDevicePartitionedAccelerationStructureFeaturesNV supportedParts = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PARTITIONED_ACCELERATION_STRUCTURE_FEATURES_NV};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedAcceleration;
        supportedAcceleration.pNext = &supportedClusters;
        supportedClusters.pNext = &supportedParts;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan12.bufferDeviceAddress)
        {
            return "bufferDeviceAddress";
        }
        if (!supportedAcceleration.accelerationStructure)
        {
            return "accelerationStructure";
        }
        if (!supportedClusters.clusterAccelerationStructure)
        {
            return "clusterAccelerationStructure";
        }
        if (!supportedParts.partitionedAccelerationStructure)
        {
            return "partitionedAccelerationStructure";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan12.bufferDeviceAddress = VK_TRUE;
        m_Acceleration.accelerationStructure = VK_TRUE;
        m_Clusters.clusterAccelerationStructure = VK_TRUE;
        m_Parts.partitionedAccelerationStructure = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Acceleration;
        m_Acceleration.pNext = &m_Clusters;
        m_Clusters.pNext = &m_Parts;
        m_Parts.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        auto limits = Properties<VkPhysicalDeviceClusterAccelerationStructurePropertiesNV>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CLUSTER_ACCELERATION_STRUCTURE_PROPERTIES_NV);
        m_MaxFaces = limits.maxTrianglesPerCluster < 64 ? limits.maxTrianglesPerCluster : 64;
        m_MaxVertices = limits.maxVerticesPerCluster < 64 ? limits.maxVerticesPerCluster : 64;
        auto partition = Properties<VkPhysicalDevicePartitionedAccelerationStructurePropertiesNV>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PARTITIONED_ACCELERATION_STRUCTURE_PROPERTIES_NV);
        if (partition.maxPartitionCount < 64)
        {
            throw std::runtime_error("Need 64 partitions");
        }
        m_Layout = Layout();

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("143_AccelerationSizes/Budget.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    VkAccelerationStructureBuildSizesInfoKHR Size(uint32 n)
    {
        VkAccelerationStructureBuildSizesInfoKHR sizes{
            VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
        if (m_Mode == 2)
        {
            VkPartitionedAccelerationStructureInstancesInputNV scene{
                VK_STRUCTURE_TYPE_PARTITIONED_ACCELERATION_STRUCTURE_INSTANCES_INPUT_NV};
            scene.instanceCount = n;
            scene.maxInstancePerPartitionCount = 64;
            scene.partitionCount = n / 64;
            MODERN_DEVICE(vkGetPartitionedAccelerationStructuresBuildSizesNV)(m_Device, &scene, &sizes);
        }
        else
        {
            VkClusterAccelerationStructureInputInfoNV request{
                VK_STRUCTURE_TYPE_CLUSTER_ACCELERATION_STRUCTURE_INPUT_INFO_NV};
            request.opMode = VK_CLUSTER_ACCELERATION_STRUCTURE_OP_MODE_IMPLICIT_DESTINATIONS_NV;
            VkClusterAccelerationStructureTriangleClusterInputNV triangles{
                VK_STRUCTURE_TYPE_CLUSTER_ACCELERATION_STRUCTURE_TRIANGLE_CLUSTER_INPUT_NV};
            VkClusterAccelerationStructureClustersBottomLevelInputNV trees{
                VK_STRUCTURE_TYPE_CLUSTER_ACCELERATION_STRUCTURE_CLUSTERS_BOTTOM_LEVEL_INPUT_NV};
            if (m_Mode == 0)
            {
                request.maxAccelerationStructureCount = n;
                request.opType = VK_CLUSTER_ACCELERATION_STRUCTURE_OP_TYPE_BUILD_TRIANGLE_CLUSTER_NV;
                triangles.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
                triangles.maxClusterUniqueGeometryCount = 1;
                triangles.maxClusterTriangleCount = m_MaxFaces;
                triangles.maxClusterVertexCount = m_MaxVertices;
                triangles.maxTotalTriangleCount = n * m_MaxFaces;
                triangles.maxTotalVertexCount = n * m_MaxVertices;
                request.opInput.pTriangleClusters = &triangles;
            }
            else
            {
                request.maxAccelerationStructureCount = n / 64;
                request.opType = VK_CLUSTER_ACCELERATION_STRUCTURE_OP_TYPE_BUILD_CLUSTERS_BOTTOM_LEVEL_NV;
                trees.maxTotalClusterCount = n;
                trees.maxClusterCountPerAccelerationStructure = 64;
                request.opInput.pClustersBottomLevel = &trees;
            }
            MODERN_DEVICE(vkGetClusterAccelerationStructureBuildSizesNV)(m_Device, &request, &sizes);
        }
        return sizes;
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        uint32 count = 64u << uint32(m_Value * 6.f + .5f);
        auto sizes = Size(count);
        auto upper = Size(4096);
        m_Bytes = sizes.accelerationStructureSize;
        m_Stats = std::to_string(count) + " items / " + std::to_string(m_Bytes / 1024) + " KB";
        auto pc = Params();
        const float scale = float(upper.accelerationStructureSize + upper.buildScratchSize);
        if (!scale)
        {
            throw std::runtime_error("No acceleration structure storage");
        }
        pc.data[0] = float(m_Bytes) / scale;
        pc.data[1] = float(sizes.buildScratchSize) / scale;
        pc.data[2] = float(count) / 4096;
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo colorTarget = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        colorTarget.imageView = m_Canvas->imageView;
        colorTarget.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorTarget.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorTarget.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorTarget.clearValue.color = {{0.013f, 0.024f, 0.053f, 1.0f}};

        VkRenderingInfo rendering = {VK_STRUCTURE_TYPE_RENDERING_INFO};
        rendering.renderArea.extent = m_Extent;
        rendering.layerCount = 1;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachments = &colorTarget;
        vkCmdBeginRendering(cmd, &rendering);
        Viewport(cmd);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(pc), &pc);
        vkCmdDraw(cmd, 3, 1, 0, 0);
        vkCmdEndRendering(cmd);
    }

    virtual bool CheckResult() override
    {
        return m_Bytes != 0;
    }

private:
    VkPhysicalDeviceAccelerationStructureFeaturesKHR m_Acceleration{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};
    VkPhysicalDeviceClusterAccelerationStructureFeaturesNV m_Clusters{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CLUSTER_ACCELERATION_STRUCTURE_FEATURES_NV};
    VkPhysicalDevicePartitionedAccelerationStructureFeaturesNV m_Parts{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PARTITIONED_ACCELERATION_STRUCTURE_FEATURES_NV};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    uint32                          m_MaxFaces = 0;
    uint32                          m_MaxVertices = 0;
    VkDeviceSize                    m_Bytes = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<AccelerationSizesDemo>(cmdLine);
}
