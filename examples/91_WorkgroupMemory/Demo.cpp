#include "../common/modern/Lab.h"
#include "../common/modern/Kernel.h"

using namespace modern;

class WorkgroupMemory final : public Kernel
{
public:
    explicit WorkgroupMemory(const std::vector<std::string>& args)
        : Kernel(args, "91  /  Workgroup Memory", "zeroInitializeWorkgroupMemory / subgroup arithmetic",
              "Source\0Tile average\0Subgroup average\0", 3)
    {
        profile.Need(profile.v13.shaderZeroInitializeWorkgroupMemory, "shaderZeroInitializeWorkgroupMemory");
        profile.Need(profile.v13.subgroupSizeControl, "subgroupSizeControl");
        profile.Need(profile.v13.computeFullSubgroups, "computeFullSubgroups");
    }


    void Build() override
    {
        Output();
        auto ops = Properties<VkPhysicalDeviceSubgroupProperties>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES);
        if (!(ops.supportedOperations & VK_SUBGROUP_FEATURE_ARITHMETIC_BIT))
            throw std::runtime_error("Subgroup arithmetic missing");
        auto props = Properties<VkPhysicalDeviceVulkan13Properties>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_PROPERTIES);
        if (props.minSubgroupSize > 64 || !(props.requiredSubgroupSizeStages & VK_SHADER_STAGE_COMPUTE_BIT))
            throw std::runtime_error("Required compute subgroup size unsupported");
        VkPipelineShaderStageRequiredSubgroupSizeCreateInfo group{
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_REQUIRED_SUBGROUP_SIZE_CREATE_INFO};
        group.requiredSubgroupSize = props.minSubgroupSize;
        pipeline = Compute(layout, "91_WorkgroupMemory/Main.comp", nullptr, 0, &group);
        stats = "64 threads / subgroup " + std::to_string(group.requiredSubgroupSize);
    }
};

MODERN_DEMO(WorkgroupMemory)
