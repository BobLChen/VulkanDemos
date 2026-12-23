#include "../common/modern/Lab.h"
#include "../common/modern/Kernel.h"

using namespace modern;

class IntegerDot final : public Kernel
{
public:
    explicit IntegerDot(const std::vector<std::string>& args)
        : Kernel(args, "90  /  Integer Dot", "shaderIntegerDotProduct / OpUDot",
              "Source\0Luma\0Heat map\0", 3)
    {
        profile.Need(profile.v13.shaderIntegerDotProduct, "shaderIntegerDotProduct");
    }


    void Build() override
    {
        Output();
        pipeline = Compute(layout, "90_IntegerDot/Main.comp");
        auto p = Properties<VkPhysicalDeviceVulkan13Properties>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_PROPERTIES);
        stats = p.integerDotProduct4x8BitPackedUnsignedAccelerated ? "4x8 dot accelerated" : "4x8 dot supported";
    }
};

MODERN_DEMO(IntegerDot)
