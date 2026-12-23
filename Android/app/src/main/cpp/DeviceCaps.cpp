#include "RayFeatures.h"
#include "Application/AppModuleBase.h"

#define DEMO(id, name) extern std::shared_ptr<AppModuleBase> CreateDemo##id(const std::vector<std::string>&);
#include "ModernRegistry.inc"
#undef DEMO

#include <algorithm>
#include <cstring>
#include <jni.h>
#include <vector>

namespace
{
    std::vector<jint> Probe(VkInstance instance)
    {
        // No surface is needed to check the optional features used by the catalog.
        auto enumerate = reinterpret_cast<PFN_vkEnumeratePhysicalDevices>(
            vkGetInstanceProcAddr(instance, "vkEnumeratePhysicalDevices"));
        auto extensions = reinterpret_cast<PFN_vkEnumerateDeviceExtensionProperties>(
            vkGetInstanceProcAddr(instance, "vkEnumerateDeviceExtensionProperties"));
        auto getFeatures = reinterpret_cast<PFN_vkGetPhysicalDeviceFeatures2>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceFeatures2"));
        auto getProperties = reinterpret_cast<PFN_vkGetPhysicalDeviceProperties2>(
            vkGetInstanceProcAddr(instance, "vkGetPhysicalDeviceProperties2"));
        uint32_t count = 0;
        if (!enumerate || !extensions || !getFeatures || !getProperties ||
            enumerate(instance, &count, nullptr) != VK_SUCCESS || !count) return {-1};
        std::vector<VkPhysicalDevice> devices(count);
        if (enumerate(instance, &count, devices.data()) != VK_SUCCESS) return {-1};
        VkPhysicalDevice gpu = devices.front();
        if (extensions(gpu, nullptr, &count, nullptr) != VK_SUCCESS) return {-1};
        std::vector<VkExtensionProperties> available(count);
        if (extensions(gpu, nullptr, &count, available.data()) != VK_SUCCESS) return {-1};
        bool ray = true;
        for (const char* name : android_demo::RayExtensions) {
            ray &= std::any_of(available.begin(), available.end(), [name](const auto& item) {
                return std::strcmp(name, item.extensionName) == 0;
            });
        }
        android_demo::RayFeatures features;
        VkPhysicalDeviceMultiviewFeatures multiview = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MULTIVIEW_FEATURES };
        multiview.pNext = ray ? features.core.pNext : nullptr;
        features.core.pNext = &multiview;
        getFeatures(gpu, &features.core);
        VkPhysicalDeviceSubgroupProperties subgroup = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES };
        VkPhysicalDeviceProperties2 props = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 };
        props.pNext = &subgroup;
        getProperties(gpu, &props);
        if (props.properties.apiVersion < VK_API_VERSION_1_1) return {-1};

        std::vector<jint> missing;
        const auto& core = features.core.features;
        if (!multiview.multiview) missing.push_back(36);
        if (!core.pipelineStatisticsQuery) missing.push_back(40);
        if (!core.geometryShader) missing.insert(missing.end(), {46, 47, 48});
        if (!core.tessellationShader) missing.insert(missing.end(), {49, 50});
        if (!ray || !features.Supported()) {
            for (int id = 62; id <= 68; ++id) missing.push_back(id);
        }
        if (!(subgroup.supportedStages & VK_SHADER_STAGE_FRAGMENT_BIT) ||
            !(subgroup.supportedOperations & VK_SUBGROUP_FEATURE_BASIC_BIT)) missing.push_back(71);
        // Construct only the declarations here. No pipelines, windows or devices are created.
        if (vkEnumerateInstanceExtensionProperties(nullptr, &count, nullptr) != VK_SUCCESS) return {-1};
        std::vector<VkExtensionProperties> instanceExtensions(count);
        if (vkEnumerateInstanceExtensionProperties(nullptr, &count, instanceExtensions.data()) != VK_SUCCESS) return {-1};
        auto check = [&](int id, std::shared_ptr<AppModuleBase> lesson) {
            auto* profile = lesson->vulkanProfile;
            if (!profile || props.properties.apiVersion < profile->apiVersion) {
                missing.push_back(id);
                return;
            }
            for (const auto* required : lesson->instanceExtensions) {
                if (!std::any_of(instanceExtensions.begin(), instanceExtensions.end(), [required](const auto& item) {
                    return std::strcmp(required, item.extensionName) == 0;
                })) {
                    missing.push_back(id);
                    return;
                }
            }
            for (const auto* required : lesson->deviceExtensions) {
                if (!std::any_of(available.begin(), available.end(), [required](const auto& item) {
                    return std::strcmp(required, item.extensionName) == 0;
                })) {
                    missing.push_back(id);
                    return;
                }
            }
            if (profile->Check(instance, gpu, false)) missing.push_back(id);
        };
#define DEMO(id, name) check(id, CreateDemo##id({}));
#include "ModernRegistry.inc"
#undef DEMO
        return missing;
    }
}

extern "C" JNIEXPORT jintArray JNICALL
Java_org_boblchen_vulkandemos_MainActivity_unsupportedSamples(JNIEnv* env, jclass)
{
    std::vector<jint> missing = {-1};
    if (VulkanAndroidPlatform::LoadVulkanLibrary()) {
        VkApplicationInfo app = { VK_STRUCTURE_TYPE_APPLICATION_INFO };
        auto enumerateVersion = reinterpret_cast<PFN_vkEnumerateInstanceVersion>(
            vkGetInstanceProcAddr(VK_NULL_HANDLE, "vkEnumerateInstanceVersion"));
        uint32_t version = VK_API_VERSION_1_1;
        if (enumerateVersion) enumerateVersion(&version);
        app.apiVersion = std::min(version, uint32_t(VK_API_VERSION_1_3));
        VkInstanceCreateInfo create = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
        create.pApplicationInfo = &app;
        VkInstance instance = VK_NULL_HANDLE;
        if (vkCreateInstance(&create, nullptr, &instance) == VK_SUCCESS) {
            missing = Probe(instance);
            auto destroy = reinterpret_cast<PFN_vkDestroyInstance>(vkGetInstanceProcAddr(instance, "vkDestroyInstance"));
            destroy(instance, nullptr);
        }
        VulkanAndroidPlatform::FreeVulkanLibrary();
    }
    jintArray result = env->NewIntArray(static_cast<jsize>(missing.size()));
    if (result && !missing.empty()) {
        env->SetIntArrayRegion(result, 0, static_cast<jsize>(missing.size()), missing.data());
    }
    return result;
}
