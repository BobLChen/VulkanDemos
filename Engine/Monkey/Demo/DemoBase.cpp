#include "DemoBase.h"
#include "Demo/FrameCapture.h"
#include "DVKDefaultRes.h"
#include "DVKCommand.h"
#include <cstdio>

bool DemoBase::ExerciseOption(const char* label, int32& selected, int32 count, int32 first, int32 step)
{
    if (!m_Exercise || count <= 0) {
        return false;
    }
    const uint32 frame = m_SwapChain->GetPresentCount();
    const int32 index = static_cast<int32>(frame % static_cast<uint32>(count));
    const int32 value = first + step * index;
    const bool changed = value != selected;
    selected = value;
    if (frame < static_cast<uint32>(count)) {
#if PLATFORM_ANDROID
        android_demo::Log(ANDROID_LOG_INFO, "option=%s index=%d count=%d value=%d", label, index, count, value);
#else
        std::fprintf(stderr, "[Demo] option=%s index=%d count=%d value=%d\n", label, index, count, value);
#endif
    }
    return changed;
}

bool DemoBase::ExerciseOption(const char* label, bool& selected)
{
    int32 choice = selected ? 1 : 0;
    const bool changed = ExerciseOption(label, choice, 2);
    selected = choice != 0;
    return changed;
}

void DemoBase::Setup()
{
    auto vulkanRHI    = GetVulkanRHI();
    auto vulkanDevice = vulkanRHI->GetDevice();

    m_SwapChain     = vulkanRHI->GetSwapChain();

    m_Device        = vulkanDevice->GetInstanceHandle();
    m_VulkanDevice  = vulkanDevice;
    m_GfxQueue      = vulkanDevice->GetGraphicsQueue()->GetHandle();

    m_FrameWidth    = vulkanRHI->GetSwapChain()->GetWidth();
    m_FrameHeight   = vulkanRHI->GetSwapChain()->GetHeight();
}

std::vector<VkSubpassDependency> DemoBase::InputAttachmentDependencies()
{
    const VkPipelineStageFlags stages = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                                        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
                                        VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    const VkAccessFlags writes = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
                                 VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    const VkAccessFlags attachmentAccess = writes | VK_ACCESS_COLOR_ATTACHMENT_READ_BIT |
                                           VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;

    // The input attachments are also stored/discarded at their last use, in subpass 1.
    // The acquired swapchain image first participates there, so it needs its own dependency.
    return {
        { VK_SUBPASS_EXTERNAL, 0, stages, stages, writes, attachmentAccess, VK_DEPENDENCY_BY_REGION_BIT },
        { 0, 1, stages, stages | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, writes,
          writes | VK_ACCESS_INPUT_ATTACHMENT_READ_BIT, VK_DEPENDENCY_BY_REGION_BIT },
        { VK_SUBPASS_EXTERNAL, 1, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
          VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, 0, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_DEPENDENCY_BY_REGION_BIT },
        { 1, VK_SUBPASS_EXTERNAL, stages, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, writes, 0, VK_DEPENDENCY_BY_REGION_BIT }
    };
}

bool DemoBase::AcquireBackbufferIndex(int32& index)
{
    index = m_SwapChain->AcquireImageIndex(&m_PresentComplete);
    if (index < 0) {
        Engine::Get()->RequestExit(true);
        return false;
    }
    return true;
}

void DemoBase::Present(int backBufferIndex)
{
    VkSubmitInfo submitInfo = {};
    submitInfo.sType                = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.pWaitDstStageMask    = &m_WaitStageMask;
    submitInfo.pWaitSemaphores      = &m_PresentComplete;
    submitInfo.waitSemaphoreCount   = 1;
    submitInfo.pSignalSemaphores    = &m_SwapChain->GetRenderFinishedSemaphore(backBufferIndex);
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pCommandBuffers      = &(m_CommandBuffers[backBufferIndex]);
    submitInfo.commandBufferCount   = 1;
    vk_demo::FrameCapture capture(submitInfo, m_CommandPool, backBufferIndex);
#if PLATFORM_ANDROID
    m_SwapChain->AppendPresentation(submitInfo, backBufferIndex);
#endif

    VERIFYVULKANRESULT(vkResetFences(m_Device, 1, &(m_Fences[backBufferIndex])));

    VERIFYVULKANRESULT(vkQueueSubmit(m_GfxQueue, 1, &submitInfo, m_Fences[backBufferIndex]));
    VERIFYVULKANRESULT(vkWaitForFences(m_Device, 1, &(m_Fences[backBufferIndex]), true, MAX_uint64));

    // present
    capture.Write();
    if (m_SwapChain->Present() != VulkanSwapChain::SwapStatus::Healthy) {
        Engine::Get()->RequestExit(true);
    }
}

