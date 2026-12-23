#include "../common/modern/Lab.h"
#include "Vulkan/VulkanSwapChain.h"
#include <cmath>

using namespace modern;

// 轮廓外的片元先退出。其余片元用浮点原子操作记录横向边界，CPU 用解析宽度核对实际覆盖。
class FragmentBoundsDemo final : public Lab
{
public:
    explicit FragmentBoundsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "154  /  Fragment Bounds", "AMD fragment tests / EXT atomic float2",
              "Disc\0Ellipse\0Diamond\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_shader_atomic_float");
        deviceExtensions.push_back("VK_EXT_shader_atomic_float2");
        deviceExtensions.push_back("VK_AMD_shader_early_and_late_fragment_tests");
        deviceExtensions.push_back("VK_EXT_frame_boundary");
        deviceExtensions.push_back("VK_AMD_gpa_interface");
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
        VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT supportedAtomic = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT_2_FEATURES_EXT};
        VkPhysicalDeviceShaderEarlyAndLateFragmentTestsFeaturesAMD supportedTest = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_EARLY_AND_LATE_FRAGMENT_TESTS_FEATURES_AMD};
        VkPhysicalDeviceFrameBoundaryFeaturesEXT supportedBoundary = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAME_BOUNDARY_FEATURES_EXT};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedAtomic;
        supportedAtomic.pNext = &supportedTest;
        supportedTest.pNext = &supportedBoundary;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan13.shaderDemoteToHelperInvocation)
        {
            return "shaderDemoteToHelperInvocation";
        }
        if (!supported.features.fragmentStoresAndAtomics)
        {
            return "fragmentStoresAndAtomics";
        }
        if (!supportedAtomic.shaderBufferFloat32AtomicMinMax)
        {
            return "shaderBufferFloat32AtomicMinMax";
        }
        if (!supportedTest.shaderEarlyAndLateFragmentTests)
        {
            return "shaderEarlyAndLateFragmentTests";
        }
        if (!supportedBoundary.frameBoundary)
        {
            return "frameBoundary";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan13.shaderDemoteToHelperInvocation = VK_TRUE;
        m_DeviceFeatures.features.fragmentStoresAndAtomics = VK_TRUE;
        m_Atomic.shaderBufferFloat32AtomicMinMax = VK_TRUE;
        m_Test.shaderEarlyAndLateFragmentTests = VK_TRUE;
        m_Boundary.frameBoundary = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Atomic;
        m_Atomic.pNext = &m_Test;
        m_Test.pNext = &m_Boundary;
        m_Boundary.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        auto counters =
            Properties<VkPhysicalDeviceGpaPropertiesAMD>(VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_GPA_PROPERTIES_AMD);
        m_Blocks = counters.perfBlockCount;
        m_Label.flags = VK_FRAME_BOUNDARY_FRAME_END_BIT_EXT;
        m_Label.imageCount = 1;
        m_Label.pImages = &m_Canvas->image;
        m_Bounds = NewBuffer(8, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        MODERN_CHECK(m_Bounds->Map());
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT}});
        m_Table = Allocate(set, {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
        WriteBuffer(m_Table, 0, m_Bounds);
        m_Layout = Layout({set});
        m_Depth = NewImage(VK_FORMAT_D32_SFLOAT, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, m_Extent,
            VK_SAMPLE_COUNT_1_BIT, VK_IMAGE_ASPECT_DEPTH_BIT);
        GraphicsPipelineState pipelineState;
        pipelineState.rendering.depthAttachmentFormat = VK_FORMAT_D32_SFLOAT;
        pipelineState.depthStencil.depthTestEnable = VK_TRUE;
        pipelineState.depthStencil.depthWriteEnable = true;

        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("154_FragmentBounds/Bounds.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        m_Label.frameID = m_Frame + 1;
        GetVulkanRHI()->GetSwapChain()->SetPresentInfo(&m_Label);
        auto* values = static_cast<float*>(m_Bounds->mapped);
        values[0] = 1;
        values[1] = 0;
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        Transition(cmd, m_Depth->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            VK_IMAGE_ASPECT_DEPTH_BIT);
        VkRenderingAttachmentInfo color{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        color.imageView = m_Canvas->imageView;
        color.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        color.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        color.clearValue.color = {{.014f, .025f, .06f, 1.f}};
        VkRenderingAttachmentInfo z{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        z.imageView = m_Depth->imageView;
        z.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        z.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        z.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        z.clearValue.depthStencil = {.65f, 0};
        VkRenderingInfo render{VK_STRUCTURE_TYPE_RENDERING_INFO};
        render.renderArea.extent = m_Extent;
        render.layerCount = render.colorAttachmentCount = 1;
        render.pColorAttachments = &color;
        render.pDepthAttachment = &z;
        vkCmdBeginRendering(cmd, &render);
        Viewport(cmd);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
        Barrier(cmd, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT,
            VK_PIPELINE_STAGE_2_HOST_BIT, VK_ACCESS_2_HOST_READ_BIT);
    }

    virtual void AfterPresent() override
    {
        auto* values = static_cast<float*>(m_Bounds->mapped);
        float span = values[1] - values[0];
        float expected = (m_Mode == 1 ? 1.62f : 1.f) * .68f * m_Extent.height / m_Extent.width;
        if (expected > 1)
        {
            expected = 1;
        }
        m_Matched = std::abs(span - expected) < .014f;
        m_Stats = "Width " + std::to_string(span) + " / GPA blocks " + std::to_string(m_Blocks);
    }

    virtual bool CheckResult() override
    {
        return m_Matched;
    }

private:
    VkPhysicalDeviceShaderAtomicFloat2FeaturesEXT m_Atomic{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT_2_FEATURES_EXT};
    VkPhysicalDeviceShaderEarlyAndLateFragmentTestsFeaturesAMD m_Test{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_EARLY_AND_LATE_FRAGMENT_TESTS_FEATURES_AMD};
    VkPhysicalDeviceFrameBoundaryFeaturesEXT m_Boundary{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FRAME_BOUNDARY_FEATURES_EXT};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    Buffer*                         m_Bounds = nullptr;
    Texture*                        m_Depth = nullptr;
    VkFrameBoundaryEXT              m_Label{VK_STRUCTURE_TYPE_FRAME_BOUNDARY_EXT};
    uint32                          m_Blocks = 0;
    bool                            m_Matched = false;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<FragmentBoundsDemo>(cmdLine);
}
