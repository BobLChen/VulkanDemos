#include "../common/modern/Lab.h"
#include "../common/modern/Rays.h"

using namespace modern;

class RayQueries final : public Rays
{
public:
    explicit RayQueries(const std::vector<std::string>& args)
        : Rays(args, "100  /  Ray Queries", "VK_KHR_ray_query / VK_KHR_acceleration_structure",
              "Facets\0Shadow mask\0Instance ID\0", 3)
    {
        RequireScene();
        Extension("VK_KHR_ray_query");
        profile.Attach(query);
        profile.Need(query.rayQuery, "rayQuery");
    }

    VkPhysicalDeviceRayQueryFeaturesKHR query{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR};

    VkPipeline pipeline;

    void Build() override
    {
        Scene(VK_SHADER_STAGE_COMPUTE_BIT);
        pipeline = Compute(layout, "100_RayQueries/Crystals.comp");
    }
    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        Dispatch(cmd, pipeline, layout, table);
    }
};

MODERN_DEMO(RayQueries)
