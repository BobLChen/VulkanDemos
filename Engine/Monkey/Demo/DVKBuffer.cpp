#include "Vulkan/VulkanCommon.h"

#include "DVKBuffer.h"
#include "DVKUtils.h"

namespace vk_demo
{
    DVKBuffer* DVKBuffer::CreateBuffer(std::shared_ptr<VulkanDevice> vulkanDevice, VkBufferUsageFlags usageFlags, VkMemoryPropertyFlags memoryPropertyFlags, VkDeviceSize size, void *data)
    {
        DVKBuffer* dvkBuffer = new DVKBuffer();
        dvkBuffer->device = vulkanDevice->GetInstanceHandle();

        VkDevice vkDevice = vulkanDevice->GetInstanceHandle();

        uint32 memoryTypeIndex = 0;
        VkMemoryRequirements memReqs = {};
        VkMemoryAllocateInfo memAlloc;
        ZeroVulkanStruct(memAlloc, VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO);

        VkBufferCreateInfo bufferCreateInfo;
        ZeroVulkanStruct(bufferCreateInfo, VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO);
        bufferCreateInfo.usage = usageFlags;
        bufferCreateInfo.size  = size;
        VERIFYVULKANRESULT(vkCreateBuffer(vkDevice, &bufferCreateInfo, nullptr, &(dvkBuffer->buffer)));

        vkGetBufferMemoryRequirements(vkDevice, dvkBuffer->buffer, &memReqs);
        vulkanDevice->GetMemoryManager().GetMemoryTypeFromProperties(memReqs.memoryTypeBits, memoryPropertyFlags, &memoryTypeIndex);
        memAlloc.allocationSize  = memReqs.size;
        memAlloc.memoryTypeIndex = memoryTypeIndex;
#if defined(VK_KHR_buffer_device_address)
        VkMemoryAllocateFlagsInfo flags = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO };
        if (usageFlags & VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT_KHR) {
            flags.flags = VK_MEMORY_ALLOCATE_DEVICE_ADDRESS_BIT_KHR;
            memAlloc.pNext = &flags;
        }
#endif

        VERIFYVULKANRESULT(vkAllocateMemory(vkDevice, &memAlloc, nullptr, &dvkBuffer->memory));

        dvkBuffer->size       = size;
        dvkBuffer->alignment  = memReqs.alignment;
        dvkBuffer->usageFlags = usageFlags;
        dvkBuffer->memoryPropertyFlags = memoryPropertyFlags;

        if (data != nullptr)
        {
            VERIFYVULKANRESULT(dvkBuffer->Map());
            memcpy(dvkBuffer->mapped, data, size);
            if ((memoryPropertyFlags & VK_MEMORY_PROPERTY_HOST_COHERENT_BIT) == 0)
            {
                dvkBuffer->Flush();
            }
            dvkBuffer->UnMap();
        }

        dvkBuffer->SetupDescriptor();
        VERIFYVULKANRESULT(dvkBuffer->Bind());

        return dvkBuffer;
    }

    VkResult DVKBuffer::Map(VkDeviceSize size, VkDeviceSize offset)
    {
        if (mapped)
        {
            return VK_SUCCESS;
        }
        if (offset >= this->size || (size != VK_WHOLE_SIZE && size > this->size - offset)) {
            return VK_ERROR_MEMORY_MAP_FAILED;
        }
        const VkResult result = vkMapMemory(device, memory, offset, size, 0, &mapped);
        mappedSize = result == VK_SUCCESS ? (size == VK_WHOLE_SIZE ? this->size - offset : size) : 0;
        return result;
    }

    void DVKBuffer::UnMap()
    {
        if (!mapped)
        {
            return;
        }
        vkUnmapMemory(device, memory);
        mapped = nullptr;
        mappedSize = 0;
    }

    VkResult DVKBuffer::Bind(VkDeviceSize offset)
    {
        return vkBindBufferMemory(device, buffer, memory, offset);
    }

    void DVKBuffer::SetupDescriptor(VkDeviceSize size, VkDeviceSize offset)
    {
        descriptor.offset = offset;
        descriptor.buffer = buffer;
        descriptor.range  = size;
    }

    void DVKBuffer::CopyFrom(const void* data, VkDeviceSize size)
    {
        if (!mapped || !data || size > mappedSize)
        {
            MLOGE("Invalid mapped buffer copy");
            return;
        }
        memcpy(mapped, data, static_cast<size_t>(size));
    }

    VkResult DVKBuffer::Flush(VkDeviceSize size, VkDeviceSize offset)
    {
        VkMappedMemoryRange mappedRange = {};
        mappedRange.sType  = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
        mappedRange.memory = memory;
        mappedRange.offset = offset;
        mappedRange.size   = size;
        return vkFlushMappedMemoryRanges(device, 1, &mappedRange);
    }

    VkResult DVKBuffer::Invalidate(VkDeviceSize size, VkDeviceSize offset)
    {
        VkMappedMemoryRange mappedRange = {};
        mappedRange.sType  = VK_STRUCTURE_TYPE_MAPPED_MEMORY_RANGE;
        mappedRange.memory = memory;
        mappedRange.offset = offset;
        mappedRange.size   = size;
        return vkInvalidateMappedMemoryRanges(device, 1, &mappedRange);
    }

}
