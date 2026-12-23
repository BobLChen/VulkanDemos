#include "../common/modern/Lab.h"

using namespace modern;

class Barycentrics final : public Lab
{
public:
    explicit Barycentrics(const std::vector<std::string>& args)
        : Lab(args, "80  /  Barycentrics", "VK_KHR_fragment_shader_barycentric",
              "Porcelain\0Wireframe\0Barycentric RGB\0", 3)
    {
        Extension("VK_KHR_fragment_shader_barycentric");
        profile.Attach(bc);
        profile.Need(bc.fragmentShaderBarycentric, "fragmentShaderBarycentric");
    }

    VkPhysicalDeviceFragmentShaderBarycentricFeaturesKHR bc{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADER_BARYCENTRIC_FEATURES_KHR};

    VkPipelineLayout layout;
    VkPipeline pipeline;

    void Build() override
    {
        layout = Layout();
        pipeline = Graphics(layout, "80_Barycentrics/Prism.vert", "80_Barycentrics/Scene.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        Draw(cmd, pipeline, layout, 6, 144);
        End(cmd);
    }
};

MODERN_DEMO(Barycentrics)
