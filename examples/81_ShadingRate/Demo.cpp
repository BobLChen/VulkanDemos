#include "../common/modern/Lab.h"

using namespace modern;

class ShadingRate final : public Lab
{
public:
    explicit ShadingRate(const std::vector<std::string>& args)
        : Lab(args, "81  /  Shading Rate", "VK_KHR_fragment_shading_rate",
              "1x1\0Coarse\0Compare\0", 3)
    {
        Extension("VK_KHR_fragment_shading_rate");
        profile.Attach(rate);
        profile.Need(rate.pipelineFragmentShadingRate, "pipelineFragmentShadingRate");
    }

    VkPhysicalDeviceFragmentShadingRateFeaturesKHR rate{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_FEATURES_KHR};

    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkExtent2D coarse{1,1};

    void Build() override
    {
        auto rates = MODERN_INSTANCE(vkGetPhysicalDeviceFragmentShadingRatesKHR);
        uint32 count = 0;
        MODERN_CHECK(rates(gpu, &count, nullptr));
        std::vector<VkPhysicalDeviceFragmentShadingRateKHR> list(count,
            {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAGMENT_SHADING_RATE_KHR});
        MODERN_CHECK(rates(gpu, &count, list.data()));
        for (const auto& entry : list) {
            const auto s = entry.fragmentSize;
            if ((entry.sampleCounts & VK_SAMPLE_COUNT_1_BIT) &&
                s.width * s.height > coarse.width * coarse.height) coarse = s;
        }
        if (coarse.width * coarse.height == 1) throw std::runtime_error("No coarse shading rate");
        layout = Layout();
        Raster r;
        r.dynamic.push_back(VK_DYNAMIC_STATE_FRAGMENT_SHADING_RATE_KHR);
        pipeline = Graphics(layout, "73_DynamicRendering/Screen.vert", "81_ShadingRate/Lens.frag", r);
    }

    void Record(VkCommandBuffer cmd) override
    {
        const VkFragmentShadingRateCombinerOpKHR ops[2] = {
            VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR, VK_FRAGMENT_SHADING_RATE_COMBINER_OP_KEEP_KHR};
        auto setRate = MODERN_DEVICE(vkCmdSetFragmentShadingRateKHR);
        Begin(cmd);
        VkExtent2D fine{1,1};
        const int parts = mode == 2 ? 2 : 1;
        for (int i = 0; i < parts; ++i) {
            uint32 x = extent.width * i / parts;
            VkRect2D clip = {{int(x),0},{extent.width * (i + 1) / parts - x,extent.height}};
            vkCmdSetScissor(cmd, 0, 1, &clip);
            setRate(cmd, mode == 1 || i == 1 ? &coarse : &fine, ops);
            Draw(cmd, pipeline, layout);
        }
        End(cmd);
        stats = "Fine 1x1 / coarse " + std::to_string(coarse.width) + "x" + std::to_string(coarse.height);
    }
};

MODERN_DEMO(ShadingRate)
