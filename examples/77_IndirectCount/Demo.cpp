#include "../common/modern/Lab.h"

using namespace modern;

class IndirectCount final : public Lab
{
public:
    explicit IndirectCount(const std::vector<std::string>& args)
        : Lab(args, "77  /  Indirect Count", "vkCmdDrawIndirectCount",
              "Orbit\0Radial gate\0Wipe\0", 3)
    {
        profile.Need(profile.v12.drawIndirectCount, "drawIndirectCount");
        profile.Need(profile.v11.shaderDrawParameters, "shaderDrawParameters");
        profile.Need(profile.root.features.multiDrawIndirect, "multiDrawIndirect");
        profile.Need(profile.root.features.drawIndirectFirstInstance, "drawIndirectFirstInstance");
    }

    static constexpr uint32 capacity = 4096;
    Buffer* commands;
    VkDescriptorSet table;
    VkPipelineLayout layout;
    VkPipeline cull, draw;
    uint32 visible = 0;

    void Build() override
    {
        commands = NewBuffer(16 + capacity * sizeof(VkDrawIndirectCommand), VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT |
                             VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        MODERN_CHECK(commands->Map());
        auto binding = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}});
        table = Allocate(binding, {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
        WriteBuffer(table, 0, commands);
        layout = Layout({binding});
        cull = Compute(layout, "77_IndirectCount/Cull.comp");
        draw = Graphics(layout, "77_IndirectCount/Flock.vert", "77_IndirectCount/Flock.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        vkCmdFillBuffer(cmd, commands->buffer, 0, 16, 0);
        Barrier(cmd, VK_PIPELINE_STAGE_2_CLEAR_BIT | VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT);
        Dispatch(cmd, cull, layout, table, capacity / 64, 1);
        Barrier(cmd, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT,
                VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
                VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_HOST_READ_BIT);
        Begin(cmd);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, draw);
        const auto params = Params();
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        MODERN_DEVICE(vkCmdDrawIndirectCount)(cmd, commands->buffer, 16, commands->buffer, 0,
                                             capacity, sizeof(VkDrawIndirectCommand));
        End(cmd);
    }

    void AfterPresent() override
    {
        visible = *static_cast<const uint32*>(commands->mapped);
        stats = std::to_string(visible) + " / 4096 draws";
    }
    bool CheckResult() override { return visible > 0 && visible < capacity; }
};

MODERN_DEMO(IndirectCount)
