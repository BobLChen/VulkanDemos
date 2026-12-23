#pragma once

#include "Vulkan/VulkanCommon.h"

namespace ray_tracing
{
    // The samples use VK_NV_ray_tracing, without requiring the KHR acceleration
    // structure feature. Cover both subsequent TLAS builds and ray dispatches.
    inline void FinishBuild(VkCommandBuffer commandBuffer)
    {
        VkMemoryBarrier barrier = {};
        barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        barrier.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_NV;
        barrier.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_NV;
        vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                             VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 1, &barrier, 0, nullptr, 0, nullptr);
    }

    // The storage image stays in GENERAL for both the post-process and history reads.
    inline void FinishTrace(VkCommandBuffer commandBuffer)
    {
        VkMemoryBarrier barrier = {};
        barrier.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        // The NV stage tokens alias KHR tokens. Use the portable stage superset
        // for an NV-only device, and limit visibility to the shader accesses above.
        vkCmdPipelineBarrier(commandBuffer, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT,
                             VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 1, &barrier, 0, nullptr, 0, nullptr);
    }
}
