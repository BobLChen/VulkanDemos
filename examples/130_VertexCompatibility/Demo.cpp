#include "../common/modern/Lab.h"
#include <cstring>

using namespace modern;

// 比较两种顶点字节排列。绑定索引缓冲后设置重启值，再看着色器如何使用缺失的属性分量。
class VertexCompatibilityDemo final : public Lab
{
public:
    explicit VertexCompatibilityDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "130  /  Vertex Compatibility", "Legacy vertex attributes / restart / robustness",
              "Packed floats\0Missing tint\0Aligned\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_vertex_input_dynamic_state");
        deviceExtensions.push_back("VK_EXT_legacy_vertex_attributes");
        deviceExtensions.push_back("VK_EXT_primitive_restart_index");
        deviceExtensions.push_back("VK_EXT_vertex_attribute_robustness");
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
        VkPhysicalDeviceVertexInputDynamicStateFeaturesEXT supportedInput = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_INPUT_DYNAMIC_STATE_FEATURES_EXT};
        VkPhysicalDeviceLegacyVertexAttributesFeaturesEXT supportedLegacy = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LEGACY_VERTEX_ATTRIBUTES_FEATURES_EXT};
        VkPhysicalDevicePrimitiveRestartIndexFeaturesEXT supportedRestart = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVE_RESTART_INDEX_FEATURES_EXT};
        VkPhysicalDeviceVertexAttributeRobustnessFeaturesEXT supportedRobust = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_ROBUSTNESS_FEATURES_EXT};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedInput;
        supportedInput.pNext = &supportedLegacy;
        supportedLegacy.pNext = &supportedRestart;
        supportedRestart.pNext = &supportedRobust;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedInput.vertexInputDynamicState)
        {
            return "vertexInputDynamicState";
        }
        if (!supportedLegacy.legacyVertexAttributes)
        {
            return "legacyVertexAttributes";
        }
        if (!supportedRestart.primitiveRestartIndex)
        {
            return "primitiveRestartIndex";
        }
        if (!supportedRobust.vertexAttributeRobustness)
        {
            return "vertexAttributeRobustness";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Input.vertexInputDynamicState = VK_TRUE;
        m_Legacy.legacyVertexAttributes = VK_TRUE;
        m_Restart.primitiveRestartIndex = VK_TRUE;
        m_Robust.vertexAttributeRobustness = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Input;
        m_Input.pNext = &m_Legacy;
        m_Legacy.pNext = &m_Restart;
        m_Restart.pNext = &m_Robust;
        m_Robust.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        // Three triangle strips. Index 42 separates them even though the indices are 16-bit.
        uint16 order[] = {0, 1, 2, 3, 42, 4, 5, 6, 7, 42, 8, 9, 10, 11};
        m_Indices = NewBuffer(sizeof(order), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, order);
        float triples[12][3];
        uint8 bytes[12][13];
        for (int i = 0; i < 12; ++i)
        {
            triples[i][0] = (i / 4 - 1) * .59f + ((i & 1) ? .25f : -.25f);
            triples[i][1] = (i & 2) ? .67f : -.67f;
            triples[i][2] = .22f + .34f * (i / 4);
            bytes[i][0] = uint8(i);
            std::memcpy(bytes[i] + 1, triples[i], 12);
        }
        m_Packed = NewBuffer(sizeof(bytes), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, bytes);
        m_Aligned = NewBuffer(sizeof(triples), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, triples);
        m_Layout = Layout();
        GraphicsPipelineState pipelineState;
        const VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR,
            VK_DYNAMIC_STATE_VERTEX_INPUT_EXT};
        pipelineState.dynamic.dynamicStateCount = uint32(sizeof(dynamicStates) / sizeof(dynamicStates[0]));
        pipelineState.dynamic.pDynamicStates = dynamicStates;
        pipelineState.assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
        pipelineState.assembly.primitiveRestartEnable = true;

        pipelineState.stages[0].module = Module("130_VertexCompatibility/Strips.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module =
            Module("130_VertexCompatibility/Palette.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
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

        const uint32 offset = m_Mode == 2 ? 0 : 1;
        VkVertexInputBindingDescription2EXT stream{VK_STRUCTURE_TYPE_VERTEX_INPUT_BINDING_DESCRIPTION_2_EXT,
            nullptr, 0, 12 + offset, VK_VERTEX_INPUT_RATE_VERTEX, 1};
        VkVertexInputAttributeDescription2EXT attributes[] = {
            {VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT, nullptr, 0, 0, VK_FORMAT_R32G32_SFLOAT,
                offset},
            {VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT, nullptr, 1, 0, VK_FORMAT_R32_SFLOAT,
                8 + offset}};
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        MODERN_DEVICE(vkCmdSetVertexInputEXT)(cmd, 1, &stream, m_Mode == 1 ? 1 : 2, attributes);
        VkDeviceSize start = 0;
        vkCmdBindVertexBuffers(cmd, 0, 1, m_Mode == 2 ? &m_Aligned->buffer : &m_Packed->buffer, &start);
        vkCmdBindIndexBuffer(cmd, m_Indices->buffer, 0, VK_INDEX_TYPE_UINT16);
        MODERN_DEVICE(vkCmdSetPrimitiveRestartIndexEXT)(cmd, 42);
        auto pc = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(pc), &pc);
        vkCmdDrawIndexed(cmd, 14, 1, 0, 0, 0);
        vkCmdEndRendering(cmd);
        m_Stats = m_Mode == 1 ? "No tint / R = 0" : m_Mode == 2 ? "12 byte stride" : "13 byte stride / offset 1";
    }

private:
    VkPhysicalDeviceVertexInputDynamicStateFeaturesEXT m_Input{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_INPUT_DYNAMIC_STATE_FEATURES_EXT};
    VkPhysicalDeviceLegacyVertexAttributesFeaturesEXT m_Legacy{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LEGACY_VERTEX_ATTRIBUTES_FEATURES_EXT};
    VkPhysicalDevicePrimitiveRestartIndexFeaturesEXT m_Restart{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVE_RESTART_INDEX_FEATURES_EXT};
    VkPhysicalDeviceVertexAttributeRobustnessFeaturesEXT m_Robust{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_ROBUSTNESS_FEATURES_EXT};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    Buffer*                         m_Packed = nullptr;
    Buffer*                         m_Aligned = nullptr;
    Buffer*                         m_Indices = nullptr;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<VertexCompatibilityDemo>(cmdLine);
}
