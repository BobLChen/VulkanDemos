#include "../common/modern/Lab.h"
#include <atomic>
#include <cstring>

using namespace modern;

class LayerSettings final : public Lab
{
public:
    explicit LayerSettings(const std::vector<std::string>& args)
        : Lab(args, "155  /  Layer Settings", "VK_EXT_layer_settings / debug utils",
              "One event\0Four events\0Eight events\0", 3)
    {
    }


    VkInstance probe{};
    PFN_vkSubmitDebugUtilsMessageEXT send{};
    VkPipelineLayout layout;
    VkPipeline pipeline;
    std::atomic<uint32> received{0};

    static VKAPI_ATTR VkBool32 VKAPI_CALL Count(VkDebugUtilsMessageSeverityFlagBitsEXT,
        VkDebugUtilsMessageTypeFlagsEXT,const VkDebugUtilsMessengerCallbackDataEXT* message,void* owner)
    {
        if (message->pMessageIdName && std::strcmp(message->pMessageIdName,"Lesson155")==0)
            ++static_cast<LayerSettings*>(owner)->received;
        return VK_FALSE;
    }

    void Build() override
    {
        const char* layer="VK_LAYER_KHRONOS_validation";
        uint32 count=0;
        MODERN_CHECK(vkEnumerateInstanceExtensionProperties(layer,&count,nullptr));
        std::vector<VkExtensionProperties> items(count);
        MODERN_CHECK(vkEnumerateInstanceExtensionProperties(layer,&count,items.data()));
        bool found=false;
        for (const auto& item:items) if (std::strcmp(item.extensionName,"VK_EXT_layer_settings")==0) found=true;
        if (!found) throw std::runtime_error("Validation layer does not expose VK_EXT_layer_settings");

        VkBool32 sync=VK_TRUE;
        VkLayerSettingEXT option{layer,"validate_sync",VK_LAYER_SETTING_TYPE_BOOL32_EXT,1,&sync};
        VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT};
        settings.settingCount=1;
        settings.pSettings=&option;
        const char* extensions[]={"VK_EXT_layer_settings","VK_EXT_debug_utils"};
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion=VK_API_VERSION_1_3;
        app.pApplicationName="Layer Settings";
        VkInstanceCreateInfo create{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,&settings};
        create.pApplicationInfo=&app;
        create.enabledLayerCount=1;
        create.ppEnabledLayerNames=&layer;
        create.enabledExtensionCount=2;
        create.ppEnabledExtensionNames=extensions;
        MODERN_CHECK(vkCreateInstance(&create,nullptr,&probe));
        Defer([this]() { vkDestroyInstance(probe,nullptr); });
        auto add=reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(probe,"vkCreateDebugUtilsMessengerEXT"));
        auto remove=reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(probe,"vkDestroyDebugUtilsMessengerEXT"));
        send=reinterpret_cast<PFN_vkSubmitDebugUtilsMessageEXT>(
            vkGetInstanceProcAddr(probe,"vkSubmitDebugUtilsMessageEXT"));
        if (!add || !remove || !send) throw std::runtime_error("Debug utilities unavailable");
        VkDebugUtilsMessengerCreateInfoEXT receiver{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        receiver.messageSeverity=VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT;
        receiver.messageType=VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT;
        receiver.pfnUserCallback=Count;
        receiver.pUserData=this;
        VkDebugUtilsMessengerEXT messenger;
        MODERN_CHECK(add(probe,&receiver,nullptr,&messenger));
        Defer([this,remove,messenger]() { remove(probe,messenger,nullptr); });
        layout=Layout();
        pipeline=Graphics(layout,"73_DynamicRendering/Screen.vert","155_LayerSettings/Pulses.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        const uint32 count=mode==0?1u:mode==1?4u:8u;
        received=0;
        VkDebugUtilsMessengerCallbackDataEXT event{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CALLBACK_DATA_EXT};
        event.pMessageIdName="Lesson155";
        event.pMessage="Local debug event";
        for (uint32 i=0;i<count;++i) {
            event.messageIdNumber=int32(i+1);
            send(probe,VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT,VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT,&event);
        }
        if (received!=count) throw std::runtime_error("Debug event was not delivered");
        stats="Local messages "+std::to_string(count)+" / sync requested";
        auto pc=Params();
        pc.data[0]=float(received);
        Begin(cmd);
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);
        vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_ALL,0,sizeof(pc),&pc);
        vkCmdDraw(cmd,3,1,0,0);
        End(cmd);
    }
};

MODERN_DEMO(LayerSettings)
