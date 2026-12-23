#pragma once

#include "Vulkan/VulkanPlatform.h"

namespace android_demo
{
    // Vulkan 1.1 needs the extension forms of the features promoted in 1.2.
    constexpr const char* RayExtensions[] = {
        VK_KHR_BUFFER_DEVICE_ADDRESS_EXTENSION_NAME,
        VK_EXT_DESCRIPTOR_INDEXING_EXTENSION_NAME,
        VK_KHR_DEFERRED_HOST_OPERATIONS_EXTENSION_NAME,
        VK_KHR_SHADER_FLOAT_CONTROLS_EXTENSION_NAME,
        VK_KHR_SPIRV_1_4_EXTENSION_NAME,
        VK_KHR_ACCELERATION_STRUCTURE_EXTENSION_NAME,
        VK_KHR_RAY_QUERY_EXTENSION_NAME
    };

    struct RayFeatures
    {
        VkPhysicalDeviceFeatures2 core = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2 };
        VkPhysicalDeviceBufferDeviceAddressFeaturesKHR address = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_BUFFER_DEVICE_ADDRESS_FEATURES_KHR };
        VkPhysicalDeviceAccelerationStructureFeaturesKHR acceleration = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR };
        VkPhysicalDeviceRayQueryFeaturesKHR query = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_QUERY_FEATURES_KHR };

        RayFeatures()
        {
            core.pNext = &address;
            address.pNext = &acceleration;
            acceleration.pNext = &query;
            address.bufferDeviceAddress = acceleration.accelerationStructure = query.rayQuery = VK_TRUE;
        }

        bool Supported() const
        {
            return address.bufferDeviceAddress && acceleration.accelerationStructure && query.rayQuery;
        }
    };
}
