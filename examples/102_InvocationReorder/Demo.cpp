#include "../common/modern/Lab.h"
#include "../common/modern/Trace.h"

using namespace modern;

class InvocationReorder final : public Trace
{
public:
    explicit InvocationReorder(const std::vector<std::string>& args)
        : Trace(args, "102  /  Invocation Reorder", "VK_EXT_ray_tracing_invocation_reorder",
              "Trace\0Reorder\0Material bins\0", 3)
    {
        RequirePipeline();
        for (const auto& arg:args) if (arg=="--predecessor") nv=true;
        Extension(nv?"VK_NV_ray_tracing_invocation_reorder":"VK_EXT_ray_tracing_invocation_reorder");
        profile.Attach(ser);
        profile.Need(ser.rayTracingInvocationReorder, "rayTracingInvocationReorder");
    }

    VkPhysicalDeviceRayTracingInvocationReorderFeaturesEXT ser{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_INVOCATION_REORDER_FEATURES_EXT};

    bool nv=false;
    void Build() override
    {
        Pipeline(nv?"102_InvocationReorder/Nvidia.rgen":"102_InvocationReorder/Reorder.rgen", "101_TracePipeline/Sky.rmiss", "101_TracePipeline/Crystal.rchit");
        auto props = Properties<VkPhysicalDeviceRayTracingInvocationReorderPropertiesEXT>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_INVOCATION_REORDER_PROPERTIES_EXT);
        stats = props.rayTracingInvocationReorderReorderingHint == VK_RAY_TRACING_INVOCATION_REORDER_MODE_REORDER_EXT
            ? "Driver hint / reorder" : "Driver hint / no reorder";
        stats+=nv?" / NV":" / EXT";
    }
};

MODERN_DEMO(InvocationReorder)
