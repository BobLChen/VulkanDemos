#include "../common/modern/Lab.h"

using namespace modern;

class HostImageCopy final : public Lab
{
public:
    explicit HostImageCopy(const std::vector<std::string>& args)
        : Lab(args, "86  /  Host Image Copy", "Vulkan 1.4 / hostImageCopy + mapMemory2",
              "Atlas\0Kaleidoscope\0Magnify\0", 3)
    {
        profile.Core14();
        profile.Need(profile.v14.hostImageCopy, "hostImageCopy");
        profile.Need(profile.v14.maintenance5, "maintenance5");
    }


    VkPipeline pipeline;
    VkPipelineLayout layout;
    VkDescriptorSet table;
    bool exact = false;

    void Build() override
    {
        constexpr uint32 n = 256;
        auto features = VkFormatProperties3{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3};
        VkFormatProperties2 format{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2, &features};
        MODERN_INSTANCE(vkGetPhysicalDeviceFormatProperties2)(gpu, VK_FORMAT_R8G8B8A8_UNORM, &format);
        if (!(features.optimalTilingFeatures & VK_FORMAT_FEATURE_2_HOST_IMAGE_TRANSFER_BIT))
            throw std::runtime_error("RGBA8 host transfer not supported");

        Texture* image = NewImage(VK_FORMAT_R8G8B8A8_UNORM,
            VK_IMAGE_USAGE_HOST_TRANSFER_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, {n,n});
        VkHostImageLayoutTransitionInfo transition{VK_STRUCTURE_TYPE_HOST_IMAGE_LAYOUT_TRANSITION_INFO};
        transition.image = image->image;
        transition.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
        transition.newLayout = VK_IMAGE_LAYOUT_GENERAL;
        MODERN_CHECK(MODERN_DEVICE(vkTransitionImageLayout)(m_Device, 1, &transition));
        std::vector<uint32> src(n*n), dst(n*n);
        for (uint32 y = 0; y < n; ++y) for (uint32 x = 0; x < n; ++x) {
            uint32 red = (x ^ y), green = (x + y) / 2, blue = 255 - (red / 2);
            src[y*n+x] = 0xff000000u | blue << 16 | green << 8 | red;
        }
        VkMemoryToImageCopy upload{VK_STRUCTURE_TYPE_MEMORY_TO_IMAGE_COPY};
        upload.pHostPointer = src.data();
        upload.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT,0,0,1};
        upload.imageExtent = {n,n,1};
        VkCopyMemoryToImageInfo write{VK_STRUCTURE_TYPE_COPY_MEMORY_TO_IMAGE_INFO};
        write.dstImage = image->image;
        write.dstImageLayout = VK_IMAGE_LAYOUT_GENERAL;
        write.regionCount = 1;
        write.pRegions = &upload;
        MODERN_CHECK(MODERN_DEVICE(vkCopyMemoryToImage)(m_Device, &write));
        VkImageToMemoryCopy read{VK_STRUCTURE_TYPE_IMAGE_TO_MEMORY_COPY};
        read.pHostPointer = dst.data();
        read.imageSubresource = upload.imageSubresource;
        read.imageExtent = upload.imageExtent;
        VkCopyImageToMemoryInfo download{VK_STRUCTURE_TYPE_COPY_IMAGE_TO_MEMORY_INFO};
        download.srcImage = image->image;
        download.srcImageLayout = VK_IMAGE_LAYOUT_GENERAL;
        download.regionCount = 1;
        download.pRegions = &read;
        MODERN_CHECK(MODERN_DEVICE(vkCopyImageToMemory)(m_Device, &download));
        exact = src == dst;
        transition.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
        transition.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        MODERN_CHECK(MODERN_DEVICE(vkTransitionImageLayout)(m_Device, 1, &transition));

        VkImageSubresource2 sub{VK_STRUCTURE_TYPE_IMAGE_SUBRESOURCE_2};
        sub.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        VkSubresourceHostMemcpySize bytes{VK_STRUCTURE_TYPE_SUBRESOURCE_HOST_MEMCPY_SIZE};
        VkSubresourceLayout2 layoutInfo{VK_STRUCTURE_TYPE_SUBRESOURCE_LAYOUT_2, &bytes};
        MODERN_DEVICE(vkGetImageSubresourceLayout2)(m_Device, image->image, &sub, &layoutInfo);
        auto* gains = NewBuffer(16, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
        VkMemoryMapInfo map{VK_STRUCTURE_TYPE_MEMORY_MAP_INFO};
        map.memory = gains->memory;
        map.size = 16;
        void* address = nullptr;
        MODERN_CHECK(MODERN_DEVICE(vkMapMemory2)(m_Device, &map, &address));
        float tint[4] = {.95f, 1.f, .91f, 1.f};
        std::memcpy(address, tint, sizeof(tint));
        VkMemoryUnmapInfo unmap{VK_STRUCTURE_TYPE_MEMORY_UNMAP_INFO};
        unmap.memory = gains->memory;
        MODERN_CHECK(MODERN_DEVICE(vkUnmapMemory2)(m_Device, &unmap));
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
                              {1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
        table = Allocate(set, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1},{VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,1}});
        WriteImage(table, 0, image, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        WriteBuffer(table, 1, gains, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
        layout = Layout({set});
        pipeline = Graphics(layout, "73_DynamicRendering/Screen.vert", "86_HostImageCopy/Host.frag");
        stats = std::string(exact ? "Exact round trip" : "Mismatch") + " / " + std::to_string(bytes.size) + " bytes";
    }

    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        Draw(cmd, pipeline, layout, 3, 1, table);
        End(cmd);
    }
    bool CheckResult() override { return exact; }
};

MODERN_DEMO(HostImageCopy)
