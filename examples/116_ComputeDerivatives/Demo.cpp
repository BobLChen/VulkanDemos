#include "../common/modern/Lab.h"
#include "../common/modern/Kernel.h"

using namespace modern;

class ComputeDerivatives final : public Kernel
{
public:
    explicit ComputeDerivatives(const std::vector<std::string>& args)
        : Kernel(args, "116  /  Compute Derivatives", "VK_KHR_compute_shader_derivatives",
              "Raw\0Gradient\0Antialiased\0", 3)
    {
        Extension("VK_KHR_compute_shader_derivatives");
        profile.Attach(deriv);
        profile.Need(deriv.computeDerivativeGroupQuads, "computeDerivativeGroupQuads");
    }

    VkPhysicalDeviceComputeShaderDerivativesFeaturesKHR deriv{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMPUTE_SHADER_DERIVATIVES_FEATURES_KHR};

    void Build() override
    {
        Output();
        pipeline = Compute(layout, "116_ComputeDerivatives/Main.comp");
    }
};

MODERN_DEMO(ComputeDerivatives)
