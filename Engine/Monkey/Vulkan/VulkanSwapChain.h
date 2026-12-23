#pragma once

#include "VulkanPlatform.h"
#include "Common/Common.h"

#include <memory>
#include <vector>

#if PLATFORM_ANDROID
class AndroidPresentation;
#endif
class VulkanQueue;
class VulkanFence;
class VulkanDevice;
struct VulkanProfile;

class VulkanSwapChain
{
public:

	enum class SwapStatus
	{
		Healthy     = 0,
		OutOfDate   = -1,
		SurfaceLost = -2,
	};

	VulkanSwapChain(VkInstance instance, std::shared_ptr<VulkanDevice> device, PixelFormat& outPixelFormat, uint32 width, uint32 height, uint32* outDesiredNumBackBuffers, std::vector<VkImage>& outImages, int8 lockToVsync, VulkanProfile* profile = nullptr);

	virtual ~VulkanSwapChain();

	SwapStatus Present();

    // The caller owns this optional chain until the next Present returns.
    void SetPresentInfo(const void* next) { m_PresentInfo = next; }

#if PLATFORM_ANDROID
    static constexpr VkImageLayout RenderLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    void AppendPresentation(VkSubmitInfo& submit, uint32 index);
#else
    static constexpr VkImageLayout RenderLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
#endif

	const VkSemaphore& GetRenderFinishedSemaphore(uint32 imageIndex) const
	{
		return m_RenderFinished[imageIndex];
	}

	int32 AcquireImageIndex(VkSemaphore* outSemaphore);

	FORCE_INLINE int8 DoesLockToVsync() 
	{ 
		return m_LockToVsync;
	}

	FORCE_INLINE VkSwapchainKHR GetInstanceHandle()
	{
		return m_SwapChain;
	}
    
    FORCE_INLINE int32 GetWidth() const
    {
#if PLATFORM_ANDROID
        return m_RenderExtent.width;
#else
        return m_SwapChainInfo.imageExtent.width;
#endif
    }

    FORCE_INLINE int32 GetHeight() const
    {
#if PLATFORM_ANDROID
        return m_RenderExtent.height;
#else
        return m_SwapChainInfo.imageExtent.height;
#endif
    }
    
    FORCE_INLINE uint32 GetPresentCount() const
    {
        return m_NumPresentCalls;
    }

    FORCE_INLINE int32 GetBackBufferCount() const
    {
        return m_BackBufferCount;
    }
    
    FORCE_INLINE const VkSwapchainCreateInfoKHR& GetInfo() const
    {
        return m_SwapChainInfo;
    }

	FORCE_INLINE VkFormat GetColorFormat() const
	{
		return m_ColorFormat;
	}

protected:
	friend class VulkanViewport;
	friend class VulkanQueue;
    
protected:
#if PLATFORM_ANDROID
    VkExtent2D m_RenderExtent = {};
    std::unique_ptr<AndroidPresentation> m_Presentation;
#endif
    const void* m_PresentInfo = nullptr;
	uint32                          m_QueueFamilies[2] = {};
	VkInstance						m_Instance;
	VkSwapchainKHR					m_SwapChain;
	VkSurfaceKHR					m_Surface;
	VkSwapchainCreateInfoKHR		m_SwapChainInfo;
	VkFormat						m_ColorFormat;
	int32							m_BackBufferCount;
	
	std::shared_ptr<VulkanDevice>	m_Device;
	std::vector<VkSemaphore>		m_ImageAcquiredSemaphore;
	std::vector<VkSemaphore>		m_RenderFinished;

	int32							m_CurrentImageIndex;
	int32							m_SemaphoreIndex;
	uint32							m_NumPresentCalls;
	uint32							m_NumAcquireCalls;
	int8							m_LockToVsync;
};
