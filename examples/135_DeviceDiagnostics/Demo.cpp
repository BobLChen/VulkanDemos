#include "../common/modern/Lab.h"
#include <atomic>

using namespace modern;

class DeviceDiagnostics final : public Lab
{
public:
    explicit DeviceDiagnostics(const std::vector<std::string>& args)
        : Lab(args, "135  /  Device Diagnostics", "KHR_device_fault / binding reports / checkpoints",
              "Memory\0Checkpoints\0Fault poll\0", 3)
    {
#if !MONKEY_DEBUG
        instanceExtensions.push_back("VK_EXT_debug_utils");
#endif
        Extension("VK_EXT_device_address_binding_report");
        profile.Attach(binding);
        profile.Need(binding.reportAddressBinding, "reportAddressBinding");
        Extension("VK_EXT_device_fault");
        Extension("VK_KHR_device_fault");
        profile.Attach(fault);
        profile.Need(fault.deviceFault, "deviceFault");
        Extension("VK_KHR_shader_constant_data");
        profile.Attach(constants);
        profile.Need(constants.shaderConstantData, "shaderConstantData");
        Extension("VK_KHR_shader_abort");
        profile.Attach(abortFeature);
        profile.Need(abortFeature.shaderAbort, "shaderAbort");
        Extension("VK_NV_device_diagnostic_checkpoints");
        Extension("VK_NV_internal_handle");
    }

    VkPhysicalDeviceAddressBindingReportFeaturesEXT binding{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ADDRESS_BINDING_REPORT_FEATURES_EXT};
    VkPhysicalDeviceFaultFeaturesKHR fault{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FAULT_FEATURES_KHR};
    VkPhysicalDeviceShaderConstantDataFeaturesKHR constants{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CONSTANT_DATA_FEATURES_KHR};
    VkPhysicalDeviceShaderAbortFeaturesKHR abortFeature{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ABORT_FEATURES_KHR};

    VkPipelineLayout layout;
    VkPipeline pipeline;
    std::atomic<uint32> binds{0};
    std::atomic<uint32> releases{0};
    uint32 errors=0;
    uint64_t messageLimit=0;
    bool hasHandle=false;

    static VKAPI_ATTR VkBool32 VKAPI_CALL Message(VkDebugUtilsMessageSeverityFlagBitsEXT,
        VkDebugUtilsMessageTypeFlagsEXT,const VkDebugUtilsMessengerCallbackDataEXT* data,void* user)
    {
        auto* self=static_cast<DeviceDiagnostics*>(user);
        for (auto* p=static_cast<const VkBaseInStructure*>(data->pNext);p;p=p->pNext) {
            if (p->sType!=VK_STRUCTURE_TYPE_DEVICE_ADDRESS_BINDING_CALLBACK_DATA_EXT) continue;
            auto* info=reinterpret_cast<const VkDeviceAddressBindingCallbackDataEXT*>(p);
            if (info->bindingType==VK_DEVICE_ADDRESS_BINDING_TYPE_BIND_EXT) ++self->binds;
            else ++self->releases;
        }
        return VK_FALSE;
    }

    void Build() override
    {
        VkDebugUtilsMessengerCreateInfoEXT info{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        info.messageSeverity=VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT;
        info.messageType=VK_DEBUG_UTILS_MESSAGE_TYPE_DEVICE_ADDRESS_BINDING_BIT_EXT;
        info.pfnUserCallback=Message;
        info.pUserData=this;
        VkDebugUtilsMessengerEXT messenger;
        auto instance=GetVulkanRHI()->GetInstance();
        auto destroy=MODERN_INSTANCE(vkDestroyDebugUtilsMessengerEXT);
        MODERN_CHECK(MODERN_INSTANCE(vkCreateDebugUtilsMessengerEXT)(instance,&info,nullptr,&messenger));
        Defer([=]() { destroy(instance,messenger,nullptr); });
        VkInternalHandleNV handle{};
        MODERN_DEVICE(vkGetDeviceInternalHandleNV)(m_Device,&handle);
        hasHandle=handle!=nullptr;
        messageLimit=Properties<VkPhysicalDeviceShaderAbortPropertiesKHR>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ABORT_PROPERTIES_KHR).maxShaderAbortMessageSize;
        NewBuffer(65536,VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        layout=Layout();
        pipeline=Graphics(layout,"73_DynamicRendering/Screen.vert","135_DeviceDiagnostics/Signals.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        auto mark=MODERN_DEVICE(vkCmdSetCheckpointNV);
        mark(cmd,"Before diagnostics");
        Begin(cmd);
        Draw(cmd,pipeline,layout);
        End(cmd);
        mark(cmd,"After diagnostics");
    }

    void AfterPresent() override
    {
        uint32 count=0;
        auto status=MODERN_DEVICE(vkGetDeviceFaultReportsKHR)(m_Device,0,&count,nullptr);
        // The EXT query is only valid after device loss. Do not force a loss to test it.
        if (status==VK_ERROR_DEVICE_LOST) {
            VkDeviceFaultCountsEXT counts{VK_STRUCTURE_TYPE_DEVICE_FAULT_COUNTS_EXT};
            MODERN_DEVICE(vkGetDeviceFaultInfoEXT)(m_Device,&counts,nullptr);
        }
        if (status!=VK_TIMEOUT) MODERN_CHECK(status);
        errors=count;
        if (mode==0) stats="Bind "+std::to_string(binds.load())+" / release "+std::to_string(releases.load());
        if (mode==1) stats=hasHandle?"2 markers / handle available":"2 markers / no handle";
        if (mode==2) stats="Faults "+std::to_string(count)+" / abort limit "+std::to_string(messageLimit)+" B";
    }
    bool CheckResult() override { return !errors; }
};

MODERN_DEMO(DeviceDiagnostics)
