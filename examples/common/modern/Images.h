#pragma once

#include "Lab.h"

namespace modern
{
    // Image types that the original 2D texture helper does not represent.
    class Images : public Lab
    {
    protected:
        using Lab::Lab;

        VkImage CreateImage(const VkImageCreateInfo& info, VkMemoryAllocateFlags flags = 0)
        {
            VkImage image;
            MODERN_CHECK(vkCreateImage(m_Device, &info, nullptr, &image));
            VkMemoryRequirements req;
            vkGetImageMemoryRequirements(m_Device, image, &req);
            VkMemoryAllocateFlagsInfo options{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_FLAGS_INFO};
            options.flags = flags;
            VkMemoryAllocateInfo memory{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO, flags ? &options : nullptr};
            memory.allocationSize = req.size;
            VkDeviceMemory data = VK_NULL_HANDLE;
            try
            {
                MODERN_CHECK(m_VulkanDevice->GetMemoryManager().GetMemoryTypeFromProperties(req.memoryTypeBits,
                    VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, &memory.memoryTypeIndex));
                MODERN_CHECK(vkAllocateMemory(m_Device, &memory, nullptr, &data));
                MODERN_CHECK(vkBindImageMemory(m_Device, image, data, 0));
            }
            catch (...)
            {
                vkDestroyImage(m_Device, image, nullptr);
                if (data)
                {
                    vkFreeMemory(m_Device, data, nullptr);
                }
                throw;
            }
            Defer(
                [this, image, data]()
                {
                    vkDestroyImage(m_Device, image, nullptr);
                    vkFreeMemory(m_Device, data, nullptr);
                });
            return image;
        }

        VkImageView View(VkImage image, VkFormat format, VkImageViewType type, const void* next = nullptr,
            uint32 mips = 1, uint32 layers = 1, uint32 baseLayer = 0)
        {
            VkImageViewCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO, next};
            info.image = image;
            info.format = format;
            info.viewType = type;
            info.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, mips, baseLayer, layers};
            VkImageView view;
            MODERN_CHECK(vkCreateImageView(m_Device, &info, nullptr, &view));
            Defer(
                [this, view]()
                {
                    vkDestroyImageView(m_Device, view, nullptr);
                });
            return view;
        }

        VkSampler Sampler(const VkSamplerCreateInfo& info)
        {
            VkSampler sampler;
            MODERN_CHECK(vkCreateSampler(m_Device, &info, nullptr, &sampler));
            Defer(
                [this, sampler]()
                {
                    vkDestroySampler(m_Device, sampler, nullptr);
                });
            return sampler;
        }

        void WriteView(VkDescriptorSet set, uint32 binding, VkImageView view, VkSampler sampler = VK_NULL_HANDLE,
            VkImageLayout layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            VkDescriptorType type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER)
        {
            VkDescriptorImageInfo info{sampler, view, layout};
            VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
            write.dstSet = set;
            write.dstBinding = binding;
            write.descriptorCount = 1;
            write.descriptorType = type;
            write.pImageInfo = &info;
            vkUpdateDescriptorSets(m_Device, 1, &write, 0, nullptr);
        }
    };
}
