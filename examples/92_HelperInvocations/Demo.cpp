#include "../common/modern/Lab.h"

using namespace modern;

class HelperInvocations final : public Lab
{
public:
    explicit HelperInvocations(const std::vector<std::string>& args)
        : Lab(args, "92  /  Helper Invocations", "shaderDemoteToHelperInvocation / shaderTerminateInvocation",
              "Solid\0Demote\0Terminate\0", 3)
    {
        profile.Need(profile.v13.shaderDemoteToHelperInvocation, "shaderDemoteToHelperInvocation");
        profile.Need(profile.v13.shaderTerminateInvocation, "shaderTerminateInvocation");
    }


    VkPipelineLayout layout;
    VkPipeline pipeline;

    void Build() override
    {
        layout = Layout();
        pipeline = Graphics(layout, "73_DynamicRendering/Screen.vert", "92_HelperInvocations/Scene.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        Draw(cmd, pipeline, layout);
        End(cmd);
    }
};

MODERN_DEMO(HelperInvocations)
