#include "../common/modern/Lab.h"
#include "../common/modern/Trace.h"

using namespace modern;

class MotionBlur final : public Trace
{
public:
    explicit MotionBlur(const std::vector<std::string>& args)
        : Trace(args, "140  /  Motion Blur", "NV_ray_tracing_motion_blur",
              "Shutter open\0Shutter close\0Eight time samples\0", 3)
    {
        RequirePipeline();
        Extension("VK_NV_ray_tracing_motion_blur");
        profile.Attach(motion);
        profile.Need(motion.rayTracingMotionBlur, "rayTracingMotionBlur");
    }

    VkPhysicalDeviceRayTracingMotionBlurFeaturesNV motion{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_MOTION_BLUR_FEATURES_NV};

    void Build() override
    {
        Pipeline("140_MotionBlur/Shutter.rgen","101_TracePipeline/Sky.rmiss","140_MotionBlur/Light.rchit",
                 VK_PIPELINE_CREATE_RAY_TRACING_ALLOW_MOTION_BIT_NV);
        stats="Camera shutter / 19 static instances";
    }
};

MODERN_DEMO(MotionBlur)
