#pragma once

#include "Vulkan/VulkanRHI.h"
#include <functional>
#include <vector>

namespace modern
{
    // Each lesson attaches only the feature structs it uses. Query all bits, report
    // the first missing requirement, then clear everything except the requested bits.
    class Profile final : public VulkanProfile
    {
        struct Bit
        {
            VkBool32* enabled;
            const char* name;
        };

        std::vector<Bit> bits;
        std::vector<std::function<void()>> reset;

    public:
        uint32 preferredVendor = 0;
        VkPhysicalDeviceFeatures2 root{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan11Features v11{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
        VkPhysicalDeviceVulkan12Features v12{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceVulkan13Features v13{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
#ifdef VK_VERSION_1_4
        VkPhysicalDeviceVulkan14Features v14{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES};
        void Core14()
        {
            apiVersion = VK_API_VERSION_1_4;
            Attach(v14);
        }
#endif
        template<typename T>
        void Attach(T& block)
        {
            block.pNext = root.pNext;
            root.pNext = &block;
            reset.emplace_back([&block]() {
                const auto type = block.sType;
                auto* next = block.pNext;
                block = {};
                block.sType = type;
                block.pNext = next;
            });
        }

        void Need(VkBool32& field, const char* name) { bits.push_back({&field, name}); }

        Profile()
        {
            apiVersion = VK_API_VERSION_1_3;
            Attach(v11);
            Attach(v12);
            Attach(v13);
            Need(v13.dynamicRendering, "dynamicRendering");
            Need(v13.synchronization2, "synchronization2");
            Need(v13.maintenance4, "maintenance4");
        }

        Profile(const Profile&) = delete;
        Profile& operator=(const Profile&) = delete;

        const char* Check(VkInstance instance, VkPhysicalDevice gpu, bool gpuAssisted) override
        {
            if (preferredVendor) {
                VkPhysicalDeviceProperties props{};
                vkGetPhysicalDeviceProperties(gpu, &props);
                if (props.vendorID != preferredVendor) return "selected device vendor";
            }
            auto query = reinterpret_cast<PFN_vkGetPhysicalDeviceFeatures2>(
                vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceFeatures2"));
            if (!query) return "vkGetPhysicalDeviceFeatures2";
            query(gpu, &root);
            const char* reason = nullptr;
            for (auto bit : bits) {
                if (!*bit.enabled && !reason) reason = bit.name;
            }
            if (gpuAssisted && !(v12.timelineSemaphore && v12.bufferDeviceAddress && v12.vulkanMemoryModel &&
                v12.vulkanMemoryModelDeviceScope && v12.scalarBlockLayout && v12.storageBuffer8BitAccess &&
                v12.shaderInt8 && v11.storageBuffer16BitAccess)) reason = "GPU-assisted validation features";

            // The engine enables VK_KHR_sampler_mirror_clamp_to_edge when advertised.
            const auto mirror = v12.samplerMirrorClampToEdge;
            for (const auto& clear : reset) clear();
            v12.samplerMirrorClampToEdge = mirror;
            for (auto bit : bits) *bit.enabled = VK_TRUE;
            if (gpuAssisted) {
                v12.timelineSemaphore = v12.bufferDeviceAddress = v12.vulkanMemoryModel = VK_TRUE;
                v12.vulkanMemoryModelDeviceScope = v12.scalarBlockLayout = VK_TRUE;
                v12.storageBuffer8BitAccess = v12.shaderInt8 = v11.storageBuffer16BitAccess = VK_TRUE;
            }
            return reason;
        }
    };
}
