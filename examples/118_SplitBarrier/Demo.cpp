#include "../common/modern/Lab.h"
#include "../common/modern/Kernel.h"

using namespace modern;

class SplitBarrier final : public Kernel
{
public:
    explicit SplitBarrier(const std::vector<std::string>& args)
        : Kernel(args, "118  /  Split Barrier", "Split barrier / partitioned subgroup",
              "Input\0Transpose\0Partition mean\0", 3)
    {
        Extension("VK_EXT_shader_split_barrier");
        profile.Attach(split);
        profile.Need(split.shaderSplitBarrier, "shaderSplitBarrier");
        Extension("VK_EXT_shader_subgroup_partitioned");
        profile.Attach(part);
        profile.Need(part.shaderSubgroupPartitioned, "shaderSubgroupPartitioned");
    }

    VkPhysicalDeviceShaderSplitBarrierFeaturesEXT split{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SPLIT_BARRIER_FEATURES_EXT};
    VkPhysicalDeviceShaderSubgroupPartitionedFeaturesEXT part{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_PARTITIONED_FEATURES_EXT};

    void Build() override
    {
        Output();
        pipeline = Compute(layout, "118_SplitBarrier/Main.comp");
    }
};

MODERN_DEMO(SplitBarrier)
