#include "../common/modern/Lab.h"

using namespace modern;

// 先检查目标格式的主机传输能力，再沿内存到图像、图像到内存的路径核对字节，最后采样。
class HostImageCopyDemo final : public Lab
{
public:
    explicit HostImageCopyDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "86  /  Host Image Copy", "Vulkan 1.4 / hostImageCopy + mapMemory2",
              "Atlas\0Kaleidoscope\0Magnify\0", 3)
    {
        apiVersion = VK_API_VERSION_1_4;
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan13Features supportedVulkan13 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceVulkan14Features supportedVulkan14 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedVulkan14;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan14.hostImageCopy)
        {
            return "hostImageCopy";
        }
        if (!supportedVulkan14.maintenance5)
        {
            return "maintenance5";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan14.hostImageCopy = VK_TRUE;
        m_Vulkan14.maintenance5 = VK_TRUE;
        return nullptr;
    }

    virtual void Build() override
    {
        constexpr uint32 n = 256;
        auto features = VkFormatProperties3{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_3};
        VkFormatProperties2 format{VK_STRUCTURE_TYPE_FORMAT_PROPERTIES_2, &features};
        MODERN_INSTANCE(vkGetPhysicalDeviceFormatProperties2)(m_Gpu, VK_FORMAT_R8G8B8A8_UNORM, &format);
        if (!(features.optimalTilingFeatures & VK_FORMAT_FEATURE_2_HOST_IMAGE_TRANSFER_BIT))
        {
            throw std::runtime_error("RGBA8 host transfer not supported");
        }

        Texture* image = NewImage(VK_FORMAT_R8G8B8A8_UNORM,
            VK_IMAGE_USAGE_HOST_TRANSFER_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, {n, n});
        VkHostImageLayoutTransitionInfo transition{VK_STRUCTURE_TYPE_HOST_IMAGE_LAYOUT_TRANSITION_INFO};
        transition.image = image->image;
        transition.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        transition.newLayout = VK_IMAGE_LAYOUT_GENERAL;
        MODERN_CHECK(MODERN_DEVICE(vkTransitionImageLayout)(m_Device, 1, &transition));
        std::vector<uint32> src(n * n), dst(n * n);
        for (uint32 y = 0; y < n; ++y)
        {
            for (uint32 x = 0; x < n; ++x)
            {
                uint32 red = (x ^ y), green = (x + y) / 2, blue = 255 - (red / 2);
                src[y * n + x] = 0xff000000u | blue << 16 | green << 8 | red;
            }
        }
        VkMemoryToImageCopy upload{VK_STRUCTURE_TYPE_MEMORY_TO_IMAGE_COPY};
        upload.pHostPointer = src.data();
        upload.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        upload.imageExtent = {n, n, 1};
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
        m_Exact = src == dst;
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
        auto set =
            SetLayout({{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
                {1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
        m_Table =
            Allocate(set, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1}, {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1}});
        WriteImage(m_Table, 0, image, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        WriteBuffer(m_Table, 1, gains, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER);
        m_Layout = Layout({set});

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("86_HostImageCopy/Host.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
        m_Stats =
            std::string(m_Exact ? "Exact round trip" : "Mismatch") + " / " + std::to_string(bytes.size) + " bytes";
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo colorTarget = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        colorTarget.imageView = m_Canvas->imageView;
        colorTarget.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorTarget.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorTarget.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorTarget.clearValue.color = {{0.013f, 0.024f, 0.053f, 1.0f}};

        VkRenderingInfo rendering = {VK_STRUCTURE_TYPE_RENDERING_INFO};
        rendering.renderArea.extent = m_Extent;
        rendering.layerCount = 1;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachments = &colorTarget;
        vkCmdBeginRendering(cmd, &rendering);
        Viewport(cmd);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
    }

    virtual bool CheckResult() override
    {
        return m_Exact;
    }

private:
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    bool                            m_Exact = false;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<HostImageCopyDemo>(cmdLine);
}
