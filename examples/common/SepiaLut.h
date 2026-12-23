#pragma once

#include "Demo/DVKCommon.h"
#include <vector>

namespace demo
{
    inline vk_demo::DVKTexture* CreateSepiaLut(
        std::shared_ptr<VulkanDevice> device, vk_demo::DVKCommandBuffer* cmdBuffer)
    {
        constexpr int32 size = 256;
        std::vector<uint8> pixels(size * size * size * 4);
        auto channel = [](float value) {
            return static_cast<uint8>(MMath::Min(value + 0.5f, 255.0f));
        };

        // Evaluate each row of the sepia matrix against the same input color.
        size_t offset = 0;
        for (int32 z = 0; z < size; ++z)
        {
            const float b = static_cast<float>(z);
            for (int32 y = 0; y < size; ++y)
            {
                const float g = static_cast<float>(y);
                for (int32 x = 0; x < size; ++x)
                {
                    const float r = static_cast<float>(x);
                    pixels[offset++] = channel(0.393f * r + 0.769f * g + 0.189f * b);
                    pixels[offset++] = channel(0.349f * r + 0.686f * g + 0.168f * b);
                    pixels[offset++] = channel(0.272f * r + 0.534f * g + 0.131f * b);
                    pixels[offset++] = 255;
                }
            }
        }

        return vk_demo::DVKTexture::Create3D(
            VK_FORMAT_R8G8B8A8_UNORM, pixels.data(), size * size * size * 4,
            size, size, size, device, cmdBuffer
        );
    }
}
