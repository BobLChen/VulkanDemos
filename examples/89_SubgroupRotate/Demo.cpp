#include "../common/modern/Lab.h"
#include "../common/modern/Kernel.h"

using namespace modern;

class SubgroupRotate final : public Kernel
{
public:
    explicit SubgroupRotate(const std::vector<std::string>& args)
        : Kernel(args, "89  /  Subgroup Rotate", "Vulkan 1.4 / shaderSubgroupRotate",
              "Lane ID\0Rotate\0Clusters of 8\0", 3)
    {
        profile.Core14();
        profile.Need(profile.v14.shaderSubgroupRotate, "shaderSubgroupRotate");
        profile.Need(profile.v14.shaderSubgroupRotateClustered, "shaderSubgroupRotateClustered");
        profile.Need(profile.v13.subgroupSizeControl, "subgroupSizeControl");
        profile.Need(profile.v13.computeFullSubgroups, "computeFullSubgroups");
    }


    void Build() override
    {
        Output();
        auto props = Properties<VkPhysicalDeviceVulkan13Properties>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_PROPERTIES);
        uint32 size = props.minSubgroupSize;
        if (size < 8 || size > 64 || !(props.requiredSubgroupSizeStages & VK_SHADER_STAGE_COMPUTE_BIT))
            throw std::runtime_error("Requires 8..64 compute lanes");
        VkPipelineShaderStageRequiredSubgroupSizeCreateInfo group{
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_REQUIRED_SUBGROUP_SIZE_CREATE_INFO};
        group.requiredSubgroupSize = size;
        pipeline = Compute(layout, "89_SubgroupRotate/Main.comp", nullptr, 0, &group);
        stats = "Required subgroup size " + std::to_string(size);
    }
    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        Dispatch(cmd, pipeline, layout, table, (extent.width + 63) / 64, extent.height);
    }
};

MODERN_DEMO(SubgroupRotate)
