#include "../common/modern/Lab.h"

using namespace modern;

class PipelineLibraries final : public Lab
{
public:
    explicit PipelineLibraries(const std::vector<std::string>& args)
        : Lab(args, "84  /  Pipeline Libraries", "VK_EXT_graphics_pipeline_library",
              "Linked\0Monolithic\0Isolines\0", 3)
    {
        Extension("VK_KHR_pipeline_library");
        Extension("VK_EXT_graphics_pipeline_library");
        profile.Attach(libs);
        profile.Need(libs.graphicsPipelineLibrary, "graphicsPipelineLibrary");
    }

    VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT libs{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_FEATURES_EXT};

    VkPipelineLayout layout;
    VkPipeline linked, normal;

    void Build() override
    {
        layout = Layout();
        Raster r;
        r.libraries = true;
        linked = Graphics(layout, "73_DynamicRendering/Screen.vert", "84_PipelineLibraries/Spectrum.frag", r);
        normal = Graphics(layout, "73_DynamicRendering/Screen.vert", "84_PipelineLibraries/Spectrum.frag");
        const auto props = Properties<VkPhysicalDeviceGraphicsPipelineLibraryPropertiesEXT>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_PROPERTIES_EXT);
        stats = props.graphicsPipelineLibraryFastLinking ? "4 libraries / fast link" : "4 libraries / standard link";
    }

    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        Draw(cmd, mode == 1 ? normal : linked, layout);
        End(cmd);
    }
};

MODERN_DEMO(PipelineLibraries)
