#include "../common/modern/Lab.h"
#if PLATFORM_WINDOWS
#include <windows.h>
#endif

using namespace modern;

// 用已加载的驱动入口创建探测实例。查询外部计算队列上限后，再在独立的工作设备上尝试预留队列。
class DriverInteropDemo final : public Lab
{
public:
    explicit DriverInteropDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "153  /  Driver Interop", "LUNARG_direct_driver_loading / NV_external_compute_queue",
              "Driver devices\0Queue limit\0Reserved queue\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_NV_external_compute_queue");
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

    void Driver()
    {
#if PLATFORM_WINDOWS
        // Reuse the already loaded ICD. Do not load a DLL by name or change driver discovery.
        HMODULE library = GetModuleHandleW(L"nvoglv64.dll");
        if (!library)
        {
            return;
        }
        VkDirectDriverLoadingInfoLUNARG driver{VK_STRUCTURE_TYPE_DIRECT_DRIVER_LOADING_INFO_LUNARG};
        driver.pfnGetInstanceProcAddr =
            reinterpret_cast<PFN_vkGetInstanceProcAddrLUNARG>(GetProcAddress(library, "vk_icdGetInstanceProcAddr"));
        if (!driver.pfnGetInstanceProcAddr)
        {
            return;
        }
        VkDirectDriverLoadingListLUNARG list{VK_STRUCTURE_TYPE_DIRECT_DRIVER_LOADING_LIST_LUNARG};
        list.mode = VK_DIRECT_DRIVER_LOADING_MODE_EXCLUSIVE_LUNARG;
        list.driverCount = 1;
        list.pDrivers = &driver;
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion = VK_API_VERSION_1_3;
        app.pApplicationName = "Direct driver enumeration";
        const char* name = "VK_LUNARG_direct_driver_loading";
        VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, &list};
        info.pApplicationInfo = &app;
        info.enabledExtensionCount = 1;
        info.ppEnabledExtensionNames = &name;
        VkInstance probe;
        auto result = vkCreateInstance(&info, nullptr, &probe);
        if (result == VK_ERROR_EXTENSION_NOT_PRESENT || result == VK_ERROR_INCOMPATIBLE_DRIVER)
        {
            return;
        }
        MODERN_CHECK(result);
        result = vkEnumeratePhysicalDevices(probe, &m_Devices, nullptr);
        vkDestroyInstance(probe, nullptr);
        MODERN_CHECK(result);
#endif
    }

    virtual void Build() override
    {
        Driver();
        auto props = Properties<VkPhysicalDeviceExternalComputeQueuePropertiesNV>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_COMPUTE_QUEUE_PROPERTIES_NV);
        m_Limit = props.maxExternalQueues;
        m_Bytes = props.externalDataSize;
        if (!m_Limit || !m_Bytes)
        {
            throw std::runtime_error("External compute queues unavailable");
        }
        VkExternalComputeQueueDeviceCreateInfoNV reserve{
            VK_STRUCTURE_TYPE_EXTERNAL_COMPUTE_QUEUE_DEVICE_CREATE_INFO_NV};
        reserve.reservedExternalQueues = 1;
        float priority = .5f;
        VkDeviceQueueCreateInfo family{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        family.queueFamilyIndex = m_VulkanDevice->GetGraphicsQueue()->GetFamilyIndex();
        family.queueCount = 1;
        family.pQueuePriorities = &priority;
        const char* name = "VK_NV_external_compute_queue";
        VkDeviceCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &reserve};
        info.enabledExtensionCount = 1;
        info.ppEnabledExtensionNames = &name;
        info.queueCreateInfoCount = 1;
        info.pQueueCreateInfos = &family;
        VkDevice worker;
        MODERN_CHECK(vkCreateDevice(m_Gpu, &info, nullptr, &worker));
        Defer(
            [worker]()
            {
                vkDestroyDevice(worker, nullptr);
            });
        VkExternalComputeQueueCreateInfoNV create{VK_STRUCTURE_TYPE_EXTERNAL_COMPUTE_QUEUE_CREATE_INFO_NV};
        vkGetDeviceQueue(worker, family.queueFamilyIndex, 0, &create.preferredQueue);
        auto allocate = reinterpret_cast<PFN_vkCreateExternalComputeQueueNV>(
            vkGetDeviceProcAddr(worker, "vkCreateExternalComputeQueueNV"));
        auto release = reinterpret_cast<PFN_vkDestroyExternalComputeQueueNV>(
            vkGetDeviceProcAddr(worker, "vkDestroyExternalComputeQueueNV"));
        auto query = reinterpret_cast<PFN_vkGetExternalComputeQueueDataNV>(
            vkGetDeviceProcAddr(worker, "vkGetExternalComputeQueueDataNV"));
        if (!allocate || !release || !query)
        {
            throw std::runtime_error("External queue entry points");
        }
        VkExternalComputeQueueNV queue;
        MODERN_CHECK(allocate(worker, &create, nullptr, &queue));
        Defer(
            [=]()
            {
                release(worker, queue, nullptr);
            });
        VkExternalComputeQueueDataParamsNV params{VK_STRUCTURE_TYPE_EXTERNAL_COMPUTE_QUEUE_DATA_PARAMS_NV};
        std::vector<uint8> data(m_Bytes);
        query(queue, &params, data.data());
        m_Layout = Layout();

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("153_DriverInterop/Queues.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        if (m_Mode == 0)
        {
            m_Stats =
                m_Devices ? "Direct ICD / " + std::to_string(m_Devices) + " devices" : "Direct ICD unavailable";
        }
        if (m_Mode == 1)
        {
            m_Stats = "External queue limit " + std::to_string(m_Limit);
        }
        if (m_Mode == 2)
        {
            m_Stats = "One queue / " + std::to_string(m_Bytes) + " B";
        }
        auto p = Params();
        p.data[0] = float(m_Devices);
        p.data[1] = float(m_Limit);
        p.data[2] = 1;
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
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDraw(cmd, 3, 1, 0, 0);
        vkCmdEndRendering(cmd);
    }

private:
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    uint32                          m_Devices = 0;
    uint32                          m_Limit = 0;
    uint32                          m_Bytes = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<DriverInteropDemo>(cmdLine);
}
