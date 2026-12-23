#pragma once

#include "Lab.h"
#include <cmath>

namespace modern
{
    class Rays : public Lab
    {
        VkPhysicalDeviceAccelerationStructureFeaturesKHR acceleration{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_FEATURES_KHR};

    protected:
        using Lab::Lab;
        VkPipelineLayout layout;
        VkDescriptorSet table;
        VkAccelerationStructureKHR top = VK_NULL_HANDLE;
        static constexpr auto input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
                                      VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;

        void RequireScene()
        {
            Extension("VK_KHR_deferred_host_operations");
            Extension("VK_KHR_acceleration_structure");
            profile.Need(profile.v12.bufferDeviceAddress, "bufferDeviceAddress");
            profile.Attach(acceleration);
            profile.Need(acceleration.accelerationStructure, "accelerationStructure");
        }

        VkAccelerationStructureKHR BuildTree(VkAccelerationStructureTypeKHR type,
            const VkAccelerationStructureGeometryKHR& geometry, uint32 count, VkBuildAccelerationStructureFlagsKHR flags)
        {
            VkAccelerationStructureBuildGeometryInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR};
            info.type = type;
            info.flags = flags | VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
            info.geometryCount = 1;
            info.pGeometries = &geometry;
            VkAccelerationStructureBuildSizesInfoKHR sizes{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR};
            MODERN_DEVICE(vkGetAccelerationStructureBuildSizesKHR)(m_Device,
                VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &count, &sizes);
            auto* store = NewBuffer(sizes.accelerationStructureSize,
                VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
                nullptr, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
            VkAccelerationStructureCreateInfoKHR create{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR};
            create.type = type;
            create.buffer = store->buffer;
            create.size = store->size;
            VkAccelerationStructureKHR tree;
            MODERN_CHECK(MODERN_DEVICE(vkCreateAccelerationStructureKHR)(m_Device, &create, nullptr, &tree));
            Defer([this, tree]() { MODERN_DEVICE(vkDestroyAccelerationStructureKHR)(m_Device, tree, nullptr); });
            const VkDeviceSize align = Properties<VkPhysicalDeviceAccelerationStructurePropertiesKHR>(
                VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR).minAccelerationStructureScratchOffsetAlignment;
            auto* scratch = NewBuffer(sizes.buildScratchSize + align - 1,
                VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
                nullptr, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
            info.dstAccelerationStructure = tree;
            info.scratchData.deviceAddress = (Address(scratch) + align - 1) & ~(align - 1);
            VkAccelerationStructureBuildRangeInfoKHR range{count,0,0,0};
            const auto* ranges = &range;
            std::unique_ptr<vk_demo::DVKCommandBuffer> command(vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool));
            command->Begin();
            MODERN_DEVICE(vkCmdBuildAccelerationStructuresKHR)(command->cmdBuffer, 1, &info, &ranges);
            Barrier(command->cmdBuffer, VK_PIPELINE_STAGE_2_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                VK_ACCESS_2_ACCELERATION_STRUCTURE_WRITE_BIT_KHR, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                VK_ACCESS_2_ACCELERATION_STRUCTURE_READ_BIT_KHR);
            command->Submit();
            return tree;
        }

        virtual void Triangles(VkAccelerationStructureGeometryKHR&) {}

        virtual void Instances(std::vector<VkAccelerationStructureInstanceKHR>& group)
        {
            auto* instances = NewBuffer(sizeof(group[0]) * group.size(), input, group.data());
            VkAccelerationStructureGeometryKHR g{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
            g.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
            g.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
            g.geometry.instances.data.deviceAddress = Address(instances);
            top = BuildTree(VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, g, uint32(group.size()), 0);
        }

        void Scene(VkShaderStageFlags stages, VkBuildAccelerationStructureFlagsKHR flags = 0)
        {
            // A twelve-sided bipyramid. Each pair of faces shares a ring edge.
            std::vector<float> points;
            for (int i = 0; i < 12; ++i) {
                const float a = float(i) * 0.5235987756f, b = float(i+1) * 0.5235987756f;
                const float x = std::cos(a), z = std::sin(a), u = std::cos(b), v = std::sin(b);
                points.insert(points.end(), {0,1.3f,0, x,0,z, u,0,v, 0,-1,0, u,0,v, x,0,z});
            }
            auto* vertices = NewBuffer(points.size()*sizeof(float), input, points.data());
            VkAccelerationStructureGeometryKHR g{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR};
            g.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
            g.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
            auto& t = g.geometry.triangles;
            t.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
            t.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
            t.vertexData.deviceAddress = Address(vertices);
            t.vertexStride = sizeof(float) * 3;
            t.maxVertex = uint32(points.size() / 3) - 1;
            t.indexType = VK_INDEX_TYPE_NONE_KHR;
            Triangles(g);
            const auto bottom = BuildTree(VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, g, 24, flags);
            VkAccelerationStructureDeviceAddressInfoKHR info{VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR};
            info.accelerationStructure = bottom;
            auto address = MODERN_DEVICE(vkGetAccelerationStructureDeviceAddressKHR)(m_Device, &info);
            std::vector<VkAccelerationStructureInstanceKHR> group(19);
            for (unsigned i = 0; i < group.size(); ++i) {
                const float a = i * 2.399963f;
                const float radius = i ? .93f + .54f * std::sqrt(float(i)) : 0;
                const float r = i ? .27f + .14f * (.5f + .5f * std::sin(a*3)) : .98f;
                const float h = i ? r * 1.22f : 1.25f;
                auto& item = group[i];
                item.transform = {{{r,0,0,radius*std::cos(a)}, {0,h,0,h}, {0,0,r,radius*std::sin(a)}}};
                item.instanceCustomIndex = i;
                item.mask = 255;
                item.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
                item.accelerationStructureReference = address;
            }
            Instances(group);
            auto binding = SetLayout({{0,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1,stages,nullptr},
                                      {1,VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,1,stages,nullptr}});
            table = Allocate(binding, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1},{VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR,1}});
            WriteImage(table, 0, canvas);
            VkWriteDescriptorSetAccelerationStructureKHR payload{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR};
            payload.accelerationStructureCount = 1;
            payload.pAccelerationStructures = &top;
            VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET, &payload};
            write.dstSet = table;
            write.dstBinding = 1;
            write.descriptorCount = 1;
            write.descriptorType = VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR;
            vkUpdateDescriptorSets(m_Device, 1, &write, 0, nullptr);
            layout = Layout({binding});
            stats = "24 triangles / 19 instances";
        }
    };
}
