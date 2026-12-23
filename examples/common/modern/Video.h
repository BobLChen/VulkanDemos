#pragma once

#include "Images.h"

namespace modern
{
    // Query exactly one codec profile at a time. Never assume that encode and
    // decode share a queue, a reference format, or memory requirements.
    class Video : public Images
    {
    protected:
        using Images::Images;

        struct Session
        {
            VkVideoSessionKHR session{};
            VkDeviceSize bytes = 0;
            VkExtent2D maximum{};
            VkFormat picture{}, reference{};
            VkDeviceSize alignment = 1;
            bool distinct = false;
            uint32 family = 0, formats = 0, dpb = 0;
            uint32 quality = 0, feedback = 0, refresh = 0, mapWidth = 0;
        };

        std::vector<Session> m_Sessions;

        uint32 QueueFamily(VkVideoCodecOperationFlagBitsKHR op)
        {
            auto query = MODERN_INSTANCE(vkGetPhysicalDeviceQueueFamilyProperties2);
            uint32 count = 0;
            query(m_Gpu, &count, nullptr);
            std::vector<VkQueueFamilyVideoPropertiesKHR> codecs(count,
                {VK_STRUCTURE_TYPE_QUEUE_FAMILY_VIDEO_PROPERTIES_KHR});
            std::vector<VkQueueFamilyProperties2> families(count, {VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2});
            for (uint32 i = 0; i < count; ++i)
            {
                families[i].pNext = &codecs[i];
            }
            query(m_Gpu, &count, families.data());
            for (uint32 i = 0; i < count; ++i)
            {
                if (codecs[i].videoCodecOperations & op)
                {
                    return i;
                }
            }
            throw std::runtime_error("Missing video queue family");
        }

        VkFormat Format(const VkVideoProfileInfoKHR& codec, VkImageUsageFlags usage, uint32& count)
        {
            VkVideoProfileListInfoKHR list{VK_STRUCTURE_TYPE_VIDEO_PROFILE_LIST_INFO_KHR};
            list.profileCount = 1;
            list.pProfiles = &codec;
            VkPhysicalDeviceVideoFormatInfoKHR request{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_FORMAT_INFO_KHR,
                &list};
            request.imageUsage = usage;
            auto formats = MODERN_INSTANCE(vkGetPhysicalDeviceVideoFormatPropertiesKHR);
            count = 0;
            MODERN_CHECK(formats(m_Gpu, &request, &count, nullptr));
            if (!count)
            {
                throw std::runtime_error("No picture format for this profile");
            }
            std::vector<VkVideoFormatPropertiesKHR> supported(count,
                {VK_STRUCTURE_TYPE_VIDEO_FORMAT_PROPERTIES_KHR});
            MODERN_CHECK(formats(m_Gpu, &request, &count, supported.data()));
            for (const auto& item : supported)
            {
                if (item.format == VK_FORMAT_G8_B8R8_2PLANE_420_UNORM)
                {
                    return item.format;
                }
            }
            return supported.front().format;
        }

        void Bind(Session& item)
        {
            auto query = MODERN_DEVICE(vkGetVideoSessionMemoryRequirementsKHR);
            uint32 count = 0;
            MODERN_CHECK(query(m_Device, item.session, &count, nullptr));
            if (!count)
            {
                return;
            }
            std::vector<VkVideoSessionMemoryRequirementsKHR> memory(count,
                {VK_STRUCTURE_TYPE_VIDEO_SESSION_MEMORY_REQUIREMENTS_KHR});
            MODERN_CHECK(query(m_Device, item.session, &count, memory.data()));
            std::vector<VkBindVideoSessionMemoryInfoKHR> bind(count,
                {VK_STRUCTURE_TYPE_BIND_VIDEO_SESSION_MEMORY_INFO_KHR});
            for (uint32 i = 0; i < count; ++i)
            {
                auto& req = memory[i].memoryRequirements;
                VkMemoryAllocateInfo allocation{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
                allocation.allocationSize = req.size;
                MODERN_CHECK(m_VulkanDevice->GetMemoryManager().GetMemoryTypeFromProperties(req.memoryTypeBits, 0,
                    &allocation.memoryTypeIndex));
                VkDeviceMemory handle;
                MODERN_CHECK(vkAllocateMemory(m_Device, &allocation, nullptr, &handle));
                Defer(
                    [this, handle]()
                    {
                        vkFreeMemory(m_Device, handle, nullptr);
                    });
                bind[i].memoryBindIndex = memory[i].memoryBindIndex;
                bind[i].memory = handle;
                bind[i].memorySize = req.size;
                item.bytes += req.size;
            }
            MODERN_CHECK(MODERN_DEVICE(vkBindVideoSessionMemoryKHR)(m_Device, item.session, count, bind.data()));
        }
    };
}
