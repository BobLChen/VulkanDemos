#include "../common/modern/Lab.h"

using namespace modern;

class InlineUniform final : public Lab
{
public:
    explicit InlineUniform(const std::vector<std::string>& args)
        : Lab(args, "88  /  Inline Uniform", "inlineUniformBlock / descriptor update template",
              "Dawn\0Dusk\0Infrared\0", 3)
    {
        profile.Need(profile.v13.inlineUniformBlock, "inlineUniformBlock");
    }


    VkDescriptorSet table;
    VkDescriptorUpdateTemplate update;
    VkPipelineLayout layout;
    VkPipeline pipeline;

    void Build() override
    {
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK, 32, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
        VkDescriptorPoolInlineUniformBlockCreateInfo blocks{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_INLINE_UNIFORM_BLOCK_CREATE_INFO};
        blocks.maxInlineUniformBlockBindings = 1;
        VkDescriptorPoolSize size{VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK, 32};
        VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO, &blocks};
        poolInfo.maxSets = poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes = &size;
        VkDescriptorPool pool;
        MODERN_CHECK(vkCreateDescriptorPool(m_Device, &poolInfo, nullptr, &pool));
        Defer([this, pool]() { vkDestroyDescriptorPool(m_Device, pool, nullptr); });
        VkDescriptorSetAllocateInfo alloc{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        alloc.descriptorPool = pool;
        alloc.descriptorSetCount = 1;
        alloc.pSetLayouts = &set;
        MODERN_CHECK(vkAllocateDescriptorSets(m_Device, &alloc, &table));
        VkDescriptorUpdateTemplateEntry entry{0, 0, 32, VK_DESCRIPTOR_TYPE_INLINE_UNIFORM_BLOCK, 0, 1};
        VkDescriptorUpdateTemplateCreateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_UPDATE_TEMPLATE_CREATE_INFO};
        info.descriptorUpdateEntryCount = 1;
        info.pDescriptorUpdateEntries = &entry;
        info.descriptorSetLayout = set;
        MODERN_CHECK(MODERN_DEVICE(vkCreateDescriptorUpdateTemplate)(m_Device, &info, nullptr, &update));
        Defer([this]() { MODERN_DEVICE(vkDestroyDescriptorUpdateTemplate)(m_Device, update, nullptr); });
        layout = Layout({set});
        pipeline = Graphics(layout, "73_DynamicRendering/Screen.vert", "88_InlineUniform/Cloud.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        const float tones[3][8] = {
            {.06f,.22f,.49f,0, 1,.74f,.42f,0},
            {.13f,.06f,.32f,0, .98f,.28f,.39f,0},
            {.01f,.08f,.17f,0, .24f,.95f,.78f,0}};
        MODERN_DEVICE(vkUpdateDescriptorSetWithTemplate)(m_Device, table, update, tones[mode]);
        stats = "32 inline bytes / 0 uniform buffers";
        Begin(cmd);
        Draw(cmd, pipeline, layout, 3, 1, table);
        End(cmd);
    }
};

MODERN_DEMO(InlineUniform)
