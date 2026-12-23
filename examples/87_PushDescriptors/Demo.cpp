#include "../common/modern/Lab.h"

using namespace modern;

class PushDescriptors final : public Lab
{
public:
    explicit PushDescriptors(const std::vector<std::string>& args)
        : Lab(args, "87  /  Push Descriptors", "Push descriptors / maintenance6",
              "Cyan\0Vermilion\0Lime\0", 3)
    {
#if PLATFORM_ANDROID
        Extension(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME);
#else
        profile.Core14();
        profile.Need(profile.v14.maintenance6, "maintenance6");
        profile.Need(profile.v14.pushDescriptor, "pushDescriptor");
#endif
    }

    VkPipelineLayout layout;
    VkPipeline pipeline;
    Buffer* themes[3];

    void Build() override
    {
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                              {1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}},
                             VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR);
        layout = Layout({set});
        float colors[3][4] = {{.12f,.87f,.97f,4.f}, {1.f,.26f,.14f,7.f}, {.72f,.95f,.09f,11.f}};
        for (int i = 0; i < 3; ++i) themes[i] = NewBuffer(16, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, colors[i]);
        pipeline = Compute(layout, "87_PushDescriptors/Portal.comp");
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        VkDescriptorImageInfo image{VK_NULL_HANDLE, canvas->descriptorInfo.imageView, VK_IMAGE_LAYOUT_GENERAL};
        VkDescriptorBufferInfo data{themes[mode]->buffer, 0, 16};
        VkWriteDescriptorSet writes[2] = {};
        writes[0].sType = writes[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[0].descriptorCount = writes[1].descriptorCount = 1;
        writes[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        writes[0].pImageInfo = &image;
        writes[1].dstBinding = 1;
        writes[1].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        writes[1].pBufferInfo = &data;
        const auto p = Params();
#if PLATFORM_ANDROID
        MODERN_DEVICE(vkCmdPushDescriptorSetKHR)(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0, 2, writes);
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        stats = "Push via KHR / no pool";
#else
        VkPushDescriptorSetInfo set{VK_STRUCTURE_TYPE_PUSH_DESCRIPTOR_SET_INFO};
        set.layout = layout;
        set.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
        set.descriptorWriteCount = 2;
        set.pDescriptorWrites = writes;
        MODERN_DEVICE(vkCmdPushDescriptorSet2)(cmd, &set);
        VkPushConstantsInfo constants{VK_STRUCTURE_TYPE_PUSH_CONSTANTS_INFO};
        constants.layout = layout;
        constants.stageFlags = VK_SHADER_STAGE_ALL;
        constants.size = sizeof(p);
        constants.pValues = &p;
        MODERN_DEVICE(vkCmdPushConstants2)(cmd, &constants);
        stats = "Push via core 1.4 / no pool";
#endif
        vkCmdDispatch(cmd, (extent.width + 7) / 8, (extent.height + 7) / 8, 1);
    }
};

MODERN_DEMO(PushDescriptors)
