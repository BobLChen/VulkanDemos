#include "FrameCapture.h"
#include "DVKBuffer.h"
#include "DVKCommand.h"
#include "Loader/ImageLoader.h"
#include <cstdio>

namespace vk_demo
{
    static std::string pendingCapture;

    void FrameCapture::Request(const std::string& filename)
    {
        pendingCapture = filename;
    }

    FrameCapture::~FrameCapture() = default;

    FrameCapture::FrameCapture(VkSubmitInfo& submit, VkCommandPool pool, uint32 imageIndex)
    {
        if (pendingCapture.empty()) {
            return;
        }

        auto rhi = Engine::Get()->GetVulkanRHI();
        auto swap = rhi->GetSwapChain();
        const VkFormat format = swap->GetColorFormat();
        m_BGRA = format == VK_FORMAT_B8G8R8A8_UNORM || format == VK_FORMAT_B8G8R8A8_SRGB;
        if (submit.commandBufferCount != 1 || !(swap->GetInfo().imageUsage & VK_IMAGE_USAGE_TRANSFER_SRC_BIT) ||
            (!m_BGRA && format != VK_FORMAT_R8G8B8A8_UNORM && format != VK_FORMAT_R8G8B8A8_SRGB)) {
            std::fprintf(stderr, "[Demo] unsupported swapchain capture format or usage\n");
            return;
        }
        m_Width = swap->GetWidth();
        m_Height = swap->GetHeight();
        const VkDeviceSize bytes = VkDeviceSize(m_Width) * m_Height * 4;
        m_Pixels.reset(DVKBuffer::CreateBuffer(rhi->GetDevice(), VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, bytes));
        m_Copy.reset(DVKCommandBuffer::Create(rhi->GetDevice(), pool));
        m_Copy->Begin();

        VkImageMemoryBarrier barrier = {};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        barrier.oldLayout = VulkanSwapChain::RenderLayout;
        barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = rhi->GetBackbufferImages()[imageIndex];
        barrier.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        vkCmdPipelineBarrier(m_Copy->cmdBuffer, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);

        VkBufferImageCopy region = {};
        region.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
        region.imageExtent = { uint32(m_Width), uint32(m_Height), 1 };
        vkCmdCopyImageToBuffer(m_Copy->cmdBuffer, barrier.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
            m_Pixels->buffer, 1, &region);

        barrier.srcAccessMask = VK_ACCESS_TRANSFER_READ_BIT;
        barrier.dstAccessMask = 0;
        barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        barrier.newLayout = VulkanSwapChain::RenderLayout;
        VkMemoryBarrier readback = {};
        readback.sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER;
        readback.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        readback.dstAccessMask = VK_ACCESS_HOST_READ_BIT;
        vkCmdPipelineBarrier(m_Copy->cmdBuffer, VK_PIPELINE_STAGE_TRANSFER_BIT,
            VK_PIPELINE_STAGE_HOST_BIT | VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 1, &readback, 0, nullptr, 1, &barrier);
        m_Copy->End();

        m_Commands[0] = submit.pCommandBuffers[0];
        m_Commands[1] = m_Copy->cmdBuffer;
        submit.pCommandBuffers = m_Commands;
        submit.commandBufferCount = 2;
    }

    void FrameCapture::Write()
    {
        if (!m_Pixels || m_Pixels->Map() != VK_SUCCESS) {
            return;
        }
        // The submit fence has completed. Ignore swapchain alpha, which is undefined for opaque surfaces.
        const uint8* pixels = static_cast<const uint8*>(m_Pixels->mapped);
        std::vector<uint8> rgb(size_t(m_Width) * m_Height * 3);
        bool varied = false;
        for (size_t i = 0; i < rgb.size() / 3; ++i)
        {
            rgb[i * 3]     = pixels[i * 4 + (m_BGRA ? 2 : 0)];
            rgb[i * 3 + 1] = pixels[i * 4 + 1];
            rgb[i * 3 + 2] = pixels[i * 4 + (m_BGRA ? 0 : 2)];
            varied |= rgb[i * 3] != rgb[0] || rgb[i * 3 + 1] != rgb[1] || rgb[i * 3 + 2] != rgb[2];
        }
        m_Pixels->UnMap();
        if (stbi_write_png(pendingCapture.c_str(), m_Width, m_Height, 3, rgb.data(), m_Width * 3)) {
#if PLATFORM_ANDROID
            android_demo::Log(ANDROID_LOG_INFO, "capture=%dx%d varied=%d", m_Width, m_Height, int(varied));
#else
            std::fprintf(stderr, "[Demo] capture=%dx%d varied=%d\n", m_Width, m_Height, int(varied));
#endif
        }
        pendingCapture.clear();
    }
}
