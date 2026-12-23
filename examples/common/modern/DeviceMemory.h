#pragma once
#include "Lab.h"

namespace modern
{
    struct Allocation
    {
        VkBuffer buffer = VK_NULL_HANDLE;
        VkDeviceMemory memory = VK_NULL_HANDLE;
        VkDeviceAddress address = 0;
        VkDeviceSize size = 0;
        void* cpu = nullptr;
    };

    // VkBufferUsageFlags2 lets these lessons use flags outside the original API.
    class DeviceMemory : public Lab
    {
    protected:
        using Lab::Lab;

        Allocation AllocateBuffer(VkDeviceSize size, VkBufferUsageFlags2 usage, bool host = false,
            uint32 allowed = ~0u, VkMemoryAllocateFlags extra = 0, const void* allocationNext = nullptr)
        {
            Allocation b;
            b.size = size;
            VkBufferUsageFlags2CreateInfo flags{VK_STRUCTURE_TYPE_BUFFER_USAGE_FLAGS_2_CREATE_INFO};
            flags.usage = usage | VK_BUFFER_USAGE_2_SHADER_DEVICE_ADDRESS_BIT;
            VkBufferCreateInfo create{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO, &flags};
            create.size = size;
            MODERN_CHECK(vkCreateBuffer(m_Device, &create, nullptr, &b.buffer));
            VkMemoryRequirements req;
            vkGetBufferMemoryRequirements(m_Device, b.buffer, &req);
            VkMemoryAllocateFlagsInfo opts{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO, allocationNext};
            opts.flags = extra | VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT;
            VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, &opts};
            alloc.allocationSize = req.size;
            const auto memory = host ? (VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT)
                                     : VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
            try
            {
                MODERN_CHECK(m_VulkanDevice->GetMemoryManager().GetMemoryTypeFromProperties(
                    req.memoryTypeBits & allowed, memory, &alloc.memoryTypeIndex));
                MODERN_CHECK(vkAllocateMemory(m_Device, &alloc, nullptr, &b.memory));
                MODERN_CHECK(vkBindBufferMemory(m_Device, b.buffer, b.memory, 0));
                if (host)
                {
                    MODERN_CHECK(vkMapMemory(m_Device, b.memory, 0, size, 0, &b.cpu));
                }
            }
            catch (...)
            {
                vkDestroyBuffer(m_Device, b.buffer, nullptr);
                if (b.memory)
                {
                    vkFreeMemory(m_Device, b.memory, nullptr);
                }
                throw;
            }
            Defer(
                [this, b]()
                {
                    if (b.cpu)
                    {
                        vkUnmapMemory(m_Device, b.memory);
                    }
                    vkDestroyBuffer(m_Device, b.buffer, nullptr);
                    vkFreeMemory(m_Device, b.memory, nullptr);
                });
            VkBufferDeviceAddressInfo address{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
            address.buffer = b.buffer;
            b.address = MODERN_DEVICE(vkGetBufferDeviceAddress)(m_Device, &address);
            if (!b.address)
            {
                throw std::runtime_error("No address for buffer");
            }
            return b;
        }
    };
}
