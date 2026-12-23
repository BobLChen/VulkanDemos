#include "../common/modern/Lab.h"
#include <atomic>

using namespace modern;

// 追踪地址绑定回调和检查点。诊断查询采用零超时轮询，运行时保持设备正常工作。
class DeviceDiagnosticsDemo final : public Lab
{
public:
    explicit DeviceDiagnosticsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "135  /  Device Diagnostics", "KHR_device_fault / binding reports / checkpoints",
              "Memory\0Checkpoints\0Fault poll\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
#if !MONKEY_DEBUG
        instanceExtensions.push_back("VK_EXT_debug_utils");
#endif
        deviceExtensions.push_back("VK_EXT_device_address_binding_report");
        deviceExtensions.push_back("VK_EXT_device_fault");
        deviceExtensions.push_back("VK_KHR_device_fault");
        deviceExtensions.push_back("VK_KHR_shader_constant_data");
        deviceExtensions.push_back("VK_KHR_shader_abort");
        deviceExtensions.push_back("VK_NV_device_diagnostic_checkpoints");
        deviceExtensions.push_back("VK_NV_internal_handle");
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
        VkPhysicalDeviceAddressBindingReportFeaturesEXT supportedBinding = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ADDRESS_BINDING_REPORT_FEATURES_EXT};
        VkPhysicalDeviceFaultFeaturesKHR supportedFault = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_KHR};
        VkPhysicalDeviceShaderConstantDataFeaturesKHR supportedConstants = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CONSTANT_DATA_FEATURES_KHR};
        VkPhysicalDeviceShaderAbortFeaturesKHR supportedAbortFeature = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ABORT_FEATURES_KHR};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedBinding;
        supportedBinding.pNext = &supportedFault;
        supportedFault.pNext = &supportedConstants;
        supportedConstants.pNext = &supportedAbortFeature;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedBinding.reportAddressBinding)
        {
            return "reportAddressBinding";
        }
        if (!supportedFault.deviceFault)
        {
            return "deviceFault";
        }
        if (!supportedConstants.shaderConstantData)
        {
            return "shaderConstantData";
        }
        if (!supportedAbortFeature.shaderAbort)
        {
            return "shaderAbort";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Binding.reportAddressBinding = VK_TRUE;
        m_Fault.deviceFault = VK_TRUE;
        m_Constants.shaderConstantData = VK_TRUE;
        m_AbortFeature.shaderAbort = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Binding;
        m_Binding.pNext = &m_Fault;
        m_Fault.pNext = &m_Constants;
        m_Constants.pNext = &m_AbortFeature;
        m_AbortFeature.pNext = &m_Vulkan13;
        return nullptr;
    }

    static VKAPI_ATTR VkBool32 VKAPI_CALL Message(VkDebugUtilsMessageSeverityFlagBitsEXT,
        VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* data, void* user)
    {
        auto* self = static_cast<DeviceDiagnosticsDemo*>(user);
        for (auto* p = static_cast<const VkBaseInStructure*>(data->pNext); p; p = p->pNext)
        {
            if (p->sType != VK_STRUCTURE_TYPE_DEVICE_ADDRESS_BINDING_CALLBACK_DATA_EXT)
            {
                continue;
            }
            auto* info = reinterpret_cast<const VkDeviceAddressBindingCallbackDataEXT*>(p);
            if (info->bindingType == VK_DEVICE_ADDRESS_BINDING_TYPE_BIND_EXT)
            {
                ++self->m_Binds;
            }
            else
            {
                ++self->m_Releases;
            }
        }
        return VK_FALSE;
    }

    virtual void Build() override
    {
        VkDebugUtilsMessengerCreateInfoEXT info{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        info.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT;
        info.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_DEVICE_ADDRESS_BINDING_BIT_EXT;
        info.pfnUserCallback = Message;
        info.pUserData = this;
        VkDebugUtilsMessengerEXT messenger;
        auto instance = GetVulkanRHI()->GetInstance();
        auto destroy = MODERN_INSTANCE(vkDestroyDebugUtilsMessengerEXT);
        MODERN_CHECK(MODERN_INSTANCE(vkCreateDebugUtilsMessengerEXT)(instance, &info, nullptr, &messenger));
        Defer(
            [=]()
            {
                destroy(instance, messenger, nullptr);
            });
        VkInternalHandleNV handle{};
        MODERN_DEVICE(vkGetDeviceInternalHandleNV)(m_Device, &handle);
        m_HasHandle = handle != nullptr;
        m_MessageLimit = Properties<VkPhysicalDeviceShaderAbortPropertiesKHR>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ABORT_PROPERTIES_KHR)
                             .maxShaderAbortMessageSize;
        NewBuffer(65536, VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        m_Layout = Layout();

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("135_DeviceDiagnostics/Signals.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        auto mark = MODERN_DEVICE(vkCmdSetCheckpointNV);
        mark(cmd, "Before diagnostics");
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
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
        mark(cmd, "After diagnostics");
    }

    virtual void AfterPresent() override
    {
        uint32 count = 0;
        auto status = MODERN_DEVICE(vkGetDeviceFaultReportsKHR)(m_Device, 0, &count, nullptr);
        // The EXT query is only valid after device loss. Do not force a loss to test it.
        if (status == VK_ERROR_DEVICE_LOST)
        {
            VkDeviceFaultCountsEXT counts{VK_STRUCTURE_TYPE_DEVICE_FAULT_COUNTS_EXT};
            MODERN_DEVICE(vkGetDeviceFaultInfoEXT)(m_Device, &counts, nullptr);
        }
        if (status != VK_TIMEOUT)
        {
            MODERN_CHECK(status);
        }
        m_Errors = count;
        if (m_Mode == 0)
        {
            m_Stats = "Bind " + std::to_string(m_Binds.load()) + " / release " + std::to_string(m_Releases.load());
        }
        if (m_Mode == 1)
        {
            m_Stats = m_HasHandle ? "2 markers / handle available" : "2 markers / no handle";
        }
        if (m_Mode == 2)
        {
            m_Stats = "Faults " + std::to_string(count) + " / abort limit " + std::to_string(m_MessageLimit) + " B";
        }
    }

    virtual bool CheckResult() override
    {
        return !m_Errors;
    }

private:
    VkPhysicalDeviceAddressBindingReportFeaturesEXT m_Binding{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ADDRESS_BINDING_REPORT_FEATURES_EXT};
    VkPhysicalDeviceFaultFeaturesKHR m_Fault{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_KHR};
    VkPhysicalDeviceShaderConstantDataFeaturesKHR m_Constants{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CONSTANT_DATA_FEATURES_KHR};
    VkPhysicalDeviceShaderAbortFeaturesKHR m_AbortFeature{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ABORT_FEATURES_KHR};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    std::atomic<uint32>             m_Binds{0};
    std::atomic<uint32>             m_Releases{0};
    uint32                          m_Errors = 0;
    uint64_t                        m_MessageLimit = 0;
    bool                            m_HasHandle = false;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<DeviceDiagnosticsDemo>(cmdLine);
}
