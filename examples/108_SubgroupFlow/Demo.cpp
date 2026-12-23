#include "../common/modern/Lab.h"
#include "../common/modern/Kernel.h"

using namespace modern;

class SubgroupFlow final : public Kernel
{
public:
    explicit SubgroupFlow(const std::vector<std::string>& args)
        : Kernel(args, "108  /  Subgroup Flow", "VK_KHR_shader_subgroup_uniform_control_flow",
              "Majority\0Active lanes\0Leaders\0", 3)
    {
        Extension("VK_KHR_shader_subgroup_uniform_control_flow");
        profile.Attach(flow);
        profile.Need(flow.shaderSubgroupUniformControlFlow, "shaderSubgroupUniformControlFlow");
    }

    VkPhysicalDeviceShaderSubgroupUniformControlFlowFeaturesKHR flow{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_SUBGROUP_UNIFORM_CONTROL_FLOW_FEATURES_KHR};

    void Build() override
    {
        Output();
        auto g=Properties<VkPhysicalDeviceSubgroupProperties>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES);
        if (!(g.supportedOperations & VK_SUBGROUP_FEATURE_BALLOT_BIT))
            throw std::runtime_error("Subgroup ballot required");
        pipeline=Compute(layout,"108_SubgroupFlow/Main.comp");
        stats=std::to_string(g.subgroupSize) + " lanes / subgroup";
    }
};

MODERN_DEMO(SubgroupFlow)
