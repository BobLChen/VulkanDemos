#include "../common/modern/Lab.h"
#include "../common/modern/Trace.h"

using namespace modern;

class RayLibrary final : public Trace
{
public:
    explicit RayLibrary(const std::vector<std::string>& args)
        : Trace(args, "141  /  Ray Library", "EXT_pipeline_library_group_handles",
              "Jade\0Gold\0Edge light\0", 3)
    {
        RequirePipeline();
        Extension("VK_KHR_pipeline_library");
        Extension("VK_EXT_pipeline_library_group_handles");
        profile.Attach(groups);
        profile.Need(groups.pipelineLibraryGroupHandles, "pipelineLibraryGroupHandles");
    }

    VkPhysicalDevicePipelineLibraryGroupHandlesFeaturesEXT groups{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_LIBRARY_GROUP_HANDLES_FEATURES_EXT};

    void CreatePipeline(VkRayTracingPipelineCreateInfoKHR& info) override
    {
        VkRayTracingPipelineInterfaceCreateInfoKHR api{VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_INTERFACE_CREATE_INFO_KHR};
        api.maxPipelineRayPayloadSize=16;
        api.maxPipelineRayHitAttributeSize=8;
        info.pLibraryInterface=&api;
        info.flags=VK_PIPELINE_CREATE_LIBRARY_BIT_KHR;
        VkPipeline library;
        MODERN_CHECK(MODERN_DEVICE(vkCreateRayTracingPipelinesKHR)(m_Device,VK_NULL_HANDLE,
            m_PipelineCache,1,&info,nullptr,&library));
        Own(library);
        auto limits=Properties<VkPhysicalDeviceRayTracingPipelinePropertiesKHR>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR);
        auto query=MODERN_DEVICE(vkGetRayTracingShaderGroupHandlesKHR);
        std::vector<uint8> before(3*limits.shaderGroupHandleSize),after(before.size());
        MODERN_CHECK(query(m_Device,library,0,3,before.size(),before.data()));

        VkPipelineLibraryCreateInfoKHR link{VK_STRUCTURE_TYPE_PIPELINE_LIBRARY_CREATE_INFO_KHR};
        link.libraryCount=1;
        link.pLibraries=&library;
        info.pLibraryInfo=&link;
        info.flags=0;
        info.stageCount=info.groupCount=0;
        info.pStages=nullptr;
        info.pGroups=nullptr;
        Trace::CreatePipeline(info);
        MODERN_CHECK(query(m_Device,pipeline,0,3,after.size(),after.data()));
        if (before!=after) throw std::runtime_error("Ray library shader handles changed on link");
        stats="3 of 3 shader handles stable";
    }
    void Build() override
    {
        Pipeline("101_TracePipeline/Camera.rgen","101_TracePipeline/Sky.rmiss","141_RayLibrary/Finish.rchit");
    }
};

MODERN_DEMO(RayLibrary)
