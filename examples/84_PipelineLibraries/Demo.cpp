#include "../common/modern/Lab.h"

using namespace modern;

// 沿 CreateLinkedPipeline 找到四个库各自接收的状态。
// 再对照 Build 中一次创建的完整管线。
class PipelineLibrariesDemo final : public Lab
{
public:
    explicit PipelineLibrariesDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "84  /  Pipeline Libraries", "VK_EXT_graphics_pipeline_library",
              "Linked\0Monolithic\0Isolines\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_pipeline_library");
        deviceExtensions.push_back("VK_EXT_graphics_pipeline_library");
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
        VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT supportedLibs = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_FEATURES_EXT};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedLibs;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedLibs.graphicsPipelineLibrary)
        {
            return "graphicsPipelineLibrary";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Libs.graphicsPipelineLibrary = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Libs;
        m_Libs.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        m_Layout = Layout();
        GraphicsPipelineState state;
        state.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        state.stages[1].module = Module("84_PipelineLibraries/Spectrum.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        state.pipeline.layout = m_Layout;
        CreateLinkedPipeline(state);

        // Use identical shaders and fixed-function state for the single-call comparison.
        MODERN_CHECK(vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &state.pipeline, nullptr, &m_Normal));
        Own(m_Normal);
        const auto props = Properties<VkPhysicalDeviceGraphicsPipelineLibraryPropertiesEXT>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_PROPERTIES_EXT);
        m_Stats =
            props.graphicsPipelineLibraryFastLinking ? "4 libraries / fast link" : "4 libraries / standard link";
    }

    void CreateLinkedPipeline(const GraphicsPipelineState& state)
    {
        VkPipeline libraries[4] = {};
        const VkGraphicsPipelineLibraryFlagsEXT parts[] = {
            VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT,
            VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT,
            VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT,
            VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT};

        // A library receives only the state belonging to its partition.
        for (int i = 0; i < 4; ++i)
        {
            VkGraphicsPipelineLibraryCreateInfoEXT piece{
                VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_LIBRARY_CREATE_INFO_EXT};
            piece.flags = parts[i];
            VkPipelineRenderingCreateInfo formats = state.rendering;
            if (i != 3)
            {
                formats.colorAttachmentCount = 0;
                formats.pColorAttachmentFormats = nullptr;
            }
            piece.pNext = &formats;
            VkGraphicsPipelineCreateInfo partInfo{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
            partInfo.flags = VK_PIPELINE_CREATE_LIBRARY_BIT_KHR;
            partInfo.pNext = &piece;
            if (i == 0)
            {
                partInfo.pVertexInputState = &state.vertexInput;
                partInfo.pInputAssemblyState = &state.assembly;
            }
            else if (i == 1 || i == 2)
            {
                partInfo.layout = m_Layout;
                partInfo.stageCount = 1;
                partInfo.pStages = &state.stages[i - 1];
                if (i == 1)
                {
                    partInfo.pRasterizationState = &state.rasterization;
                    partInfo.pViewportState = &state.viewport;
                    partInfo.pDynamicState = &state.dynamic;
                }
                else
                {
                    partInfo.pDepthStencilState = &state.depthStencil;
                    partInfo.pMultisampleState = &state.multisample;
                }
            }
            else
            {
                partInfo.pMultisampleState = &state.multisample;
                partInfo.pColorBlendState = &state.blend;
            }
            MODERN_CHECK(
                vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &partInfo, nullptr, &libraries[i]));
            Own(libraries[i]);
        }
        // Link the four handles to obtain the pipeline used for drawing.
        VkPipelineLibraryCreateInfoKHR link{VK_STRUCTURE_TYPE_PIPELINE_LIBRARY_CREATE_INFO_KHR};
        link.libraryCount = 4;
        link.pLibraries = libraries;
        VkGraphicsPipelineCreateInfo executable{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        executable.pNext = &link;
        executable.layout = m_Layout;
        MODERN_CHECK(vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &executable, nullptr, &m_Linked));
        Own(m_Linked);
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

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Mode == 1 ? m_Normal : m_Linked);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
    }

private:
    VkPhysicalDeviceGraphicsPipelineLibraryFeaturesEXT m_Libs{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GRAPHICS_PIPELINE_LIBRARY_FEATURES_EXT};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Linked = VK_NULL_HANDLE;
    VkPipeline                      m_Normal = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<PipelineLibrariesDemo>(cmdLine);
}
