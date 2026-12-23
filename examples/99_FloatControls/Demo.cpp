#include "../common/modern/Lab.h"
#include "../common/modern/Kernel.h"

using namespace modern;

class FloatControls final : public Kernel
{
public:
    explicit FloatControls(const std::vector<std::string>& args)
        : Kernel(args, "99  /  Float Controls", "FloatControls2 / shaderExpectAssume",
              "Strict\0Default\0Iteration bands\0", 3)
    {
        profile.Core14();
        profile.Need(profile.v14.shaderFloatControls2, "shaderFloatControls2");
        profile.Need(profile.v14.shaderExpectAssume, "shaderExpectAssume");
    }


    VkPipeline strict, standard;

    void Build() override
    {
        Output();
        strict = Compute(layout, "99_FloatControls/Strict.comp");
        standard = Compute(layout, "99_FloatControls/Default.comp");
        stats = "FP32 / verified positive iteration limit";
    }

    void Record(VkCommandBuffer cmd) override
    {
        pipeline = mode == 1 ? standard : strict;
        Kernel::Record(cmd);
    }
};

MODERN_DEMO(FloatControls)
