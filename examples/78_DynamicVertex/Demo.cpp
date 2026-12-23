#include "../common/modern/Lab.h"

using namespace modern;

// 比较交错和分离的顶点数据。切换时只改取数描述和缓冲绑定，观察最后一个顶点怎样决定平面颜色。
class DynamicVertexDemo final : public Lab
{
public:
    explicit DynamicVertexDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "78  /  Dynamic Vertex", "vkCmdSetVertexInputEXT / extended dynamic state 1 + 2",
              "Interleaved\0Planar\0Opposite winding\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_vertex_input_dynamic_state");
        deviceExtensions.push_back("VK_EXT_provoking_vertex");
        deviceExtensions.push_back("VK_EXT_primitive_topology_list_restart");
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
        VkPhysicalDeviceVertexInputDynamicStateFeaturesEXT supportedVi = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_INPUT_DYNAMIC_STATE_FEATURES_EXT};
        VkPhysicalDeviceProvokingVertexFeaturesEXT supportedPv = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROVOKING_VERTEX_FEATURES_EXT};
        VkPhysicalDevicePrimitiveTopologyListRestartFeaturesEXT supportedPr = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVE_TOPOLOGY_LIST_RESTART_FEATURES_EXT};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedVi;
        supportedVi.pNext = &supportedPv;
        supportedPv.pNext = &supportedPr;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVi.vertexInputDynamicState)
        {
            return "vertexInputDynamicState";
        }
        if (!supportedPv.provokingVertexLast)
        {
            return "provokingVertexLast";
        }
        if (!supportedPr.primitiveTopologyListRestart)
        {
            return "primitiveTopologyListRestart";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vi.vertexInputDynamicState = VK_TRUE;
        m_Pv.provokingVertexLast = VK_TRUE;
        m_Pr.primitiveTopologyListRestart = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Vi;
        m_Vi.pNext = &m_Pv;
        m_Pv.pNext = &m_Pr;
        m_Pr.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        // The same input locations can come from different byte layouts at draw time.
        float interleaved[] = {-1, -1, 0, 1, -1, 1, 1, 1, 2, -1, 1, 3};
        float planar[] = {-1, 0, 0, -1, 1, 0, 0, 1, 1, 2, 0, 3};
        uint16 ids[] = {0, 1, 2, 0xffff, 0, 2, 3, 0xffff, 0, 2, 1, 0xffff, 0, 3, 2};
        m_Packed = NewBuffer(sizeof(interleaved), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, interleaved);
        m_Separate = NewBuffer(sizeof(planar), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, planar);
        m_Indices = NewBuffer(sizeof(ids), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, ids);
        m_Layout = Layout();
        GraphicsPipelineState pipelineState;
        const VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR,
            VK_DYNAMIC_STATE_VERTEX_INPUT_EXT, VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE,
            VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY, VK_DYNAMIC_STATE_PRIMITIVE_RESTART_ENABLE};
        pipelineState.dynamic.dynamicStateCount = uint32(sizeof(dynamicStates) / sizeof(dynamicStates[0]));
        pipelineState.dynamic.pDynamicStates = dynamicStates;

        VkPipelineRasterizationProvokingVertexStateCreateInfoEXT last{
            VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_PROVOKING_VERTEX_STATE_CREATE_INFO_EXT};
        last.provokingVertexMode = VK_PROVOKING_VERTEX_MODE_LAST_VERTEX_EXT;
        pipelineState.rasterization.pNext = &last;

        pipelineState.stages[0].module = Module("78_DynamicVertex/Panel.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("78_DynamicVertex/Panel.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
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

        const bool planar = m_Mode == 1;
        VkVertexInputBindingDescription2EXT bindings[2] = {
            {VK_STRUCTURE_TYPE_VERTEX_INPUT_BINDING_DESCRIPTION_2_EXT, nullptr, 0, planar ? 8u : 12u,
                VK_VERTEX_INPUT_RATE_VERTEX, 1},
            {VK_STRUCTURE_TYPE_VERTEX_INPUT_BINDING_DESCRIPTION_2_EXT, nullptr, 1, 4, VK_VERTEX_INPUT_RATE_VERTEX,
                1}};
        VkVertexInputAttributeDescription2EXT attr[2] = {
            {VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT, nullptr, 0, 0, VK_FORMAT_R32G32_SFLOAT, 0},
            {VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT, nullptr, 1, planar ? 1u : 0u,
                VK_FORMAT_R32_SFLOAT, planar ? 0u : 8u}};
        VkBuffer streams[] = {planar ? m_Separate->buffer : m_Packed->buffer, m_Separate->buffer};
        VkDeviceSize offsets[] = {0, 32};
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        MODERN_DEVICE(vkCmdSetVertexInputEXT)(cmd, planar ? 2 : 1, bindings, 2, attr);
        MODERN_DEVICE(
            vkCmdSetFrontFace)(cmd, m_Mode == 2 ? VK_FRONT_FACE_COUNTER_CLOCKWISE : VK_FRONT_FACE_CLOCKWISE);
        MODERN_DEVICE(vkCmdSetCullMode)(cmd, VK_CULL_MODE_BACK_BIT);
        MODERN_DEVICE(vkCmdSetPrimitiveTopology)(cmd, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
        MODERN_DEVICE(vkCmdSetPrimitiveRestartEnable)(cmd, VK_TRUE);
        vkCmdBindVertexBuffers(cmd, 0, planar ? 2 : 1, streams, offsets);
        vkCmdBindIndexBuffer(cmd, m_Indices->buffer, 0, VK_INDEX_TYPE_UINT16);
        const auto p = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDrawIndexed(cmd, 7, 96, m_Mode == 2 ? 8 : 0, 0, 0);
        vkCmdEndRendering(cmd);
        m_Stats = planar ? "2 streams / 1 pipeline" : "1 stream / 1 pipeline";
    }

private:
    VkPhysicalDeviceVertexInputDynamicStateFeaturesEXT m_Vi{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_INPUT_DYNAMIC_STATE_FEATURES_EXT};
    VkPhysicalDeviceProvokingVertexFeaturesEXT m_Pv{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROVOKING_VERTEX_FEATURES_EXT};
    VkPhysicalDevicePrimitiveTopologyListRestartFeaturesEXT m_Pr{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVE_TOPOLOGY_LIST_RESTART_FEATURES_EXT};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    Buffer*                         m_Packed = nullptr;
    Buffer*                         m_Separate = nullptr;
    Buffer*                         m_Indices = nullptr;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<DynamicVertexDemo>(cmdLine);
}
