#include "../common/modern/Lab.h"

using namespace modern;

class NestedCommands final : public Lab
{
public:
    explicit NestedCommands(const std::vector<std::string>& args)
        : Lab(args, "112  /  Nested Commands", "Nested command buffers / maintenance7 + 10",
              "Inline\0Secondary\0Nested\0", 3)
    {
        Extension("VK_EXT_nested_command_buffer");
        profile.Attach(nest);
        profile.Need(nest.nestedCommandBuffer, "nestedCommandBuffer");
        profile.Need(nest.nestedCommandBufferRendering, "nestedCommandBufferRendering");
        Extension("VK_KHR_maintenance7");
        profile.Attach(m7);
        profile.Need(m7.maintenance7, "maintenance7");
        Extension("VK_KHR_maintenance10");
        profile.Attach(m10);
        profile.Need(m10.maintenance10, "maintenance10");
    }

    VkPhysicalDeviceNestedCommandBufferFeaturesEXT nest{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_NESTED_COMMAND_BUFFER_FEATURES_EXT};
    VkPhysicalDeviceMaintenance7FeaturesKHR m7{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_7_FEATURES_KHR};
    VkPhysicalDeviceMaintenance10FeaturesKHR m10{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_10_FEATURES_KHR};

    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkCommandBuffer layers[2];

    void Build() override
    {
        layout = Layout();
        pipeline = Graphics(layout, "73_DynamicRendering/Screen.vert", "112_NestedCommands/Paint.frag");
        VkCommandBufferAllocateInfo info{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        info.commandPool = m_CommandPool;
        info.level = VK_COMMAND_BUFFER_LEVEL_SECONDARY;
        info.commandBufferCount = 2;
        MODERN_CHECK(vkAllocateCommandBuffers(m_Device, &info, layers));
        Defer([this]() { vkFreeCommandBuffers(m_Device, m_CommandPool, 2, layers); });
    }

    void Fill(VkCommandBuffer cmd, int i)
    {
        const uint32 width = extent.width / 3;
        Viewport(cmd, i*width, 0, i==2 ? extent.width-2*width : width, extent.height);
        auto p = Params();
        p.data[0] = float(i);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDraw(cmd, 3, 1, 0, 0);
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo color{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        color.imageView = canvas->imageView;
        color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.clearValue.color = {{.01f,.023f,.055f,1.f}};
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo pass{VK_STRUCTURE_TYPE_RENDERING_INFO};
        pass.renderArea.extent = extent;
        pass.layerCount = pass.colorAttachmentCount = 1;
        pass.pColorAttachments = &color;
        pass.flags = VK_RENDERING_CONTENTS_INLINE_BIT_KHR | VK_RENDERING_CONTENTS_SECONDARY_COMMAND_BUFFERS_BIT;
        const VkFormat format = VK_FORMAT_R8G8B8A8_UNORM;
        VkCommandBufferInheritanceRenderingInfo pipelineInfo{VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_RENDERING_INFO};
        pipelineInfo.flags = VK_RENDERING_CONTENTS_INLINE_BIT_KHR;
        pipelineInfo.colorAttachmentCount = 1;
        pipelineInfo.pColorAttachmentFormats = &format;
        pipelineInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        VkCommandBufferInheritanceInfo inherit{VK_STRUCTURE_TYPE_COMMAND_BUFFER_INHERITANCE_INFO, &pipelineInfo};
        VkCommandBufferBeginInfo start{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        start.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT | VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT;
        start.pInheritanceInfo = &inherit;
        // Record children first, so each parent references an executable buffer.
        for (int i=mode-1; i>=0; --i) {
            MODERN_CHECK(vkBeginCommandBuffer(layers[i], &start));
            Fill(layers[i], i+1);
            if (i==0 && mode==2) vkCmdExecuteCommands(layers[0], 1, &layers[1]);
            MODERN_CHECK(vkEndCommandBuffer(layers[i]));
        }
        beginRendering(cmd,&pass);
        Fill(cmd, 0);
        if (mode>0) vkCmdExecuteCommands(cmd, 1, &layers[0]);
        VkRenderingEndInfoKHR end{VK_STRUCTURE_TYPE_RENDERING_END_INFO_KHR};
        MODERN_DEVICE(vkCmdEndRendering2KHR)(cmd, &end);
        stats = std::to_string(mode+1)+" command buffers";
    }
};

MODERN_DEMO(NestedCommands)
