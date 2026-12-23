#include "../common/modern/Lab.h"
#if PLATFORM_WINDOWS
#include <windows.h>
#endif

using namespace modern;

class DriverInterop final : public Lab
{
public:
    explicit DriverInterop(const std::vector<std::string>& args)
        : Lab(args, "153  /  Driver Interop", "LUNARG_direct_driver_loading / NV_external_compute_queue",
              "Driver devices\0Queue limit\0Reserved queue\0", 3)
    {
        Extension("VK_NV_external_compute_queue");
    }


    VkPipelineLayout layout;
    VkPipeline pipeline;
    uint32 devices=0,limit=0,bytes=0;

    void Driver()
    {
#if PLATFORM_WINDOWS
        // Reuse the already loaded ICD. Do not load a DLL by name or change driver discovery.
        HMODULE library=GetModuleHandleW(L"nvoglv64.dll");
        if (!library) return;
        VkDirectDriverLoadingInfoLUNARG driver{VK_STRUCTURE_TYPE_DIRECT_DRIVER_LOADING_INFO_LUNARG};
        driver.pfnGetInstanceProcAddr=reinterpret_cast<PFN_vkGetInstanceProcAddrLUNARG>(
            GetProcAddress(library,"vk_icdGetInstanceProcAddr"));
        if (!driver.pfnGetInstanceProcAddr) return;
        VkDirectDriverLoadingListLUNARG list{VK_STRUCTURE_TYPE_DIRECT_DRIVER_LOADING_LIST_LUNARG};
        list.mode=VK_DIRECT_DRIVER_LOADING_MODE_EXCLUSIVE_LUNARG;
        list.driverCount=1;
        list.pDrivers=&driver;
        VkApplicationInfo app{VK_STRUCTURE_TYPE_APPLICATION_INFO};
        app.apiVersion=VK_API_VERSION_1_3;
        app.pApplicationName="Direct driver enumeration";
        const char* name="VK_LUNARG_direct_driver_loading";
        VkInstanceCreateInfo info{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,&list};
        info.pApplicationInfo=&app;
        info.enabledExtensionCount=1;
        info.ppEnabledExtensionNames=&name;
        VkInstance probe;
        auto result=vkCreateInstance(&info,nullptr,&probe);
        if (result==VK_ERROR_EXTENSION_NOT_PRESENT || result==VK_ERROR_INCOMPATIBLE_DRIVER) return;
        MODERN_CHECK(result);
        result=vkEnumeratePhysicalDevices(probe,&devices,nullptr);
        vkDestroyInstance(probe,nullptr);
        MODERN_CHECK(result);
#endif
    }

    void Build() override
    {
        Driver();
        auto props=Properties<VkPhysicalDeviceExternalComputeQueuePropertiesNV>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_COMPUTE_QUEUE_PROPERTIES_NV);
        limit=props.maxExternalQueues;
        bytes=props.externalDataSize;
        if (!limit || !bytes) throw std::runtime_error("External compute queues unavailable");
        VkExternalComputeQueueDeviceCreateInfoNV reserve{VK_STRUCTURE_TYPE_EXTERNAL_COMPUTE_QUEUE_DEVICE_CREATE_INFO_NV};
        reserve.reservedExternalQueues=1;
        float priority=.5f;
        VkDeviceQueueCreateInfo family{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        family.queueFamilyIndex=m_VulkanDevice->GetGraphicsQueue()->GetFamilyIndex();
        family.queueCount=1;
        family.pQueuePriorities=&priority;
        const char* name="VK_NV_external_compute_queue";
        VkDeviceCreateInfo info{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,&reserve};
        info.enabledExtensionCount=1;
        info.ppEnabledExtensionNames=&name;
        info.queueCreateInfoCount=1;
        info.pQueueCreateInfos=&family;
        VkDevice worker;
        MODERN_CHECK(vkCreateDevice(gpu,&info,nullptr,&worker));
        Defer([worker]() { vkDestroyDevice(worker,nullptr); });
        VkExternalComputeQueueCreateInfoNV create{VK_STRUCTURE_TYPE_EXTERNAL_COMPUTE_QUEUE_CREATE_INFO_NV};
        vkGetDeviceQueue(worker,family.queueFamilyIndex,0,&create.preferredQueue);
        auto allocate=reinterpret_cast<PFN_vkCreateExternalComputeQueueNV>(
            vkGetDeviceProcAddr(worker,"vkCreateExternalComputeQueueNV"));
        auto release=reinterpret_cast<PFN_vkDestroyExternalComputeQueueNV>(
            vkGetDeviceProcAddr(worker,"vkDestroyExternalComputeQueueNV"));
        auto query=reinterpret_cast<PFN_vkGetExternalComputeQueueDataNV>(
            vkGetDeviceProcAddr(worker,"vkGetExternalComputeQueueDataNV"));
        if (!allocate || !release || !query) throw std::runtime_error("External queue entry points");
        VkExternalComputeQueueNV queue;
        MODERN_CHECK(allocate(worker,&create,nullptr,&queue));
        Defer([=]() { release(worker,queue,nullptr); });
        VkExternalComputeQueueDataParamsNV params{VK_STRUCTURE_TYPE_EXTERNAL_COMPUTE_QUEUE_DATA_PARAMS_NV};
        std::vector<uint8> data(bytes);
        query(queue,&params,data.data());
        layout=Layout();
        pipeline=Graphics(layout,"73_DynamicRendering/Screen.vert","153_DriverInterop/Queues.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        if (mode==0) stats=devices?"Direct ICD / "+std::to_string(devices)+" devices":"Direct ICD unavailable";
        if (mode==1) stats="External queue limit "+std::to_string(limit);
        if (mode==2) stats="One queue / "+std::to_string(bytes)+" B";
        auto p=Params();
        p.data[0]=float(devices);
        p.data[1]=float(limit);
        p.data[2]=1;
        Begin(cmd);
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);
        vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_ALL,0,sizeof(p),&p);
        vkCmdDraw(cmd,3,1,0,0);
        End(cmd);
    }
};

MODERN_DEMO(DriverInterop)
