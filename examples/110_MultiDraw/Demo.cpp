#include "../common/modern/Lab.h"

using namespace modern;

// 围住多次绘制的查询统计生成的图元。对照各绘制区间的 CPU 求和，
// 观察线框和颜色掩码的影响。
class MultiDrawDemo final : public Lab
{
public:
    explicit MultiDrawDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "110  /  Multi Draw", "VK_EXT_multi_draw / primitivesGeneratedQuery",
              "Streams\0Outline\0Green + blue\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_transform_feedback");
        deviceExtensions.push_back("VK_EXT_multi_draw");
        deviceExtensions.push_back("VK_EXT_primitives_generated_query");
        deviceExtensions.push_back("VK_EXT_extended_dynamic_state3");
        deviceExtensions.push_back("VK_KHR_maintenance9");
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
        VkPhysicalDeviceVulkan11Features supportedVulkan11 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
        VkPhysicalDeviceMultiDrawFeaturesEXT supportedMulti = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTI_DRAW_FEATURES_EXT};
        VkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT supportedQuery = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVES_GENERATED_QUERY_FEATURES_EXT};
        VkPhysicalDeviceExtendedDynamicState3FeaturesEXT supportedState = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT};
        VkPhysicalDeviceMaintenance9FeaturesKHR supportedM9 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_9_FEATURES_KHR};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedVulkan11;
        supportedVulkan11.pNext = &supportedMulti;
        supportedMulti.pNext = &supportedQuery;
        supportedQuery.pNext = &supportedState;
        supportedState.pNext = &supportedM9;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supported.features.fillModeNonSolid)
        {
            return "fillModeNonSolid";
        }
        if (!supportedVulkan11.shaderDrawParameters)
        {
            return "shaderDrawParameters";
        }
        if (!supportedMulti.multiDraw)
        {
            return "multiDraw";
        }
        if (!supportedQuery.primitivesGeneratedQuery)
        {
            return "primitivesGeneratedQuery";
        }
        if (!supportedState.extendedDynamicState3PolygonMode)
        {
            return "extendedDynamicState3PolygonMode";
        }
        if (!supportedState.extendedDynamicState3ColorWriteMask)
        {
            return "extendedDynamicState3ColorWriteMask";
        }
        if (!supportedM9.maintenance9)
        {
            return "maintenance9";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_DeviceFeatures.features.fillModeNonSolid = VK_TRUE;
        m_Vulkan11.shaderDrawParameters = VK_TRUE;
        m_Multi.multiDraw = VK_TRUE;
        m_Query.primitivesGeneratedQuery = VK_TRUE;
        m_State.extendedDynamicState3PolygonMode = VK_TRUE;
        m_State.extendedDynamicState3ColorWriteMask = VK_TRUE;
        m_M9.maintenance9 = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Multi;
        m_Multi.pNext = &m_Query;
        m_Query.pNext = &m_State;
        m_State.pNext = &m_M9;
        m_M9.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        VkQueryPoolCreateInfo info{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        info.flags = VK_QUERY_POOL_CREATE_RESET_BIT_KHR;
        info.queryType = VK_QUERY_TYPE_PRIMITIVES_GENERATED_EXT;
        info.queryCount = 1;
        MODERN_CHECK(vkCreateQueryPool(m_Device, &info, nullptr, &m_Pool));
        Defer(
            [this]()
            {
                vkDestroyQueryPool(m_Device, m_Pool, nullptr);
            });
        m_Layout = Layout();
        GraphicsPipelineState pipelineState;
        const VkDynamicState dynamicStates[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR,
            VK_DYNAMIC_STATE_POLYGON_MODE_EXT, VK_DYNAMIC_STATE_COLOR_WRITE_MASK_EXT};
        pipelineState.dynamic.dynamicStateCount = uint32(sizeof(dynamicStates) / sizeof(dynamicStates[0]));
        pipelineState.dynamic.pDynamicStates = dynamicStates;

        pipelineState.stages[0].module = Module("110_MultiDraw/Braid.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("110_MultiDraw/Braid.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        // The pool was created reset, so only subsequent frames need a reset.
        if (m_Frame)
        {
            vkCmdResetQueryPool(cmd, m_Pool, 0, 1);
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
        const auto p = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        const VkColorComponentFlags channels = m_Mode == 2 ? 0xeu : 0xfu;
        MODERN_DEVICE(vkCmdSetColorWriteMaskEXT)(cmd, 0, 1, &channels);
        MODERN_DEVICE(vkCmdSetPolygonModeEXT)(cmd, m_Mode == 1 ? VK_POLYGON_MODE_LINE : VK_POLYGON_MODE_FILL);
        const uint32 draws = 8 + uint32(m_Value * 24);
        std::vector<VkMultiDrawInfoEXT> intervals(draws);
        m_Expected = 0;
        for (uint32 i = 0; i < draws; ++i)
        {
            const uint32 triangles = 24 + (i % 5) * 4;
            intervals[i] = {i * 120, triangles * 3};
            m_Expected += triangles;
        }
        vkCmdBeginQuery(cmd, m_Pool, 0, 0);
        MODERN_DEVICE(vkCmdDrawMultiEXT)(cmd, draws, intervals.data(), 1, 0, sizeof(VkMultiDrawInfoEXT));
        vkCmdEndQuery(cmd, m_Pool, 0);
        vkCmdEndRendering(cmd);
    }

    virtual void AfterPresent() override
    {
        MODERN_CHECK(vkGetQueryPoolResults(m_Device, m_Pool, 0, 1, sizeof(m_Generated), &m_Generated,
            sizeof(m_Generated), VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT));
        m_Stats = std::to_string(m_Generated) + " / " + std::to_string(m_Expected) + " triangles";
    }

    virtual bool CheckResult() override
    {
        return m_Generated == m_Expected;
    }

private:
    VkPhysicalDeviceMultiDrawFeaturesEXT m_Multi{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTI_DRAW_FEATURES_EXT};
    VkPhysicalDevicePrimitivesGeneratedQueryFeaturesEXT m_Query{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVES_GENERATED_QUERY_FEATURES_EXT};
    VkPhysicalDeviceExtendedDynamicState3FeaturesEXT m_State{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT};
    VkPhysicalDeviceMaintenance9FeaturesKHR m_M9{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_9_FEATURES_KHR};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkQueryPool                     m_Pool = VK_NULL_HANDLE;
    uint32                          m_Expected = 0;
    uint64_t                        m_Generated = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<MultiDrawDemo>(cmdLine);
}
