
#include "Common/Common.h"
#include "Common/Log.h"

#include "Engine.h"
#include "Application/Application.h"
#include "Application/GenericApplication.h"

#include "RHIDefinitions.h"
#include "VulkanRHI.h"
#include "VulkanPlatform.h"
#include "VulkanDevice.h"
#include "VulkanQueue.h"
#include "VulkanMemory.h"
#include "VulkanSwapChain.h"
#include <algorithm>
#include <cstdio>
#include <cstring>

VulkanRHI::VulkanRHI()
	: m_Instance(VK_NULL_HANDLE)
	, m_Device(nullptr)
	, m_SwapChain(nullptr)
    , m_PixelFormat(PF_B8G8R8A8)
{
	
}

VulkanRHI::~VulkanRHI()
{

}

void VulkanRHI::Init(bool gpuAssisted)
{
    m_GPUAssisted = gpuAssisted;
	if (!VulkanPlatform::LoadVulkanLibrary()) {
		MLOG("%s\n", "Failed load vulkan libarary.");
		return;
	}

	InitInstance();
}

void VulkanRHI::PostInit()
{

}

void VulkanRHI::Shutdown()
{
    DestorySwapChain();
    if (m_Device && m_Device->GetInstanceHandle() != VK_NULL_HANDLE) {
        m_Device->Destroy();
    }
    m_Device = nullptr;
    if (m_Instance == VK_NULL_HANDLE) {
        return;
    }
#if MONKEY_DEBUG
    RemoveDebugLayerCallback();
#endif
    vkDestroyInstance(m_Instance, VULKAN_CPU_ALLOCATOR);
    m_Instance = VK_NULL_HANDLE;
}

void VulkanRHI::InitInstance()
{
	CreateInstance();
	if (m_Instance == VK_NULL_HANDLE || !VulkanPlatform::LoadVulkanInstanceFunctions(m_Instance)) {
		MLOG("%s\n", "Failed load vulkan instance functions.");
		return;
	}
#if MONKEY_DEBUG
    SetupDebugLayerCallback();
#endif
    SelectAndInitDevice();
    if (m_Device && m_Device->GetInstanceHandle() != VK_NULL_HANDLE) {
        RecreateSwapChain();
    }
}

void VulkanRHI::RecreateSwapChain()
{
	DestorySwapChain();

    uint32 desiredNumBackBuffers = 3;
    int32 width  = Engine::Get()->GetPlatformWindow()->GetWidth();
    int32 height = Engine::Get()->GetPlatformWindow()->GetHeight();
    m_SwapChain  = std::shared_ptr<VulkanSwapChain>(new VulkanSwapChain(m_Instance, m_Device, m_PixelFormat, width, height, &desiredNumBackBuffers, m_BackbufferImages, 1, m_Profile));
	
	m_BackbufferViews.resize(m_BackbufferImages.size());
	for (int32 i = 0; i < m_BackbufferViews.size(); ++i)
    {
        VkImageViewCreateInfo imageViewCreateInfo;
        ZeroVulkanStruct(imageViewCreateInfo, VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO);
        imageViewCreateInfo.format     = PixelFormatToVkFormat(m_PixelFormat, false);
        imageViewCreateInfo.components = m_Device->GetFormatComponentMapping(m_PixelFormat);
        imageViewCreateInfo.viewType   = VK_IMAGE_VIEW_TYPE_2D;
        imageViewCreateInfo.image      = m_BackbufferImages[i];
        imageViewCreateInfo.subresourceRange.aspectMask     = VK_IMAGE_ASPECT_COLOR_BIT;
        imageViewCreateInfo.subresourceRange.baseMipLevel   = 0;
        imageViewCreateInfo.subresourceRange.levelCount     = 1;
        imageViewCreateInfo.subresourceRange.baseArrayLayer = 0;
        imageViewCreateInfo.subresourceRange.layerCount     = 1;
        VERIFYVULKANRESULT(vkCreateImageView(m_Device->GetInstanceHandle(), &imageViewCreateInfo, VULKAN_CPU_ALLOCATOR, &(m_BackbufferViews[i])));
    }

}

void VulkanRHI::DestorySwapChain()
{
    for (VkImageView view : m_BackbufferViews) {
        vkDestroyImageView(m_Device->GetInstanceHandle(), view, VULKAN_CPU_ALLOCATOR);
    }
    m_BackbufferViews.clear();
    m_BackbufferImages.clear();
    m_SwapChain = nullptr;
}

