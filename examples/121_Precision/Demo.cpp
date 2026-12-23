#include "../common/modern/Lab.h"
#include "../common/modern/Kernel.h"

using namespace modern;

class Precision final : public Kernel
{
public:
    explicit Precision(const std::vector<std::string>& args)
        : Kernel(args, "121  /  Precision", "VK_EXT_shader_float8 / VK_KHR_shader_bfloat16",
              "BF16\0E4M3\0E5M2\0", 3)
    {
        profile.Need(profile.v12.shaderFloat16,"shaderFloat16");
        Extension("VK_EXT_shader_float8");
        profile.Attach(eight);
        profile.Need(eight.shaderFloat8, "shaderFloat8");
        Extension("VK_KHR_shader_bfloat16");
        profile.Attach(brain);
        profile.Need(brain.shaderBFloat16Type, "shaderBFloat16Type");
    }

    VkPhysicalDeviceShaderFloat8FeaturesEXT eight{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_FLOAT8_FEATURES_EXT};
    VkPhysicalDeviceShaderBfloat16FeaturesKHR brain{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_BFLOAT16_FEATURES_KHR};

    void Build() override
    {
        Output();
        pipeline = Compute(layout, "121_Precision/Main.comp");
    }
};

MODERN_DEMO(Precision)
