#include "../common/modern/Lab.h"

using namespace modern;

// 先看 Cull.comp 如何用原子计数紧排命令，
// 再看 Record 如何让绘制阶段读取同一缓冲中的计数和命令。
class IndirectCountDemo final : public Lab
{
public:
    explicit IndirectCountDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "77  /  Indirect Count", "vkCmdDrawIndirectCount", "Orbit\0Radial gate\0Wipe\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan13Features supportedVulkan13 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceVulkan11Features supportedVulkan11 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedVulkan11;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan12.drawIndirectCount)
        {
            return "drawIndirectCount";
        }
        if (!supportedVulkan11.shaderDrawParameters)
        {
            return "shaderDrawParameters";
        }
        if (!supported.features.multiDrawIndirect)
        {
            return "multiDrawIndirect";
        }
        if (!supported.features.drawIndirectFirstInstance)
        {
            return "drawIndirectFirstInstance";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan12.drawIndirectCount = VK_TRUE;
        m_Vulkan11.shaderDrawParameters = VK_TRUE;
        m_DeviceFeatures.features.multiDrawIndirect = VK_TRUE;
        m_DeviceFeatures.features.drawIndirectFirstInstance = VK_TRUE;
        return nullptr;
    }

    static constexpr uint32 capacity = 4096;

    virtual void Build() override
    {
        m_Commands = NewBuffer(16 + capacity * sizeof(VkDrawIndirectCommand),
            VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
                VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        MODERN_CHECK(m_Commands->Map());
        auto binding = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}});
        m_Table = Allocate(binding, {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
        WriteBuffer(m_Table, 0, m_Commands);
        m_Layout = Layout({binding});

        VkComputePipelineCreateInfo computeInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        computeInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        computeInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        computeInfo.stage.module = Module("77_IndirectCount/Cull.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        computeInfo.stage.pName = "main";
        computeInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &computeInfo, nullptr, &m_Cull));
        Own(m_Cull);

        GraphicsPipelineState drawState;
        drawState.stages[0].module = Module("77_IndirectCount/Flock.vert", VK_SHADER_STAGE_VERTEX_BIT);
        drawState.stages[1].module = Module("77_IndirectCount/Flock.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        drawState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &drawState.pipeline, nullptr, &m_Draw));
        Own(m_Draw);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        GenerateDrawCommands(cmd);
        DrawVisibleInstances(cmd);
    }

    void GenerateDrawCommands(VkCommandBuffer cmd)
    {
        // 前 16 字节存放计数与填充，后方紧接 VkDrawIndirectCommand 数组。
        vkCmdFillBuffer(cmd, m_Commands->buffer, 0, 16, 0);

        VkMemoryBarrier2 counterReset = {VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        counterReset.srcStageMask = VK_PIPELINE_STAGE_2_CLEAR_BIT | VK_PIPELINE_STAGE_2_COPY_BIT;
        counterReset.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        counterReset.dstStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        counterReset.dstAccessMask = VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_SHADER_WRITE_BIT;
        VkDependencyInfo computeAccess = {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        computeAccess.memoryBarrierCount = 1;
        computeAccess.pMemoryBarriers = &counterReset;
        vkCmdPipelineBarrier2(cmd, &computeAccess);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Cull);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push cullParams = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(cullParams), &cullParams);
        vkCmdDispatch(cmd, capacity / 64, 1, 1);

        VkMemoryBarrier2 generatedDraws = {VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        generatedDraws.srcStageMask = VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT;
        generatedDraws.srcAccessMask = VK_ACCESS_2_SHADER_STORAGE_WRITE_BIT;
        generatedDraws.dstStageMask = VK_PIPELINE_STAGE_2_DRAW_INDIRECT_BIT | VK_PIPELINE_STAGE_2_HOST_BIT;
        generatedDraws.dstAccessMask = VK_ACCESS_2_INDIRECT_COMMAND_READ_BIT | VK_ACCESS_2_HOST_READ_BIT;
        VkDependencyInfo indirectRead = {VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        indirectRead.memoryBarrierCount = 1;
        indirectRead.pMemoryBarriers = &generatedDraws;
        vkCmdPipelineBarrier2(cmd, &indirectRead);
    }

    void DrawVisibleInstances(VkCommandBuffer cmd)
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo colorTarget = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        colorTarget.imageView = m_Canvas->imageView;
        colorTarget.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorTarget.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorTarget.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorTarget.clearValue.color = {{0.013f, 0.024f, 0.053f, 1.0f}};

        VkRenderingInfo rendering = {VK_STRUCTURE_TYPE_RENDERING_INFO};
        rendering.renderArea.extent = m_Extent;
        rendering.layerCount = 1;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachments = &colorTarget;
        vkCmdBeginRendering(cmd, &rendering);
        Viewport(cmd);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Draw);
        const auto params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        auto vkCmdDrawIndirectCount = DeviceProc<PFN_vkCmdDrawIndirectCount>("vkCmdDrawIndirectCount");
        vkCmdDrawIndirectCount(cmd, m_Commands->buffer, 16, m_Commands->buffer, 0, capacity,
            sizeof(VkDrawIndirectCommand));
        vkCmdEndRendering(cmd);
    }

    virtual void AfterPresent() override
    {
        m_Visible = *static_cast<const uint32*>(m_Commands->mapped);
        m_Stats = std::to_string(m_Visible) + " / 4096 draws";
    }

    virtual bool CheckResult() override
    {
        return m_Visible > 0 && m_Visible < capacity;
    }

private:
    Buffer*                         m_Commands = nullptr;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Cull = VK_NULL_HANDLE;
    VkPipeline                      m_Draw = VK_NULL_HANDLE;
    uint32                          m_Visible = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<IndirectCountDemo>(cmdLine);
}
