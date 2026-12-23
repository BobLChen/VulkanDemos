#include "../common/modern/Lab.h"

using namespace modern;

class QuadControl final : public Lab
{
public:
    explicit QuadControl(const std::vector<std::string>& args)
        : Lab(args, "117  /  Quad Control", "Quad control / maximal reconvergence",
              "Coverage\0Any\0Mixed only\0", 3)
    {
        Extension("VK_KHR_shader_maximal_reconvergence");
        profile.Attach(converge);
        profile.Need(converge.shaderMaximalReconvergence, "shaderMaximalReconvergence");
        Extension("VK_KHR_shader_quad_control");
        profile.Attach(quads);
        profile.Need(quads.shaderQuadControl, "shaderQuadControl");
    }

    VkPhysicalDeviceShaderMaximalReconvergenceFeaturesKHR converge{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_MAXIMAL_RECONVERGENCE_FEATURES_KHR};
    VkPhysicalDeviceShaderQuadControlFeaturesKHR quads{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_QUAD_CONTROL_FEATURES_KHR};

    VkPipelineLayout layout;
    VkPipeline pipeline;

    void Build() override
    {
        layout = Layout();
        pipeline = Graphics(layout, "73_DynamicRendering/Screen.vert", "117_QuadControl/Scene.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        Draw(cmd, pipeline, layout);
        End(cmd);
    }
};

MODERN_DEMO(QuadControl)
