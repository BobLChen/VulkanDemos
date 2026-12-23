#pragma once

#include "Demo/DVKCommon.h"

// A vertexless draw in the main color pass only. No descriptors, clears or
// depth/stencil writes. Record it before the sample binds its own state.
namespace classic
{
    class Backdrop
    {
    public:
        void Init(const std::shared_ptr<VulkanDevice>& device, VkRenderPass pass, VkPipelineCache cache)
        {
            shader.reset(vk_demo::DVKShader::Create(device,
                "assets/shaders/9_LoadMesh/Studio.vert.spv", "assets/shaders/9_LoadMesh/Studio.frag.spv"));
            vk_demo::DVKGfxPipelineInfo state;
            state.shader = shader.get();
            state.rasterizationState.cullMode = VK_CULL_MODE_NONE;
            state.depthStencilState.depthTestEnable = VK_FALSE;
            state.depthStencilState.depthWriteEnable = VK_FALSE;
            state.depthStencilState.stencilTestEnable = VK_FALSE;
            pipeline.reset(vk_demo::DVKGfxPipeline::Create(device, cache, state, {}, {}, shader->pipelineLayout, pass));
        }

        void Draw(VkCommandBuffer cmd, VkRect2D area, uint32 lesson) const
        {
            VkViewport view = {float(area.offset.x), float(area.offset.y),
                float(area.extent.width), float(area.extent.height), 0.0f, 1.0f};
            vkCmdSetViewport(cmd, 0, 1, &view);
            vkCmdSetScissor(cmd, 0, 1, &area);
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline->pipeline);
            vkCmdDraw(cmd, 3, 1, 0, lesson);
        }

        void Destroy()
        {
            pipeline.reset();
            shader.reset();
        }

    private:
        std::unique_ptr<vk_demo::DVKShader> shader;
        std::unique_ptr<vk_demo::DVKGfxPipeline> pipeline;
    };
}
