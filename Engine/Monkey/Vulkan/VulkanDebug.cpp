#include "VulkanRHI.h"
#include "VulkanPlatform.h"

#if MONKEY_DEBUG

#include <cstdio>
#include <cstring>

static VKAPI_ATTR VkBool32 VKAPI_CALL DebugUtilsMessengerCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT severity,
    VkDebugUtilsMessageTypeFlagsEXT type,
    const VkDebugUtilsMessengerCallbackDataEXT* data,
    void*)
{
    const char* level = severity & VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT ? "ERROR" : "WARNING";
    const char* id = data->pMessageIdName ? data->pMessageIdName : "unknown";
    const char* message = data->pMessage ? data->pMessage : "";
    // A diagnostic can exceed the fixed buffer in MLOG (notably for synchronization hazards).
    std::fprintf(stderr, "[Vulkan %s] [%s] %s\n", level, id, message);
    std::fflush(stderr);
#if PLATFORM_WINDOWS
    OutputDebugStringA(level);
    OutputDebugStringA(": ");
    OutputDebugStringA(message);
    OutputDebugStringA("\n");
#elif PLATFORM_ANDROID
    android_demo::Log(ANDROID_LOG_WARN, "[Vulkan %s] [%s] %s", level, id, message);
#endif
    return VK_FALSE;
}

bool VulkanRHI::GetDebugMessengerInfo(VkDebugUtilsMessengerCreateInfoEXT& info) const
{
    for (const char* name : m_InstanceExtensions)
    {
        if (std::strcmp(name, VK_EXT_DEBUG_UTILS_EXTENSION_NAME) != 0) {
            continue;
        }
        info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
        info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                               VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
        info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                           VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
        info.pfnUserCallback = DebugUtilsMessengerCallback;
        return true;
    }
    return false;
}

void VulkanRHI::SetupDebugLayerCallback()
{
    VkDebugUtilsMessengerCreateInfoEXT info = {};
    if (!GetDebugMessengerInfo(info)) {
        return;
    }
    auto create = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(m_Instance, "vkCreateDebugUtilsMessengerEXT");
    if (!create || create(m_Instance, &info, VULKAN_CPU_ALLOCATOR, &m_MsgCallback) != VK_SUCCESS) {
        MLOGE("Cannot create Vulkan debug messenger.");
        return;
    }
    for (const char* layer : m_InstanceLayers) {
#if PLATFORM_ANDROID
        android_demo::Log(ANDROID_LOG_INFO, "layer=%s", layer);
#else
        std::fprintf(stderr, "[Vulkan] active layer: %s\n", layer);
#endif
    }
}

void VulkanRHI::RemoveDebugLayerCallback()
{
    if (m_MsgCallback != VK_NULL_HANDLE)
    {
        auto destroy = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(m_Instance, "vkDestroyDebugUtilsMessengerEXT");
        destroy(m_Instance, m_MsgCallback, VULKAN_CPU_ALLOCATOR);
        m_MsgCallback = VK_NULL_HANDLE;
    }
}

#endif