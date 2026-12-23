#include "../common/modern/Lab.h"
#include "../common/modern/Trace.h"

using namespace modern;

class TracePipeline final : public Trace
{
public:
    explicit TracePipeline(const std::vector<std::string>& args)
        : Trace(args, "101  /  Trace Pipeline", "Ray tracing pipeline / position fetch / maintenance1",
              "Direct\0Indirect 2\0Triangle normals\0", 3)
    {
        RequirePipeline();
        Extension("VK_KHR_ray_tracing_maintenance1");
        profile.Attach(maint);
        profile.Need(maint.rayTracingMaintenance1, "rayTracingMaintenance1");
        profile.Need(maint.rayTracingPipelineTraceRaysIndirect2, "rayTracingPipelineTraceRaysIndirect2");
    }

    VkPhysicalDeviceRayTracingMaintenance1FeaturesKHR maint{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_MAINTENANCE_1_FEATURES_KHR};

    VkDeviceAddress address;
    void Build() override
    {
        Pipeline("101_TracePipeline/Camera.rgen", "101_TracePipeline/Sky.rmiss", "101_TracePipeline/Crystal.rchit");
        VkTraceRaysIndirectCommand2KHR command{};
        command.raygenShaderRecordAddress = raygen.deviceAddress;
        command.raygenShaderRecordSize = raygen.size;
        command.missShaderBindingTableAddress = miss.deviceAddress;
        command.missShaderBindingTableSize = miss.size;
        command.missShaderBindingTableStride = miss.stride;
        command.hitShaderBindingTableAddress = hit.deviceAddress;
        command.hitShaderBindingTableSize = hit.size;
        command.hitShaderBindingTableStride = hit.stride;
        command.width = extent.width;
        command.height = extent.height;
        command.depth = 1;
        address = Address(NewBuffer(sizeof(command), VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT |
                                     VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, &command));
    }

    void Record(VkCommandBuffer cmd) override
    {
        if (mode == 0) Trace::Record(cmd);
        else {
            BindTrace(cmd);
            MODERN_DEVICE(vkCmdTraceRaysIndirect2KHR)(cmd, address);
        }
        stats = "Three SBT regions / stride " + std::to_string(hit.stride);
    }
};

MODERN_DEMO(TracePipeline)
