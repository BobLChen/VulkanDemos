#include "../common/modern/Lab.h"
#include <atomic>
#include <cstring>

using namespace modern;

// 把层设置挂到独立实例的创建链。发送已知数量的调试消息，核对回调实际收到几条。
class LayerSettingsDemo final : public Lab
{
public:
    explicit LayerSettingsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "155  /  Layer Settings", "VK_EXT_layer_settings / debug utils",
              "One event\0Four events\0Eight events\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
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
        supported.pNext = &supportedVulkan13;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        return nullptr;
    }

    static VKAPI_ATTR VkBool32 VKAPI_CALL Count(VkDebugUtilsMessageSeverityFlagBitsEXT,
        VkDebugUtilsMessageTypeFlagsEXT, const VkDebugUtilsMessengerCallbackDataEXT* message, void* owner)
    {
        if (message->pMessageIdName && std::strcmp(message->pMessageIdName, "Lesson155") == 0)
        {
            ++static_cast<LayerSettingsDemo*>(owner)->m_Received;
        }
        return VK_FALSE;
    }

    virtual void Build() override
    {
        const char* layer = "VK_LAYER_KHRONOS_validation";
        uint32 count = 0;
        MODERN_CHECK(vkEnumerateInstanceExtensionProperties(layer, &count, nullptr));
        std::vector<VkExtensionProperties> items(count);
        MODERN_CHECK(vkEnumerateInstanceExtensionProperties(layer, &count, items.data()));
        bool found = false;
        for (const auto& item : items)
        {
            if (std::strcmp(item.extensionName, "VK_EXT_layer_settings") == 0)
            {
                found = true;
            }
        }
        if (!found)
        {
            throw std::runtime_error("Validation layer does not expose VK_EXT_layer_settings");
        }

        VkBool32 sync = VK_TRUE;
        VkLayerSettingEXT option{layer, "validate_sync", VK_LAYER_SETTING_TYPE_BOOL32_EXT, 1, &sync};
        VkLayerSettingsCreateInfoEXT settings{VK_STRUCTURE_TYPE_LAYER_SETTINGS_CREATE_INFO_EXT};
        settings.settingCount = 1;
        settings.pSettings = &option;
        const char* extensions[] = {"VK_EXT_layer_settings", "VK_EXT_debug_utils"};
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        app.pApplicationName = "Layer Settings";
        VkInstanceCreateInfo create{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, &settings};
        create.pApplicationInfo = &app;
        create.enabledLayerCount = 1;
        create.ppEnabledLayerNames = &layer;
        create.enabledExtensionCount = 2;
        create.ppEnabledExtensionNames = extensions;
        MODERN_CHECK(vkCreateInstance(&create, nullptr, &m_Probe));
        Defer(
            [this]()
            {
                vkDestroyInstance(m_Probe, nullptr);
            });
        auto add = reinterpret_cast<PFN_vkCreateDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(m_Probe, "vkCreateDebugUtilsMessengerEXT"));
        auto remove = reinterpret_cast<PFN_vkDestroyDebugUtilsMessengerEXT>(
            vkGetInstanceProcAddr(m_Probe, "vkDestroyDebugUtilsMessengerEXT"));
        m_Send = reinterpret_cast<PFN_vkSubmitDebugUtilsMessageEXT>(
            vkGetInstanceProcAddr(m_Probe, "vkSubmitDebugUtilsMessageEXT"));
        if (!add || !remove || !m_Send)
        {
            throw std::runtime_error("Debug utilities unavailable");
        }
        VkDebugUtilsMessengerCreateInfoEXT receiver{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT};
        receiver.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT;
        receiver.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT;
        receiver.pfnUserCallback = Count;
        receiver.pUserData = this;
        VkDebugUtilsMessengerEXT messenger;
        MODERN_CHECK(add(m_Probe, &receiver, nullptr, &messenger));
        Defer(
            [this, remove, messenger]()
            {
                remove(m_Probe, messenger, nullptr);
            });
        m_Layout = Layout();

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("155_LayerSettings/Pulses.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        const uint32 count = m_Mode == 0 ? 1u : m_Mode == 1 ? 4u : 8u;
        m_Received = 0;
        VkDebugUtilsMessengerCallbackDataEXT event{VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CALLBACK_DATA_EXT};
        event.pMessageIdName = "Lesson155";
        event.pMessage = "Local debug event";
        for (uint32 i = 0; i < count; ++i)
        {
            event.messageIdNumber = int32(i + 1);
            m_Send(m_Probe, VK_DEBUG_UTILS_MESSAGE_SEVERITY_INFO_BIT_EXT,
                VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT, &event);
        }
        if (m_Received != count)
        {
            throw std::runtime_error("Debug event was not delivered");
        }
        m_Stats = "Local messages " + std::to_string(count) + " / sync requested";
        auto pc = Params();
        pc.data[0] = float(m_Received);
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
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(pc), &pc);
        vkCmdDraw(cmd, 3, 1, 0, 0);
        vkCmdEndRendering(cmd);
    }

private:
    VkInstance                      m_Probe{};
    PFN_vkSubmitDebugUtilsMessageEXT m_Send{};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    std::atomic<uint32>             m_Received{0};
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<LayerSettingsDemo>(cmdLine);
}