uint32 DemoBase::GetMemoryTypeFromProperties(uint32 typeBits, VkMemoryPropertyFlags properties)
{
    uint32 memoryTypeIndex = 0;
    GetVulkanRHI()->GetDevice()->GetMemoryManager().GetMemoryTypeFromProperties(typeBits, properties, &memoryTypeIndex);
    return memoryTypeIndex;
}

void DemoBase::DestroyPipelineCache()
{
    VkDevice device = GetVulkanRHI()->GetDevice()->GetInstanceHandle();
    vkDestroyPipelineCache(device, m_PipelineCache, VULKAN_CPU_ALLOCATOR);
    m_PipelineCache = VK_NULL_HANDLE;
}

void DemoBase::CreatePipelineCache()
{
    VkDevice device = GetVulkanRHI()->GetDevice()->GetInstanceHandle();

    VkPipelineCacheCreateInfo createInfo;
    ZeroVulkanStruct(createInfo, VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO);
    VERIFYVULKANRESULT(vkCreatePipelineCache(device, &createInfo, VULKAN_CPU_ALLOCATOR, &m_PipelineCache));
}

void DemoBase::CreateFences()
{
    VkDevice device  = GetVulkanRHI()->GetDevice()->GetInstanceHandle();
    int32 frameCount = GetVulkanRHI()->GetSwapChain()->GetBackBufferCount();

    VkFenceCreateInfo fenceCreateInfo;
    ZeroVulkanStruct(fenceCreateInfo, VK_STRUCTURE_TYPE_FENCE_CREATE_INFO);
    fenceCreateInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    m_Fences.resize(frameCount);
    for (int32 i = 0; i < m_Fences.size(); ++i)
    {
        VERIFYVULKANRESULT(vkCreateFence(device, &fenceCreateInfo, VULKAN_CPU_ALLOCATOR, &m_Fences[i]));
    }
}

void DemoBase::DestroyFences()
{
    VkDevice device = GetVulkanRHI()->GetDevice()->GetInstanceHandle();

    for (int32 i = 0; i < m_Fences.size(); ++i)
    {
        vkDestroyFence(device, m_Fences[i], VULKAN_CPU_ALLOCATOR);
    }
}

void DemoBase::CreateDefaultRes()
{
    vk_demo::DVKCommandBuffer* cmdbuffer = vk_demo::DVKCommandBuffer::Create(GetVulkanRHI()->GetDevice(), m_CommandPool);
    vk_demo::DVKDefaultRes::Init(GetVulkanRHI()->GetDevice(), cmdbuffer);
    delete cmdbuffer;
}

void DemoBase::DestroyDefaultRes()
{
    vk_demo::DVKDefaultRes::Destroy();
}

void DemoBase::CreateCommandBuffers()
{
    VkDevice device = GetVulkanRHI()->GetDevice()->GetInstanceHandle();

    VkCommandPoolCreateInfo cmdPoolInfo;
    ZeroVulkanStruct(cmdPoolInfo, VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO);
    cmdPoolInfo.queueFamilyIndex = GetVulkanRHI()->GetDevice()->GetGraphicsQueue()->GetFamilyIndex();
    cmdPoolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    VERIFYVULKANRESULT(vkCreateCommandPool(device, &cmdPoolInfo, VULKAN_CPU_ALLOCATOR, &m_CommandPool));

    VkCommandPoolCreateInfo computePoolInfo;
    ZeroVulkanStruct(computePoolInfo, VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO);
    computePoolInfo.queueFamilyIndex = GetVulkanRHI()->GetDevice()->GetComputeQueue()->GetFamilyIndex();
    computePoolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    VERIFYVULKANRESULT(vkCreateCommandPool(device, &computePoolInfo, VULKAN_CPU_ALLOCATOR, &m_ComputeCommandPool));

    VkCommandBufferAllocateInfo cmdBufferInfo;
    ZeroVulkanStruct(cmdBufferInfo, VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO);
    cmdBufferInfo.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmdBufferInfo.commandBufferCount = 1;
    cmdBufferInfo.commandPool        = m_CommandPool;

    m_CommandBuffers.resize(GetVulkanRHI()->GetSwapChain()->GetBackBufferCount());
    for (int32 i = 0; i < m_CommandBuffers.size(); ++i)
    {
        vkAllocateCommandBuffers(device, &cmdBufferInfo, &(m_CommandBuffers[i]));
    }
}

void DemoBase::DestroyCommandBuffers()
{
    VkDevice device = GetVulkanRHI()->GetDevice()->GetInstanceHandle();
    for (int32 i = 0; i < m_CommandBuffers.size(); ++i)
    {
        vkFreeCommandBuffers(device, m_CommandPool, 1, &(m_CommandBuffers[i]));
    }

    vkDestroyCommandPool(device, m_CommandPool, VULKAN_CPU_ALLOCATOR);

    vkDestroyCommandPool(device, m_ComputeCommandPool, VULKAN_CPU_ALLOCATOR);
}
