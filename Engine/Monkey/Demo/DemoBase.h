#pragma once

#include "Engine.h"

#include "Common/Common.h"
#include "Common/Log.h"

#include "Vulkan/VulkanCommon.h"

#include "Application/AppModuleBase.h"
#include "Application/GenericWindow.h"
#include "Application/GenericApplication.h"

#include <string>

class DemoBase : public AppModuleBase
{
public:
    DemoBase(int32 width, int32 height, const char* title, const std::vector<std::string>& cmdLine)
        : AppModuleBase(width, height, title)
        , m_Device(VK_NULL_HANDLE)
        , m_VulkanDevice(nullptr)
        , m_GfxQueue(VK_NULL_HANDLE)
        , m_FrameWidth(0)
        , m_FrameHeight(0)
        , m_PipelineCache(VK_NULL_HANDLE)
        , m_PresentComplete(VK_NULL_HANDLE)
        , m_CommandPool(VK_NULL_HANDLE)
        , m_WaitStageMask(VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT)
        , m_SwapChain(VK_NULL_HANDLE)
    {
        for (const auto& arg : cmdLine) {
            m_Exercise |= arg == "--exercise";
        }
    }

    virtual ~DemoBase()
    {

    }

    VkDevice GetDeviceHandle()
    {
        return GetVulkanRHI()->GetDevice()->GetInstanceHandle();
    }

    virtual bool PreInit() override
    {

        return true;
    }

    virtual bool Init() override
    {

        return true;
    }

    virtual void Loop(float time, float delta) override
    {

    }

    virtual void Exist() override
    {

    }

    void Setup();

    // Geometry writes color and depth in pass 0. Pass 1 reads them and writes the swapchain.
    static std::vector<VkSubpassDependency> InputAttachmentDependencies();

    void Prepare() override
    {
        AppModuleBase::Prepare();
        CreateFences();
        CreateCommandBuffers();
        CreatePipelineCache();
        CreateDefaultRes();
    }

    void Release() override
    {
        AppModuleBase::Release();
        DestroyDefaultRes();
        DestroyFences();
        DestroyCommandBuffers();
        DestroyPipelineCache();
    }

    void Present(int backBufferIndex);

    bool AcquireBackbufferIndex(int32& index);

    uint32 GetMemoryTypeFromProperties(uint32 typeBits, VkMemoryPropertyFlags properties);

private:

    void CreateDefaultRes();

    void DestroyDefaultRes();

    void CreateCommandBuffers();

    void DestroyCommandBuffers();

    void CreateFences();

    void DestroyFences();

    void DestroyPipelineCache();

    void CreatePipelineCache();

protected:

    // Test runs can exercise the same state changes as interactive controls.
    bool ExerciseOption(const char* label, int32& selected, int32 count, int32 first = 0, int32 step = 1);
    bool ExerciseOption(const char* label, bool& selected);

    typedef std::shared_ptr<VulkanSwapChain> VulkanSwapChainRef;

    VkDevice                        m_Device;
    std::shared_ptr<VulkanDevice>   m_VulkanDevice;
    VkQueue                         m_GfxQueue;

    int32                           m_FrameWidth;
    int32                           m_FrameHeight;

    VkPipelineCache                 m_PipelineCache;

    std::vector<VkFence>            m_Fences;
    VkSemaphore                     m_PresentComplete;

    VkCommandPool                   m_CommandPool;
    VkCommandPool                   m_ComputeCommandPool;
    std::vector<VkCommandBuffer>    m_CommandBuffers;

    VkPipelineStageFlags            m_WaitStageMask;

    VulkanSwapChainRef              m_SwapChain;

private:
    bool                            m_Exercise = false;

};
