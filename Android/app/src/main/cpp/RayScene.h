#pragma once

#include "Demo/DVKCommon.h"
#include <memory>
#include <vector>

namespace android_demo
{
    struct RayScene
    {
        static constexpr unsigned MaxTextures = 8;
        using Buffer = std::unique_ptr<vk_demo::DVKBuffer>;
        using Texture = std::unique_ptr<vk_demo::DVKTexture>;

        Buffer vertices, indices, materials;
        std::vector<Texture> textures;
        struct Structure
        {
            Buffer storage;
            VkAccelerationStructureKHR handle = VK_NULL_HANDLE;
        };
        Structure bottom, top;
        PFN_vkDestroyAccelerationStructureKHR destroy = nullptr;

        bool Load(vk_demo::DVKCommandBuffer& command, int sample);
        void Release();
    };
}