void VulkanRHI::CreateInstance()
{
	GetInstanceLayersAndExtensions(m_InstanceExtensions, m_InstanceLayers);
	
	if (m_AppInstanceExtensions.size() > 0)
	{
		MLOG("Using app instance extensions");
		for (int32 i = 0; i < m_AppInstanceExtensions.size(); ++i)
		{
			m_InstanceExtensions.push_back(m_AppInstanceExtensions[i]);
			MLOG("* %s", m_AppInstanceExtensions[i]);
		}
	}
	
	VkApplicationInfo appInfo;
	ZeroVulkanStruct(appInfo, VK_STRUCTURE_TYPE_APPLICATION_INFO);
	appInfo.pApplicationName   = Engine::Get()->GetTitle();
	appInfo.applicationVersion = VK_MAKE_VERSION(0, 0, 0);
	appInfo.pEngineName        = ENGINE_NAME;
	appInfo.engineVersion      = VK_MAKE_VERSION(0, 0, 0);
    
#if PLATFORM_IOS
    appInfo.apiVersion         = VK_API_VERSION_1_0;
#else
    appInfo.apiVersion         = VK_API_VERSION_1_1;
#if defined(VK_VERSION_1_2) && (PLATFORM_WINDOWS || PLATFORM_LINUX)
    if (m_GPUAssisted) {
        appInfo.apiVersion = VK_API_VERSION_1_2;
    }
#endif
#endif
	
    if (m_Profile) {
        appInfo.apiVersion = m_Profile->apiVersion;
    }

	VkInstanceCreateInfo instanceCreateInfo;
	ZeroVulkanStruct(instanceCreateInfo, VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO);
    if (m_Profile) instanceCreateInfo.flags = m_Profile->instanceFlags;
	instanceCreateInfo.pApplicationInfo        = &appInfo;
	instanceCreateInfo.enabledExtensionCount   = uint32_t(m_InstanceExtensions.size());
	instanceCreateInfo.ppEnabledExtensionNames = m_InstanceExtensions.size() > 0 ? m_InstanceExtensions.data() : nullptr;
	instanceCreateInfo.enabledLayerCount       = uint32_t(m_InstanceLayers.size());
	instanceCreateInfo.ppEnabledLayerNames     = m_InstanceLayers.size() > 0 ? m_InstanceLayers.data() : nullptr;

#if MONKEY_DEBUG
    // The permanent messenger cannot observe instance creation or destruction.
    VkDebugUtilsMessengerCreateInfoEXT debugInfo = {};
    if (GetDebugMessengerInfo(debugInfo)) {
        instanceCreateInfo.pNext = &debugInfo;
    }
#if PLATFORM_ANDROID
    VkValidationFeaturesEXT validation = {};
    const VkValidationFeatureEnableEXT sync = VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT;
    for (const auto* extension : m_InstanceExtensions) {
        if (std::strcmp(extension, VK_EXT_VALIDATION_FEATURES_EXTENSION_NAME) == 0) {
            validation.sType = VK_STRUCTURE_TYPE_VALIDATION_FEATURES_EXT;
            validation.enabledValidationFeatureCount = 1;
            validation.pEnabledValidationFeatures = &sync;
            validation.pNext = instanceCreateInfo.pNext;
            instanceCreateInfo.pNext = &validation;
            android_demo::Log(ANDROID_LOG_INFO, "sync=on");
            break;
        }
    }
#endif
#endif

	VkResult result = vkCreateInstance(&instanceCreateInfo, VULKAN_CPU_ALLOCATOR, &m_Instance);
	if (result == VK_ERROR_INCOMPATIBLE_DRIVER) 
	{
		MLOG("%s", "Cannot find a compatible Vulkan driver (ICD).");
	}
	else if (result == VK_ERROR_EXTENSION_NOT_PRESENT)
	{
		std::string missingExtensions;
		uint32 propertyCount = 0;
		vkEnumerateInstanceExtensionProperties(nullptr, &propertyCount, nullptr);
		std::vector<VkExtensionProperties> properties(propertyCount);
		vkEnumerateInstanceExtensionProperties(nullptr, &propertyCount, properties.data());

		for (const char* extension : m_InstanceExtensions)
		{
			bool found = false;
			for (uint32 i = 0; i < propertyCount; ++i)
			{
				const char* propExtension = properties[i].extensionName;
				if (strcmp(propExtension, extension) == 0) {
					found = true;
					break;
				}
			}
			if (!found) {
				std::string extensionStr(extension);
				missingExtensions += extensionStr + "\n";
			}
		}

		MLOG("Vulkan driver doesn't contain specified extensions:\n%s", missingExtensions.c_str());
	}
	else if (result != VK_SUCCESS) {
		MLOG("Vulkan failed to create instance.");
	}
	else {
		MLOG("Vulkan successed to create instance.");
	}
}

