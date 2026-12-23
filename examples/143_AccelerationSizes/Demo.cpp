#include "../common/modern/Lab.h"
#include "../common/modern/Rays.h"

using namespace modern;

class AccelerationSizes final : public Rays
{
public:
    explicit AccelerationSizes(const std::vector<std::string>& args)
        : Rays(args, "143  /  Acceleration Sizes", "NV_cluster_acceleration_structure / partitioned AS",
              "Triangle clusters\0Cluster BLAS\0Partitioned TLAS\0", 3)
    {
        RequireScene();
        Extension("VK_NV_cluster_acceleration_structure");
        profile.Attach(clusters);
        profile.Need(clusters.clusterAccelerationStructure, "clusterAccelerationStructure");
        Extension("VK_NV_partitioned_acceleration_structure");
        profile.Attach(parts);
        profile.Need(parts.partitionedAccelerationStructure, "partitionedAccelerationStructure");
    }

    VkPhysicalDeviceClusterAccelerationStructureFeaturesNV clusters{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CLUSTER_ACCELERATION_STRUCTURE_FEATURES_NV};
    VkPhysicalDevicePartitionedAccelerationStructureFeaturesNV parts{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PARTITIONED_ACCELERATION_STRUCTURE_FEATURES_NV};

    VkPipeline pipeline;
    uint32 maxFaces=0;
    uint32 maxVertices=0;
    VkDeviceSize bytes=0;

    void Build() override
    {
        auto limits=Properties<VkPhysicalDeviceClusterAccelerationStructurePropertiesNV>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CLUSTER_ACCELERATION_STRUCTURE_PROPERTIES_NV);
        maxFaces=limits.maxTrianglesPerCluster<64?limits.maxTrianglesPerCluster:64;
        maxVertices=limits.maxVerticesPerCluster<64?limits.maxVerticesPerCluster:64;
        auto partition=Properties<VkPhysicalDevicePartitionedAccelerationStructurePropertiesNV>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PARTITIONED_ACCELERATION_STRUCTURE_PROPERTIES_NV);
        if (partition.maxPartitionCount<64) throw std::runtime_error("Need 64 partitions");
        layout=Layout();
        pipeline=Graphics(layout,"73_DynamicRendering/Screen.vert","143_AccelerationSizes/Budget.frag");
    }

    VkAccelerationStructureBuildSizesInfoKHR Size(uint32 n)
    {
        VkAccelerationStructureBuildSizesInfoKHR sizes{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
        if (mode==2) {
            VkPartitionedAccelerationStructureInstancesInputNV scene{
                VK_STRUCTURE_TYPE_PARTITIONED_ACCELERATION_STRUCTURE_INSTANCES_INPUT_NV};
            scene.instanceCount=n;
            scene.maxInstancePerPartitionCount=64;
            scene.partitionCount=n/64;
            MODERN_DEVICE(vkGetPartitionedAccelerationStructuresBuildSizesNV)(m_Device,&scene,&sizes);
        } else {
            VkClusterAccelerationStructureInputInfoNV request{VK_STRUCTURE_TYPE_CLUSTER_ACCELERATION_STRUCTURE_INPUT_INFO_NV};
            request.opMode=VK_CLUSTER_ACCELERATION_STRUCTURE_OP_MODE_IMPLICIT_DESTINATIONS_NV;
            VkClusterAccelerationStructureTriangleClusterInputNV triangles{
                VK_STRUCTURE_TYPE_CLUSTER_ACCELERATION_STRUCTURE_TRIANGLE_CLUSTER_INPUT_NV};
            VkClusterAccelerationStructureClustersBottomLevelInputNV trees{
                VK_STRUCTURE_TYPE_CLUSTER_ACCELERATION_STRUCTURE_CLUSTERS_BOTTOM_LEVEL_INPUT_NV};
            if (mode==0) {
                request.maxAccelerationStructureCount=n;
                request.opType=VK_CLUSTER_ACCELERATION_STRUCTURE_OP_TYPE_BUILD_TRIANGLE_CLUSTER_NV;
                triangles.vertexFormat=VK_FORMAT_R32G32B32_SFLOAT;
                triangles.maxClusterUniqueGeometryCount=1;
                triangles.maxClusterTriangleCount=maxFaces;
                triangles.maxClusterVertexCount=maxVertices;
                triangles.maxTotalTriangleCount=n*maxFaces;
                triangles.maxTotalVertexCount=n*maxVertices;
                request.opInput.pTriangleClusters=&triangles;
            } else {
                request.maxAccelerationStructureCount=n/64;
                request.opType=VK_CLUSTER_ACCELERATION_STRUCTURE_OP_TYPE_BUILD_CLUSTERS_BOTTOM_LEVEL_NV;
                trees.maxTotalClusterCount=n;
                trees.maxClusterCountPerAccelerationStructure=64;
                request.opInput.pClustersBottomLevel=&trees;
            }
            MODERN_DEVICE(vkGetClusterAccelerationStructureBuildSizesNV)(m_Device,&request,&sizes);
        }
        return sizes;
    }

    void Record(VkCommandBuffer cmd) override
    {
        uint32 count=64u<<uint32(value*6.f+.5f);
        auto sizes=Size(count);
        auto upper=Size(4096);
        bytes=sizes.accelerationStructureSize;
        stats=std::to_string(count)+" items / "+std::to_string(bytes/1024)+" KB";
        auto pc=Params();
        const float scale=float(upper.accelerationStructureSize+upper.buildScratchSize);
        if (!scale) throw std::runtime_error("No acceleration structure storage");
        pc.data[0]=float(bytes)/scale;
        pc.data[1]=float(sizes.buildScratchSize)/scale;
        pc.data[2]=float(count)/4096;
        Begin(cmd);
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);
        vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_ALL,0,sizeof(pc),&pc);
        vkCmdDraw(cmd,3,1,0,0);
        End(cmd);
    }
    bool CheckResult() override { return bytes!=0; }
};

MODERN_DEMO(AccelerationSizes)
