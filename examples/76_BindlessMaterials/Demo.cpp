#include "../common/modern/Lab.h"

using namespace modern;

class BindlessMaterials final : public Lab
{
public:
    explicit BindlessMaterials(const std::vector<std::string>& args)
        : Lab(args, "76  /  Bindless Materials", "descriptorIndexing / nonuniformEXT",
              "Studio\0Glazed ceramic\0Weave\0", 3)
    {
        auto& f = profile.v12;
        profile.Need(f.descriptorIndexing, "descriptorIndexing");
        profile.Need(f.runtimeDescriptorArray, "runtimeDescriptorArray");
        profile.Need(f.descriptorBindingPartiallyBound, "descriptorBindingPartiallyBound");
        profile.Need(f.descriptorBindingVariableDescriptorCount, "variableDescriptorCount");
        profile.Need(f.shaderSampledImageArrayNonUniformIndexing, "nonUniformIndexing");
        profile.Need(f.descriptorBindingSampledImageUpdateAfterBind, "sampledImageUpdateAfterBind");
    }

    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkDescriptorSet table;
    Texture* tiles[8] = {};

    void Build() override
    {
        VkDescriptorBindingFlags flags = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT |
            VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT | VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT;
        VkDescriptorSetLayoutBindingFlagsCreateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO};
        info.bindingCount = 1;
        info.pBindingFlags = &flags;
        auto array = SetLayout({{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 32, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}},
                               VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT, &info);
        const uint32 capacity = 12;
        VkDescriptorSetVariableDescriptorCountAllocateInfo count{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_VARIABLE_DESCRIPTOR_COUNT_ALLOCATE_INFO};
        count.descriptorSetCount = 1;
        count.pDescriptorCounts = &capacity;
        // Some mobile drivers reserve space for the layout maximum in the pool.
        // The set still has 12 accessible slots and only 8 are ever populated.
        table = Allocate(array, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 32}},
                         VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT, &count);
        std::unique_ptr<vk_demo::DVKCommandBuffer> upload(vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool));
        for (uint32 i = 0; i < 8; ++i) {
            std::vector<uint8> pixels(64 * 64 * 4);
            for (int y = 0; y < 64; ++y) {
                for (int x = 0; x < 64; ++x) {
                    uint8* pixel = &pixels[(y * 64 + x) * 4];
                    const float band = ((x + y * (1 + i % 3)) / 5) % 2 ? 0.96f : 0.65f;
                    pixel[0] = uint8((35 + i * 31) * band);
                    pixel[1] = uint8((200 - i * 9) * band);
                    pixel[2] = uint8((245 - i * 29) * band);
                    pixel[3] = 255;
                }
            }
            auto* image = Texture::Create2D(pixels.data(), uint32(pixels.size()), VK_FORMAT_R8G8B8A8_UNORM,
                                             64, 64, m_VulkanDevice, upload.get());
            Defer([image]() { delete image; });
            tiles[i] = image;
            WriteImage(table, 0, image, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, i);
        }
        layout = Layout({array});
        pipeline = Graphics(layout, "73_DynamicRendering/Screen.vert", "76_BindlessMaterials/Swatches.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        Draw(cmd, pipeline, layout, 3, 1, table);
        End(cmd);
        // The draw is recorded but not submitted. Only slots [0,7] can be reached.
        const uint32 slot = uint32(value * 7);
        WriteImage(table, 0, tiles[slot], VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                   VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0);
        stats = "32 declared / 12 allocated / 8 used";
    }
};

MODERN_DEMO(BindlessMaterials)
