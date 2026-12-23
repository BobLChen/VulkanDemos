#include "../common/modern/Lab.h"

using namespace modern;

class RobustDescriptors final : public Lab
{
public:
    explicit RobustDescriptors(const std::vector<std::string>& args)
        : Lab(args, "96  /  Robust Descriptors", "pipelineRobustness / VK_KHR_robustness2",
              "Bound\0Null\0Split\0", 3)
    {
        profile.Core14();
        profile.Need(profile.v14.pipelineRobustness, "pipelineRobustness");
        profile.Need(profile.v13.robustImageAccess, "robustImageAccess");
        profile.Need(profile.root.features.robustBufferAccess, "robustBufferAccess");
        Extension("VK_KHR_robustness2");
        profile.Attach(robust);
        profile.Need(robust.robustBufferAccess2, "robustBufferAccess2");
        profile.Need(robust.robustImageAccess2, "robustImageAccess2");
        profile.Need(robust.nullDescriptor, "nullDescriptor");
    }

    VkPhysicalDeviceRobustness2FeaturesKHR robust{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_KHR};

    VkDescriptorSet table;
    VkPipelineLayout layout;
    VkPipeline pipeline;
    void Build() override
    {
        auto s = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                            {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                            {2, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}});
        table = Allocate(s, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1},{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 2}});
        WriteImage(table, 0, canvas);
        float spectrum[4] = {.73f,.16f,.38f,1.f};
        WriteBuffer(table, 1, NewBuffer(sizeof(spectrum), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, spectrum));
        VkDescriptorBufferInfo absent{VK_NULL_HANDLE, 0, VK_WHOLE_SIZE};
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet = table;
        write.dstBinding = 2;
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        write.pBufferInfo = &absent;
        vkUpdateDescriptorSets(m_Device, 1, &write, 0, nullptr);
        layout = Layout({s});
        VkPipelineRobustnessCreateInfo policy{VK_STRUCTURE_TYPE_PIPELINE_ROBUSTNESS_CREATE_INFO};
        policy.storageBuffers = VK_PIPELINE_ROBUSTNESS_BUFFER_BEHAVIOR_ROBUST_BUFFER_ACCESS_2;
        policy.images = VK_PIPELINE_ROBUSTNESS_IMAGE_BEHAVIOR_ROBUST_IMAGE_ACCESS_2;
        pipeline = Compute(layout, "96_RobustDescriptors/Main.comp", &policy);
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        Dispatch(cmd, pipeline, layout, table);
        stats = "Explicit null buffer / zero contribution";
    }
};

MODERN_DEMO(RobustDescriptors)
