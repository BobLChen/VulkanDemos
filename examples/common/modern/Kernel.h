#pragma once

#include "Lab.h"

namespace modern
{
    // Binding 0 is the output image. The pipeline, shader object or command that
    // actually writes it is selected by the lesson.
    class Kernel : public Lab
    {
    protected:
        using Lab::Lab;
        VkDescriptorSetLayout binding = VK_NULL_HANDLE;
        VkDescriptorSet table = VK_NULL_HANDLE;
        VkPipelineLayout layout = VK_NULL_HANDLE;
        VkPipeline pipeline = VK_NULL_HANDLE;

        void Output()
        {
            binding = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}});
            table = Allocate(binding, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}});
            WriteImage(table, 0, canvas);
            layout = Layout({binding});
        }

        void Record(VkCommandBuffer cmd) override
        {
            Canvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
            Dispatch(cmd, pipeline, layout, table);
        }
    };
}
