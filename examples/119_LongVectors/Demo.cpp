#include "../common/modern/Lab.h"
#include "../common/modern/Kernel.h"

using namespace modern;

class LongVectors final : public Kernel
{
public:
    explicit LongVectors(const std::vector<std::string>& args)
        : Kernel(args, "119  /  Long Vectors", "Long vectors / replicated composites / FMA",
              "Octaves\0Weights\0Energy\0", 3)
    {
        Extension("VK_EXT_shader_long_vector");
        profile.Attach(vec);
        profile.Need(vec.longVector, "longVector");
        Extension("VK_EXT_shader_replicated_composites");
        profile.Attach(rep);
        profile.Need(rep.shaderReplicatedComposites, "shaderReplicatedComposites");
        Extension("VK_KHR_shader_fma");
        profile.Attach(fmaCaps);
        profile.Need(fmaCaps.shaderFmaFloat32, "shaderFmaFloat32");
    }

    VkPhysicalDeviceShaderLongVectorFeaturesEXT vec{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_LONG_VECTOR_FEATURES_EXT};
    VkPhysicalDeviceShaderReplicatedCompositesFeaturesEXT rep{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_REPLICATED_COMPOSITES_FEATURES_EXT};
    VkPhysicalDeviceShaderFmaFeaturesKHR fmaCaps{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FMA_FEATURES_KHR};

    void Build() override
    {
        Output();
        pipeline = Compute(layout, "119_LongVectors/Main.comp");
    }
};

MODERN_DEMO(LongVectors)
