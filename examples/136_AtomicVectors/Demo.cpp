#include "../common/modern/Lab.h"
#include "../common/modern/Kernel.h"

using namespace modern;

class AtomicVectors final : public Kernel
{
public:
    explicit AtomicVectors(const std::vector<std::string>& args)
        : Kernel(args, "136  /  Atomic Vectors", "NV FP16 atomics / occupancy / push constant bank",
              "Add\0Min\0Max\0", 3)
    {
        profile.Core14();
        profile.Need(profile.v14.maintenance6, "maintenance6");
        profile.Need(profile.v12.shaderFloat16, "shaderFloat16");
        Extension("VK_NV_shader_atomic_float16_vector");
        profile.Attach(atom);
        profile.Need(atom.shaderFloat16VectorAtomics, "shaderFloat16VectorAtomics");
        Extension("VK_NV_compute_occupancy_priority");
        profile.Attach(occupancy);
        profile.Need(occupancy.computeOccupancyPriority, "computeOccupancyPriority");
        Extension("VK_NV_push_constant_bank");
        profile.Attach(banks);
        profile.Need(banks.pushConstantBank, "pushConstantBank");
    }

    VkPhysicalDeviceShaderAtomicFloat16VectorFeaturesNV atom{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT16_VECTOR_FEATURES_NV};
    VkPhysicalDeviceComputeOccupancyPriorityFeaturesNV occupancy{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMPUTE_OCCUPANCY_PRIORITY_FEATURES_NV};
    VkPhysicalDevicePushConstantBankFeaturesNV banks{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PUSH_CONSTANT_BANK_FEATURES_NV};

    uint32 count=0;
    void Build() override
    {
        Output();
        auto limits=Properties<VkPhysicalDevicePushConstantBankPropertiesNV>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PUSH_CONSTANT_BANK_PROPERTIES_NV);
        count=limits.maxComputePushConstantBanks;
        if (!count) throw std::runtime_error("No compute constant bank");
        layout=Layout({binding},sizeof(Push),VK_SHADER_STAGE_COMPUTE_BIT);
        pipeline=Compute(layout,"136_AtomicVectors/Main.comp");
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd,VK_IMAGE_LAYOUT_GENERAL);
        VkComputeOccupancyPriorityParametersNV priority{VK_STRUCTURE_TYPE_COMPUTE_OCCUPANCY_PRIORITY_PARAMETERS_NV};
        priority.occupancyPriority=value;
        priority.occupancyThrottling=1.f-value;
        MODERN_DEVICE(vkCmdSetComputeOccupancyPriorityNV)(cmd,&priority);
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pipeline);
        vkCmdBindDescriptorSets(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,layout,0,1,&table,0,nullptr);
        auto params=Params();
        VkPushConstantBankInfoNV bank{VK_STRUCTURE_TYPE_PUSH_CONSTANT_BANK_INFO_NV};
        bank.bank=0;
        VkPushConstantsInfo push{VK_STRUCTURE_TYPE_PUSH_CONSTANTS_INFO,&bank};
        push.layout=layout;
        push.stageFlags=VK_SHADER_STAGE_COMPUTE_BIT;
        push.size=sizeof(params);
        push.pValues=&params;
        MODERN_DEVICE(vkCmdPushConstants2)(cmd,&push);
        vkCmdDispatch(cmd,(extent.width+7)/8,(extent.height+7)/8,1);
        stats="Bank 0 of "+std::to_string(count)+" / priority "+std::to_string(int(100*value))+"%";
    }
};

MODERN_DEMO(AtomicVectors)