void VulkanRHI::SelectAndInitDevice()
{
	uint32_t gpuCount = 0;
    VkResult result = vkEnumeratePhysicalDevices(m_Instance, &gpuCount, nullptr);

    if (result != VK_SUCCESS) {
        MLOG("%s\n", "Cannot find a compatible Vulkan device or driver. Try updating your video driver to a more recent version and make sure your video card supports Vulkan.");
        return;
    }
    
    if (gpuCount == 0) {
        MLOG("%s\n", "Couldn't enumerate physical devices! Make sure your drivers are up to date and that you are not pending a reboot.");
        return;
    }

	MLOG("Found %d device(s)", gpuCount);

    std::vector<VkPhysicalDevice> physicalDevices(gpuCount);
    if (vkEnumeratePhysicalDevices(m_Instance, &gpuCount, physicalDevices.data()) != VK_SUCCESS) {
        return;
    }

    // Prefer a discrete GPU, but only among devices that support this example's extensions.
    int32 deviceIndex = -1;
    std::string unsupported;
    for (uint32 index = 0; index < gpuCount; ++index)
    {
        uint32 count = 0;
        if (vkEnumerateDeviceExtensionProperties(physicalDevices[index], nullptr, &count, nullptr) != VK_SUCCESS) {
            continue;
        }
        std::vector<VkExtensionProperties> extensions(count);
        if (vkEnumerateDeviceExtensionProperties(physicalDevices[index], nullptr, &count, extensions.data()) != VK_SUCCESS) {
            continue;
        }
        const auto supports = [&extensions](const char* name) {
            return std::any_of(extensions.begin(), extensions.end(), [name](const VkExtensionProperties& ext) {
                return std::strcmp(name, ext.extensionName) == 0;
            });
        };
        const auto missing = std::find_if(m_AppDeviceExtensions.begin(), m_AppDeviceExtensions.end(),
            [&supports](const char* name) { return !supports(name); });
        if (missing != m_AppDeviceExtensions.end() || !supports(VK_KHR_SWAPCHAIN_EXTENSION_NAME)) {
            unsupported = missing == m_AppDeviceExtensions.end() ? VK_KHR_SWAPCHAIN_EXTENSION_NAME : *missing;
            continue;
        }

        auto candidate = std::make_shared<VulkanDevice>(physicalDevices[index]);
        const bool discrete = candidate->QueryGPU(index);
        if (m_GPUAssisted && candidate->GetDeviceProperties().apiVersion < VK_MAKE_VERSION(1, 2, 0)) {
            continue;
        }
        if (m_Profile) {
            if (candidate->GetDeviceProperties().apiVersion < m_Profile->apiVersion) {
                unsupported = "Vulkan API version";
                continue;
            }
            const char* reason = m_Profile->Check(m_Instance, physicalDevices[index], m_GPUAssisted);
            if (reason) {
                unsupported = reason;
                continue;
            }
        }
        if (!m_Device || discrete) {
            m_Device = candidate;
            deviceIndex = static_cast<int32>(index);
        }
        if (discrete) {
            break;
        }
    }
    if (!m_Device) {
        if (m_Profile) {
            std::fprintf(stderr, "[Demo] unsupported=%s\n", unsupported.empty() ? "swapchain" : unsupported.c_str());
        }
        std::fprintf(stderr, "[Demo] No compatible Vulkan device. Required extensions:");
        for (const char* name : m_AppDeviceExtensions) {
            std::fprintf(stderr, " %s", name);
        }
        std::fprintf(stderr, "\n");
        return;
    }
    std::fprintf(stderr, "[Demo] device=%s\n", m_Device->GetDeviceProperties().deviceName);
    for (const char* name : m_AppDeviceExtensions) {
        m_Device->AddAppDeviceExtensions(name);
    }
    m_Device->SetPhysicalDeviceFeatures(m_PhysicalDeviceFeatures2);
    // Profiles request the validation features in their own chain, avoiding duplicate pNext entries.
    m_Device->InitGPU(deviceIndex, m_GPUAssisted && !m_Profile, m_Profile ? m_Profile->extraQueues : 0);
}
