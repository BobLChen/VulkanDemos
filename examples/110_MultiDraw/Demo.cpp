#include "../common/modern/Lab.h"

using namespace modern;

class MultiDraw final : public Lab
{
public:
    explicit MultiDraw(const std::vector<std::string>& args)
        : Lab(args, "110  /  Multi Draw", "VK_EXT_multi_draw / primitivesGeneratedQuery",
              "Streams\0Outline\0Green + blue\0", 3)
    {
        Extension("VK_EXT_transform_feedback");
        profile.Need(profile.root.features.fillModeNonSolid, "fillModeNonSolid");
        profile.Need(profile.v11.shaderDrawParameters, "shaderDrawParameters");
        Extension("VK_EXT_multi_draw");
        profile.Attach(multi);
        profile.Need(multi.multiDraw, "multiDraw");
        Extension("VK_EXT_primitives_generated_query");
        profile.Attach(query);
        profile.Need(query.primitivesGeneratedQuery, "primitivesGeneratedQuery");
        Extension("VK_EXT_extended_dynamic_state3");
        profile.Attach(state);
        profile.Need(state.extendedDynamicState3PolygonMode, "extendedDynamicState3PolygonMode");
        profile.Need(state.extendedDynamicState3ColorWriteMask, "extendedDynamicState3ColorWriteMask");
        Extension("VK_KHR_maintenance9");
        profile.Attach(m9);
        profile.Need(m9.maintenance9, "maintenance9");
    }

    VkPhysicalDeviceMultiDrawFeaturesEXT multi{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTI_DRAW_FEATURES_EXT};
    VkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT query{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVES_GENERATED_QUERY_FEATURES_EXT};
    VkPhysicalDeviceExtendedDynamicState3FeaturesEXT state{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT};
    VkPhysicalDeviceMaintenance9FeaturesKHR m9{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_9_FEATURES_KHR};

    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkQueryPool pool;
    uint32 expected = 0;
    uint64_t generated = 0;

    void Build() override
    {
        VkQueryPoolCreateInfo info{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        info.flags = VK_QUERY_POOL_CREATE_RESET_BIT_KHR;
        info.queryType = VK_QUERY_TYPE_PRIMITIVES_GENERATED_EXT;
        info.queryCount = 1;
        MODERN_CHECK(vkCreateQueryPool(m_Device, &info, nullptr, &pool));
        Defer([this]() { vkDestroyQueryPool(m_Device, pool, nullptr); });
        layout = Layout();
        Raster r;
        r.dynamic.push_back(VK_DYNAMIC_STATE_POLYGON_MODE_EXT);
        r.dynamic.push_back(VK_DYNAMIC_STATE_COLOR_WRITE_MASK_EXT);
        pipeline = Graphics(layout, "110_MultiDraw/Braid.vert", "110_MultiDraw/Braid.frag", r);
    }

    void Record(VkCommandBuffer cmd) override
    {
        // The pool was created reset, so only subsequent frames need a reset.
        if (frame) vkCmdResetQueryPool(cmd, pool, 0, 1);
        Begin(cmd);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        const auto p = Params();
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        const VkColorComponentFlags channels = mode == 2 ? 0xeu : 0xfu;
        MODERN_DEVICE(vkCmdSetColorWriteMaskEXT)(cmd, 0, 1, &channels);
        MODERN_DEVICE(vkCmdSetPolygonModeEXT)(cmd, mode == 1 ? VK_POLYGON_MODE_LINE : VK_POLYGON_MODE_FILL);
        const uint32 draws = 8 + uint32(value*24);
        std::vector<VkMultiDrawInfoEXT> intervals(draws);
        expected = 0;
        for (uint32 i = 0; i < draws; ++i) {
            const uint32 triangles = 24 + (i%5)*4;
            intervals[i] = {i*120,triangles*3};
            expected += triangles;
        }
        vkCmdBeginQuery(cmd, pool, 0, 0);
        MODERN_DEVICE(vkCmdDrawMultiEXT)(cmd, draws, intervals.data(), 1, 0, sizeof(VkMultiDrawInfoEXT));
        vkCmdEndQuery(cmd, pool, 0);
        End(cmd);
    }

    void AfterPresent() override
    {
        MODERN_CHECK(vkGetQueryPoolResults(m_Device,pool,0,1,sizeof(generated),&generated,sizeof(generated),
                                          VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT));
        stats = std::to_string(generated) + " / " + std::to_string(expected) + " triangles";
    }
    bool CheckResult() override { return generated == expected; }
};

MODERN_DEMO(MultiDraw)
