#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

// 给立方体六个面写入不同颜色。保持方向和层级一致，只改变采样器跨面过滤的行为。
class CubeSeamsDemo final : public Images
{
public:
    explicit CubeSeamsDemo(const std::vector<std::string>& cmdLine)
        : Images(cmdLine, "132  /  Cube Seams", "EXT_non_seamless_cube_map / NVX_image_view_handle",
              "Seamless\0Clamp faces\0Difference\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_non_seamless_cube_map");
        deviceExtensions.push_back("VK_NVX_image_view_handle");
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
        VkPhysicalDeviceNonSeamlessCubeMapFeaturesEXT supportedCube = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_NON_SEAMLESS_CUBE_MAP_FEATURES_EXT};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedCube;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedCube.nonSeamlessCubeMap)
        {
            return "nonSeamlessCubeMap";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Cube.nonSeamlessCubeMap = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Cube;
        m_Cube.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
        info.flags = VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT;
        info.imageType = VK_IMAGE_TYPE_2D;
        info.format = VK_FORMAT_R8G8B8A8_UNORM;
        info.extent = {4, 4, 1};
        info.mipLevels = 1;
        info.arrayLayers = 6;
        info.samples = VK_SAMPLE_COUNT_1_BIT;
        info.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
        m_Image = CreateImage(info);
        auto view = View(m_Image, info.format, VK_IMAGE_VIEW_TYPE_CUBE, nullptr, 1, 6);
        auto table = SetLayout({{0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT},
            {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT}});
        m_Set = Allocate(table, {{VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 2}});
        VkSamplerCreateInfo sampling{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        sampling.magFilter = sampling.minFilter = VK_FILTER_LINEAR;
        sampling.addressModeU = sampling.addressModeV = sampling.addressModeW =
            VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        uint32 handles[2]{};
        for (uint32 i = 0; i < 2; ++i)
        {
            if (i)
            {
                sampling.flags = VK_SAMPLER_CREATE_NON_SEAMLESS_CUBE_MAP_BIT_EXT;
            }
            auto sampler = Sampler(sampling);
            WriteView(m_Set, i, view, sampler);
            VkImageViewHandleInfoNVX query{VK_STRUCTURE_TYPE_IMAGE_VIEW_HANDLE_INFO_NVX};
            query.imageView = view;
            query.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            query.sampler = sampler;
            handles[i] = MODERN_DEVICE(vkGetImageViewHandleNVX)(m_Device, &query);
        }
        m_Stats = handles[0] == handles[1] ? "NVX handles shared" : "Two NVX handles";
        m_Layout = Layout({table});

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("132_CubeSeams/Cube.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        if (!m_Frame)
        {
            VkImageMemoryBarrier2 change{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
            change.srcQueueFamilyIndex = change.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            change.dstStageMask = VK_PIPELINE_STAGE_2_CLEAR_BIT;
            change.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
            change.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
            change.image = m_Image;
            change.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 6};
            VkDependencyInfo dep{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
            dep.imageMemoryBarrierCount = 1;
            dep.pImageMemoryBarriers = &change;
            vkCmdPipelineBarrier2(cmd, &dep);
            const VkClearColorValue inks[] = {{{1, .32f, .12f, 1}}, {{.23f, .30f, .94f, 1}}, {{.12f, .88f, .6f, 1}},
                {{.84f, .2f, .56f, 1}}, {{.08f, .68f, 1, 1}}, {{1, .76f, .2f, 1}}};
            for (uint32 i = 0; i < 6; ++i)
            {
                VkImageSubresourceRange face{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, i, 1};
                vkCmdClearColorImage(cmd, m_Image, change.newLayout, &inks[i], 1, &face);
            }
            change.srcStageMask = change.dstStageMask;
            change.srcAccessMask = change.dstAccessMask;
            change.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
            change.dstAccessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT;
            change.oldLayout = change.newLayout;
            change.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            vkCmdPipelineBarrier2(cmd, &dep);
        }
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
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Layout, 0, 1, &m_Set, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
    }

private:
    VkPhysicalDeviceNonSeamlessCubeMapFeaturesEXT m_Cube{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_NON_SEAMLESS_CUBE_MAP_FEATURES_EXT};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkImage                         m_Image = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Set = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<CubeSeamsDemo>(cmdLine);
}
