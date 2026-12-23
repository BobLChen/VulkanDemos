#include "../common/modern/Lab.h"

using namespace modern;

// 从设备属性计算合法的起始字节偏移。缓冲视图把这段字节解释为纹素，片元着色器按整数索引读取。
class TexelAlignmentDemo final : public Lab
{
public:
    explicit TexelAlignmentDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "103  /  Texel Alignment", "texelBufferAlignment / non-semantic debug info",
              "Lookup\0Scanlines\0Contour\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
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
        supported.pNext = &supportedVulkan13;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        return nullptr;
    }

    virtual void Build() override
    {
        const auto p =
            Properties<VkPhysicalDeviceVulkan13Properties>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_PROPERTIES);
        const VkDeviceSize offset = p.uniformTexelBufferOffsetSingleTexelAlignment
                                        ? 4
                                        : std::max<VkDeviceSize>(4, p.uniformTexelBufferOffsetAlignmentBytes);
        std::vector<uint8> bytes(offset + 1024);
        for (int i = 0; i < 256; ++i)
        {
            auto* rgba = bytes.data() + offset + i * 4;
            rgba[0] = uint8(i);
            rgba[1] = uint8(255 - std::abs(i - 128) * 1.9f);
            rgba[2] = uint8(255 - i);
            rgba[3] = 255;
        }
        auto* palettes = NewBuffer(bytes.size(), VK_BUFFER_USAGE_UNIFORM_TEXEL_BUFFER_BIT, bytes.data());
        VkBufferViewCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_VIEW_CREATE_INFO};
        info.buffer = palettes->buffer;
        info.format = VK_FORMAT_R8G8B8A8_UNORM;
        info.offset = offset;
        info.range = 1024;
        VkBufferView view;
        MODERN_CHECK(vkCreateBufferView(m_Device, &info, nullptr, &view));
        Defer(
            [this, view]()
            {
                vkDestroyBufferView(m_Device, view, nullptr);
            });
        auto binding =
            SetLayout({{0, VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
        m_Table = Allocate(binding, {{VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER, 1}});
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet = m_Table;
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_TEXEL_BUFFER;
        write.pTexelBufferView = &view;
        vkUpdateDescriptorSets(m_Device, 1, &write, 0, nullptr);
        m_Layout = Layout({binding});

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("103_TexelAlignment/Curve.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
        m_Stats = std::to_string(offset) + " byte offset / 256 texels";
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

private:
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<TexelAlignmentDemo>(cmdLine);
}
