#pragma once

#include "Vulkan/VulkanCommon.h"
#include <memory>
#include <string>

namespace vk_demo
{
    class DVKBuffer;
    class DVKCommandBuffer;

    // Optional readback in the same submit, before the presentation semaphore is signaled.
    class FrameCapture
    {
    public:
        static void Request(const std::string& filename);
        FrameCapture(VkSubmitInfo& submit, VkCommandPool pool, uint32 imageIndex);
        ~FrameCapture();
        void Write();

    private:
        std::unique_ptr<DVKBuffer> m_Pixels;
        std::unique_ptr<DVKCommandBuffer> m_Copy;
        VkCommandBuffer m_Commands[2];
        int32 m_Width = 0;
        int32 m_Height = 0;
        bool m_BGRA = false;
    };
}
