#include "../common/modern/Lab.h"
#include "../common/modern/Kernel.h"

using namespace modern;

class PipelineFeedback final : public Kernel
{
public:
    explicit PipelineFeedback(const std::vector<std::string>& args)
        : Kernel(args, "94  /  Pipeline Feedback", "pipelineCreationFeedback / privateData / toolingInfo",
              "Original\0Cache probe\0Tagged pipelines\0", 3)
    {
        profile.Need(profile.v13.pipelineCreationCacheControl, "pipelineCreationCacheControl");
        profile.Need(profile.v13.privateData, "privateData");
    }


    VkPipeline passes[2];
    VkPipelineCreationFeedback feedback[2] = {};
    VkPrivateDataSlot slot;
    bool retry = false;
    uint64_t tag = 0;
    std::string toolsText;

    void Build() override
    {
        Output();
        auto tools = MODERN_INSTANCE(vkGetPhysicalDeviceToolProperties);
        uint32 count = 0;
        MODERN_CHECK(tools(gpu, &count, nullptr));
        std::vector<VkPhysicalDeviceToolProperties> list(count,{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TOOL_PROPERTIES});
        if (count) MODERN_CHECK(tools(gpu, &count, list.data()));
        toolsText = count ? list.front().name : "No tools attached";
        VkPrivateDataSlotCreateInfo slotInfo{VK_STRUCTURE_TYPE_PRIVATE_DATA_SLOT_CREATE_INFO};
        MODERN_CHECK(MODERN_DEVICE(vkCreatePrivateDataSlot)(m_Device, &slotInfo, nullptr, &slot));
        Defer([this]() { MODERN_DEVICE(vkDestroyPrivateDataSlot)(m_Device, slot, nullptr); });

        VkPipelineCreationFeedbackCreateInfo timing{VK_STRUCTURE_TYPE_PIPELINE_CREATION_FEEDBACK_CREATE_INFO};
        VkComputePipelineCreateInfo info{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, &timing};
        info.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        info.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        info.stage.module = Module("94_PipelineFeedback/Main.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        info.stage.pName = "main";
        info.layout = layout;
        for (int i = 0; i < 2; ++i) {
            timing.pPipelineCreationFeedback = &feedback[i];
            info.flags = i ? VK_PIPELINE_CREATE_FAIL_ON_PIPELINE_COMPILE_REQUIRED_BIT : 0;
            VkResult r = vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &info, nullptr, &passes[i]);
            if (r == VK_PIPELINE_COMPILE_REQUIRED) {
                retry = true;
                info.flags = 0;
                r = vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &info, nullptr, &passes[i]);
            }
            MODERN_CHECK(r);
            Own(passes[i]);
            MODERN_CHECK(MODERN_DEVICE(vkSetPrivateData)(m_Device, VK_OBJECT_TYPE_PIPELINE,
                uint64_t(passes[i]), slot, uint64_t(i + 1)));
        }
    }

    void Options() override
    {
        ImGui::Text("Tool %.34s", toolsText.c_str());
        for (int i = 0; i < 2; ++i) {
            if (feedback[i].flags & VK_PIPELINE_CREATION_FEEDBACK_VALID_BIT)
                ImGui::Text("Build %d   %.2f us", i + 1, feedback[i].duration / 1000.);
            else ImGui::Text("Build %d   time unavailable", i + 1);
        }
    }

    void Record(VkCommandBuffer cmd) override
    {
        const int i = mode < 2 ? mode : int(seconds * 2) % 2;
        pipeline = passes[i];
        MODERN_DEVICE(vkGetPrivateData)(m_Device, VK_OBJECT_TYPE_PIPELINE, uint64_t(pipeline), slot, &tag);
        stats = "Tag " + std::to_string(tag) + (retry ? " / recompiled" : " / compile not required");
        Canvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0, 1, &table, 0, nullptr);
        auto p = Params();
        p.data[0] = float(tag);
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDispatch(cmd, (extent.width + 7) / 8, (extent.height + 7) / 8, 1);
    }

    bool CheckResult() override { return tag == (pipeline == passes[0] ? 1u : 2u); }
};

MODERN_DEMO(PipelineFeedback)
