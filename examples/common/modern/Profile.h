#pragma once

#include "Vulkan/VulkanRHI.h"

namespace modern
{
    // The engine checks each candidate before it creates a logical device.
    // Only the frame loop and optional GPU validation share requirements.
    class Profile : public VulkanProfile
    {
    protected:
        virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
            PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) = 0;

        VkPhysicalDeviceFeatures2 m_DeviceFeatures = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan11Features m_Vulkan11 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
        VkPhysicalDeviceVulkan12Features m_Vulkan12 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceVulkan13Features m_Vulkan13 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
#ifdef VK_VERSION_1_4
        VkPhysicalDeviceVulkan14Features m_Vulkan14 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES};
#endif
        uint32 m_PreferredVendor = 0;

    private:
        virtual const char* Check(VkInstance instance, VkPhysicalDevice physicalDevice,
            bool gpuAssisted) override final
        {
            if (m_PreferredVendor != 0)
            {
                VkPhysicalDeviceProperties properties = {};
                vkGetPhysicalDeviceProperties(physicalDevice, &properties);
                if (properties.vendorID != m_PreferredVendor)
                {
                    return "selected device vendor";
                }
            }

            auto getFeatures = reinterpret_cast<PFN_vkGetPhysicalDeviceFeatures2>(
                vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceFeatures2"));
            if (getFeatures == nullptr)
            {
                return "vkGetPhysicalDeviceFeatures2";
            }

            VkPhysicalDeviceVulkan11Features supported11 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
            VkPhysicalDeviceVulkan12Features supported12 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
            VkPhysicalDeviceVulkan13Features supported13 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
            VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
            supported.pNext = &supported13;
            supported13.pNext = &supported12;
            supported12.pNext = &supported11;
            getFeatures(physicalDevice, &supported);

            if (!supported13.synchronization2)
            {
                return "synchronization2";
            }
            if (!supported13.maintenance4)
            {
                return "maintenance4";
            }

            // Start from a fresh request for each GPU. An unsupported candidate
            // must never leave a linked structure from the previous attempt.
            m_DeviceFeatures = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
            m_Vulkan11 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
            m_Vulkan12 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
            m_Vulkan13 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
            m_DeviceFeatures.pNext = &m_Vulkan13;
            m_Vulkan13.pNext = &m_Vulkan12;
            m_Vulkan12.pNext = &m_Vulkan11;
#ifdef VK_VERSION_1_4
            if (apiVersion >= VK_API_VERSION_1_4)
            {
                m_Vulkan14 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES};
                m_Vulkan11.pNext = &m_Vulkan14;
            }
#endif
            m_Vulkan13.synchronization2 = VK_TRUE;
            m_Vulkan13.maintenance4 = VK_TRUE;
            m_Vulkan12.samplerMirrorClampToEdge = supported12.samplerMirrorClampToEdge;
            if (gpuAssisted)
            {
                if (!supported12.timelineSemaphore || !supported12.bufferDeviceAddress ||
                    !supported12.vulkanMemoryModel || !supported12.vulkanMemoryModelDeviceScope ||
                    !supported12.scalarBlockLayout || !supported12.storageBuffer8BitAccess ||
                    !supported12.shaderInt8 || !supported11.storageBuffer16BitAccess)
                {
                    return "GPU-assisted validation features";
                }

                m_Vulkan11.storageBuffer16BitAccess = VK_TRUE;
                m_Vulkan12.timelineSemaphore = VK_TRUE;
                m_Vulkan12.bufferDeviceAddress = VK_TRUE;
                m_Vulkan12.vulkanMemoryModel = VK_TRUE;
                m_Vulkan12.vulkanMemoryModelDeviceScope = VK_TRUE;
                m_Vulkan12.scalarBlockLayout = VK_TRUE;
                m_Vulkan12.storageBuffer8BitAccess = VK_TRUE;
                m_Vulkan12.shaderInt8 = VK_TRUE;
            }

            return EnableDeviceFeatures(physicalDevice, getFeatures);
        }
    };
}
