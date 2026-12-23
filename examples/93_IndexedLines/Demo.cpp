#include "../common/modern/Lab.h"

using namespace modern;

// 顶点索引决定轨迹形状，实例分频决定颜色。把分频从 4 改为 0 后，所有实例都读取第一项。
class IndexedLinesDemo final : public Lab
{
public:
    explicit IndexedLinesDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "93  /  Indexed Lines", "Line rasterization / divisor / indexTypeUint8",
              "Bresenham\0Rectangle\0Shared tint\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
#if PLATFORM_ANDROID
        deviceExtensions.push_back("VK_EXT_line_rasterization");
        deviceExtensions.push_back("VK_EXT_index_type_uint8");
        deviceExtensions.push_back("VK_EXT_vertex_attribute_divisor");
#else
        apiVersion = VK_API_VERSION_1_4;
#endif
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
#if PLATFORM_ANDROID
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan13Features supportedVulkan13 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceLineRasterizationFeaturesEXT supportedLines = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINE_RASTERIZATION_FEATURES_EXT};
        VkPhysicalDeviceIndexTypeUint8FeaturesEXT supportedIndices = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INDEX_TYPE_UINT8_FEATURES_EXT};
        VkPhysicalDeviceVertexAttributeDivisorFeaturesEXT supportedDivisors = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_DIVISOR_FEATURES_EXT};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedLines;
        supportedLines.pNext = &supportedIndices;
        supportedIndices.pNext = &supportedDivisors;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedLines.rectangularLines)
        {
            return "rectangularLines";
        }
        if (!supportedLines.bresenhamLines)
        {
            return "bresenhamLines";
        }
        if (!supportedIndices.indexTypeUint8)
        {
            return "indexTypeUint8";
        }
        if (!supportedDivisors.vertexAttributeInstanceRateDivisor)
        {
            return "vertexAttributeInstanceRateDivisor";
        }
        if (!supportedDivisors.vertexAttributeInstanceRateZeroDivisor)
        {
            return "vertexAttributeInstanceRateZeroDivisor";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Lines.rectangularLines = VK_TRUE;
        m_Lines.bresenhamLines = VK_TRUE;
        m_Indices.indexTypeUint8 = VK_TRUE;
        m_Divisors.vertexAttributeInstanceRateDivisor = VK_TRUE;
        m_Divisors.vertexAttributeInstanceRateZeroDivisor = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Lines;
        m_Lines.pNext = &m_Indices;
        m_Indices.pNext = &m_Divisors;
        m_Divisors.pNext = &m_Vulkan13;
        return nullptr;
#else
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
        if (!supportedVulkan14.rectangularLines)
        {
            return "rectangularLines";
        }
        if (!supportedVulkan14.bresenhamLines)
        {
            return "bresenhamLines";
        }
        if (!supportedVulkan14.indexTypeUint8)
        {
            return "indexTypeUint8";
        }
        if (!supportedVulkan14.vertexAttributeInstanceRateDivisor)
        {
            return "vertexAttributeInstanceRateDivisor";
        }
        if (!supportedVulkan14.vertexAttributeInstanceRateZeroDivisor)
        {
            return "vertexAttributeInstanceRateZeroDivisor";
        }
        if (!supportedVulkan14.maintenance5)
        {
            return "maintenance5";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan14.rectangularLines = VK_TRUE;
        m_Vulkan14.bresenhamLines = VK_TRUE;
        m_Vulkan14.indexTypeUint8 = VK_TRUE;
        m_Vulkan14.vertexAttributeInstanceRateDivisor = VK_TRUE;
        m_Vulkan14.vertexAttributeInstanceRateZeroDivisor = VK_TRUE;
        m_Vulkan14.maintenance5 = VK_TRUE;
        return nullptr;
#endif
    }

    virtual void Build() override
    {
        uint8 path[129];
        for (int i = 0; i <= 128; ++i)
        {
            path[i] = uint8(i % 128);
        }
        m_IndexBuffer = NewBuffer(sizeof(path), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, path);
        float tones[32];
        for (int i = 0; i < 32; ++i)
        {
            tones[i] = float(i) / 32.f;
        }
        m_Colors = NewBuffer(sizeof(tones), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, tones);
        m_Layout = Layout();
        GraphicsPipelineState pipelineState;
        pipelineState.assembly.topology = VK_PRIMITIVE_TOPOLOGY_LINE_STRIP;
        VkVertexInputBindingDescription binding = {0, sizeof(float), VK_VERTEX_INPUT_RATE_INSTANCE};
        VkVertexInputAttributeDescription attribute = {0, 0, VK_FORMAT_R32_SFLOAT, 0};
        pipelineState.vertexInput.vertexBindingDescriptionCount = 1;
        pipelineState.vertexInput.pVertexBindingDescriptions = &binding;
        pipelineState.vertexInput.vertexAttributeDescriptionCount = 1;
        pipelineState.vertexInput.pVertexAttributeDescriptions = &attribute;
        VkVertexInputBindingDivisorDescriptionEXT frequency{0, 4};
        VkPipelineVertexInputDivisorStateCreateInfoEXT divider{
            VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_DIVISOR_STATE_CREATE_INFO_EXT};
        divider.vertexBindingDivisorCount = 1;
        divider.pVertexBindingDivisors = &frequency;
        pipelineState.vertexInput.pNext = &divider;
        VkPipelineRasterizationLineStateCreateInfoEXT line{
            VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_LINE_STATE_CREATE_INFO_EXT};
        pipelineState.rasterization.pNext = &line;
        for (int i = 0; i < 3; ++i)
        {
            frequency.divisor = i == 2 ? 0 : 4;
            line.lineRasterizationMode =
                i == 0 ? VK_LINE_RASTERIZATION_MODE_BRESENHAM_EXT : VK_LINE_RASTERIZATION_MODE_RECTANGULAR_EXT;

            pipelineState.stages[0].module = Module("93_IndexedLines/Orbit.vert", VK_SHADER_STAGE_VERTEX_BIT);
            pipelineState.stages[1].module = Module("93_IndexedLines/Orbit.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
            pipelineState.pipeline.layout = m_Layout;
            MODERN_CHECK(vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr,
                &m_Pipelines[i]));
            Own(m_Pipelines[i]);
        }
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

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipelines[m_Mode]);
        const auto p = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        VkDeviceSize zero = 0;
        vkCmdBindVertexBuffers(cmd, 0, 1, &m_Colors->buffer, &zero);
#if PLATFORM_ANDROID
        vkCmdBindIndexBuffer(cmd, m_IndexBuffer->buffer, 0, VK_INDEX_TYPE_UINT8_EXT);
#else
        MODERN_DEVICE(
            vkCmdBindIndexBuffer2)(cmd, m_IndexBuffer->buffer, 0, m_IndexBuffer->size, VK_INDEX_TYPE_UINT8);
#endif
        vkCmdDrawIndexed(cmd, 129, 128, 0, 0, 0);
        vkCmdEndRendering(cmd);
        m_Stats = m_Mode == 2 ? "Divisor 0 / shared" : "Divisor 4 / 32 tints";
    }

private:
#if PLATFORM_ANDROID
    VkPhysicalDeviceLineRasterizationFeaturesEXT m_Lines{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LINE_RASTERIZATION_FEATURES_EXT};
    VkPhysicalDeviceIndexTypeUint8FeaturesEXT m_Indices{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INDEX_TYPE_UINT8_FEATURES_EXT};
    VkPhysicalDeviceVertexAttributeDivisorFeaturesEXT m_Divisors{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_DIVISOR_FEATURES_EXT};
#endif
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipelines[3] = {};
    Buffer*                         m_IndexBuffer = nullptr;
    Buffer*                         m_Colors = nullptr;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<IndexedLinesDemo>(cmdLine);
}
