#pragma once

#include "Rays.h"

namespace modern
{
    class Trace : public Rays
    {
        VkPhysicalDeviceRayTracingPipelineFeaturesKHR rt{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_FEATURES_KHR};
        VkPhysicalDeviceRayTracingPositionFetchFeaturesKHR fetch{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_POSITION_FETCH_FEATURES_KHR};

    protected:
        using Rays::Rays;
        VkPipeline pipeline;
        VkStridedDeviceAddressRegionKHR raygen{}, miss{}, hit{}, none{};

        void RequirePipeline()
        {
            RequireScene();
            Extension("VK_KHR_ray_tracing_pipeline");
            Extension("VK_KHR_ray_tracing_position_fetch");
            profile.Attach(rt);
            profile.Attach(fetch);
            profile.Need(rt.rayTracingPipeline, "rayTracingPipeline");
            profile.Need(fetch.rayTracingPositionFetch, "rayTracingPositionFetch");
        }

        virtual void CreatePipeline(VkRayTracingPipelineCreateInfoKHR& info)
        {
            MODERN_CHECK(MODERN_DEVICE(vkCreateRayTracingPipelinesKHR)(m_Device, VK_NULL_HANDLE,
                m_PipelineCache, 1, &info, nullptr, &pipeline));
            Own(pipeline);
        }

        void Pipeline(const char* ray, const char* sky, const char* surface, VkPipelineCreateFlags flags = 0)
        {
            Scene(VK_SHADER_STAGE_RAYGEN_BIT_KHR, VK_BUILD_ACCELERATION_STRUCTURE_ALLOW_DATA_ACCESS_BIT_KHR);
            const VkShaderStageFlagBits kinds[] = {
                VK_SHADER_STAGE_RAYGEN_BIT_KHR, VK_SHADER_STAGE_MISS_BIT_KHR, VK_SHADER_STAGE_CLOSEST_HIT_BIT_KHR};
            const char* files[] = {ray, sky, surface};
            VkPipelineShaderStageCreateInfo stages[3] = {};
            VkRayTracingShaderGroupCreateInfoKHR groups[3] = {};
            for (uint32 i = 0; i < 3; ++i) {
                stages[i].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
                stages[i].stage = kinds[i];
                stages[i].module = Module(files[i], kinds[i]);
                stages[i].pName = "main";
                auto& group = groups[i];
                group.sType = VK_STRUCTURE_TYPE_RAY_TRACING_SHADER_GROUP_CREATE_INFO_KHR;
                group.type = i < 2 ? VK_RAY_TRACING_SHADER_GROUP_TYPE_GENERAL_KHR :
                                     VK_RAY_TRACING_SHADER_GROUP_TYPE_TRIANGLES_HIT_GROUP_KHR;
                group.generalShader = i < 2 ? i : VK_SHADER_UNUSED_KHR;
                group.closestHitShader = i == 2 ? i : VK_SHADER_UNUSED_KHR;
                group.anyHitShader = group.intersectionShader = VK_SHADER_UNUSED_KHR;
            }
            VkRayTracingPipelineCreateInfoKHR info{VK_STRUCTURE_TYPE_RAY_TRACING_PIPELINE_CREATE_INFO_KHR};
            info.stageCount = info.groupCount = 3;
            info.pStages = stages;
            info.pGroups = groups;
            info.maxPipelineRayRecursionDepth = 1;
            info.layout = layout;
            info.flags = flags;
            CreatePipeline(info);

            auto props = Properties<VkPhysicalDeviceRayTracingPipelinePropertiesKHR>(
                VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAY_TRACING_PIPELINE_PROPERTIES_KHR);
            const VkDeviceSize align = props.shaderGroupBaseAlignment, bytes = props.shaderGroupHandleSize;
            const VkDeviceSize stride = (bytes + align - 1) & ~(align - 1);
            std::vector<uint8> handles(bytes*3);
            MODERN_CHECK(MODERN_DEVICE(vkGetRayTracingShaderGroupHandlesKHR)(
                m_Device, pipeline, 0, 3, handles.size(), handles.data()));
            auto* sbt = NewBuffer(3*stride + align - 1,
                VK_BUFFER_USAGE_SHADER_BINDING_TABLE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
            MODERN_CHECK(sbt->Map());
            auto address = Address(sbt);
            const auto start = (address + align - 1) & ~(align - 1);
            for (int i = 0; i < 3; ++i) {
                std::memcpy(static_cast<uint8*>(sbt->mapped) + (start-address) + i*stride, handles.data() + i*bytes, bytes);
            }
            raygen = {start, stride, stride};
            miss = {start+stride, stride, stride};
            hit = {start+2*stride, stride, stride};
        }

        void BindTrace(VkCommandBuffer cmd)
        {
            Canvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, pipeline);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_RAY_TRACING_KHR, layout, 0, 1, &table, 0, nullptr);
            const auto p = Params();
            vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        }

        void Record(VkCommandBuffer cmd) override
        {
            BindTrace(cmd);
            MODERN_DEVICE(vkCmdTraceRaysKHR)(cmd, &raygen, &miss, &hit, &none, extent.width, extent.height, 1);
        }
    };
}
