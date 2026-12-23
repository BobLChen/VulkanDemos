#include "RayScene.h"
#include "RayTracingScene.h"

namespace android_demo
{
    using namespace vk_demo;
    namespace
    {
        struct Vertex
        {
            Vector4 position; // w contains the material index
            Vector4 normal;   // w contains the instance hit group
            Vector4 uv;
        };

        struct Material
        {
            Vector4 albedo = Vector4(1, 1, 1, 1);
            Vector4 params = Vector4(1, 0, -1, 0); // roughness, metalness, base-color map
        };

        static_assert(sizeof(Vertex) == 48 && sizeof(Material) == 32, "Match query.comp storage buffers");

        // Both glTF scenes are static. Bake the node transforms while preserving the
        // original per-instance material dispatch in a single triangle geometry.
        struct Geometry
        {
            std::vector<Vertex> vertices;
            std::vector<uint32> indices;
            std::vector<Material> materials;
            unsigned instance = 0;

            void Append(const rt_demo::SceneData& scene, int id, const Matrix4x4& parent)
            {
                const auto& node = scene.model.nodes[id];
                Matrix4x4 world = rt_demo::NodeTransform(node);
                world.Append(parent);
                if (node.mesh >= 0) {
                    const auto& mesh = scene.meshes[node.mesh];
                    const uint32 base = static_cast<uint32>(vertices.size());
                    const auto normalMatrix = world.Inverse().GetTransposed();
                    for (const auto& v : mesh.vertices) {
                        auto p = world.TransformPosition(Vector3(v.position[0], v.position[1], v.position[2]));
                        auto n = normalMatrix.TransformVector(Vector3(v.normal[0], v.normal[1], v.normal[2]));
                        p.w = static_cast<float>(std::max(0, mesh.material));
                        n.w = static_cast<float>(instance % 4);
                        vertices.push_back({p, n, Vector4(v.uv[0], v.uv[1], 0, 0)});
                    }
                    for (uint32 index : mesh.indices) indices.push_back(base + index);
                    ++instance;
                }
                for (int child : node.children) Append(scene, child, world);
            }

            bool Load(int sample, DVKCommandBuffer& cmd, std::vector<RayScene::Texture>& textures)
            {
                if (sample == 62) {
                    vertices = {
                        { Vector4(-1, -1, 0, 0), Vector4(0, 0, -1, 0), Vector4(0, 0, 0, 0) },
                        { Vector4( 0,  1, 0, 0), Vector4(0, 0, -1, 0), Vector4(0, 0, 0, 0) },
                        { Vector4( 1, -1, 0, 0), Vector4(0, 0, -1, 0), Vector4(0, 0, 0, 0) }
                    };
                    indices = {0, 1, 2};
                    materials.emplace_back();
                    return true;
                }
                rt_demo::SceneData scene;
                if (!scene.Load(sample == 67 ? "assets/models/boy.glb" : "assets/models/diorama/diorama.glb")) {
                    return false;
                }
                auto& model = scene.model;
                Matrix4x4 identity;
                identity.SetIdentity();
                for (int root : model.scenes[0].nodes) Append(scene, root, identity);
                std::vector<int> loaded(model.textures.size(), -1);
                for (const auto& source : model.materials) {
                    Material material;
                    const auto& values = source.values;
                    if (values.count("baseColorFactor")) {
                        const auto color = values.at("baseColorFactor").ColorFactor();
                        material.albedo = Vector4(color[0], color[1], color[2], color[3]);
                    }
                    if (values.count("roughnessFactor")) material.params.x = values.at("roughnessFactor").Factor();
                    if (values.count("metallicFactor")) material.params.y = values.at("metallicFactor").Factor();
                    if (values.count("baseColorTexture")) {
                        const int tex = values.at("baseColorTexture").TextureIndex();
                        if (tex < 0 || size_t(tex) >= loaded.size()) return false;
                        if (loaded[tex] < 0) {
                            const int image = model.textures[tex].source;
                            if (image < 0 || size_t(image) >= model.images.size() || textures.size() >= RayScene::MaxTextures) return false;
                            const auto& src = model.images[image];
                            if (src.width <= 0 || src.height <= 0 || src.image.size() != size_t(src.width) * src.height * 4 ||
                                src.image.size() > UINT32_MAX) return false;
                            loaded[tex] = static_cast<int>(textures.size());
                            textures.emplace_back(DVKTexture::Create2D(src.image.data(), uint32(src.image.size()),
                                VK_FORMAT_R8G8B8A8_UNORM, src.width, src.height, cmd.vulkanDevice, &cmd,
                                VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                                ImageLayoutBarrier::ComputeShaderRead));
                        }
                        material.params.z = static_cast<float>(loaded[tex]);
                    }
                    materials.push_back(material);
                }
                return !indices.empty() && !materials.empty();
            }
        };

        // Use KHR entry points on the logical device so the validation layer also
        // observes acceleration structure builds, memory and lifetime dependencies.
        struct Builder
        {
            DVKCommandBuffer& command;
            VkDevice device;
            VkDeviceSize alignment = 0;
            PFN_vkGetBufferDeviceAddressKHR address;
            PFN_vkCreateAccelerationStructureKHR create;
            PFN_vkGetAccelerationStructureBuildSizesKHR sizes;
            PFN_vkCmdBuildAccelerationStructuresKHR build;
            PFN_vkGetAccelerationStructureDeviceAddressKHR reference;

            bool Init(RayScene& scene)
            {
                address = reinterpret_cast<PFN_vkGetBufferDeviceAddressKHR>(vkGetDeviceProcAddr(device, "vkGetBufferDeviceAddressKHR"));
                create = reinterpret_cast<PFN_vkCreateAccelerationStructureKHR>(vkGetDeviceProcAddr(device, "vkCreateAccelerationStructureKHR"));
                sizes = reinterpret_cast<PFN_vkGetAccelerationStructureBuildSizesKHR>(vkGetDeviceProcAddr(device, "vkGetAccelerationStructureBuildSizesKHR"));
                build = reinterpret_cast<PFN_vkCmdBuildAccelerationStructuresKHR>(vkGetDeviceProcAddr(device, "vkCmdBuildAccelerationStructuresKHR"));
                reference = reinterpret_cast<PFN_vkGetAccelerationStructureDeviceAddressKHR>(vkGetDeviceProcAddr(device, "vkGetAccelerationStructureDeviceAddressKHR"));
                scene.destroy = reinterpret_cast<PFN_vkDestroyAccelerationStructureKHR>(vkGetDeviceProcAddr(device, "vkDestroyAccelerationStructureKHR"));
                auto properties = reinterpret_cast<PFN_vkGetPhysicalDeviceProperties2>(
                    vkGetInstanceProcAddr(Engine::Get()->GetVulkanRHI()->GetInstance(), "vkGetPhysicalDeviceProperties2"));
                if (!address || !create || !sizes || !build || !reference || !scene.destroy || !properties) return false;

                VkPhysicalDeviceAccelerationStructurePropertiesKHR limits = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ACCELERATION_STRUCTURE_PROPERTIES_KHR };
                VkPhysicalDeviceProperties2 gpu = { VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2 };
                gpu.pNext = &limits;
                properties(command.vulkanDevice->GetPhysicalHandle(), &gpu);
                alignment = limits.minAccelerationStructureScratchOffsetAlignment;
                return alignment > 0;
            }

            VkDeviceAddress Address(const RayScene::Buffer& buffer)
            {
                VkBufferDeviceAddressInfoKHR info = { VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO_KHR };
                info.buffer = buffer->buffer;
                return address(device, &info);
            }

            bool Build(RayScene::Structure& target, VkAccelerationStructureTypeKHR type,
                       const VkAccelerationStructureGeometryKHR& geometry, uint32 count)
            {
                VkAccelerationStructureBuildGeometryInfoKHR info = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_GEOMETRY_INFO_KHR };
                info.type = type;
                info.flags = VK_BUILD_ACCELERATION_STRUCTURE_PREFER_FAST_TRACE_BIT_KHR;
                info.mode = VK_BUILD_ACCELERATION_STRUCTURE_MODE_BUILD_KHR;
                info.geometryCount = 1;
                info.pGeometries = &geometry;
                VkAccelerationStructureBuildSizesInfoKHR required = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_BUILD_SIZES_INFO_KHR };
                sizes(device, VK_ACCELERATION_STRUCTURE_BUILD_TYPE_DEVICE_KHR, &info, &count, &required);

                target.storage.reset(DVKBuffer::CreateBuffer(command.vulkanDevice,
                    VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_STORAGE_BIT_KHR | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT_KHR,
                    VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, required.accelerationStructureSize));
                VkAccelerationStructureCreateInfoKHR desc = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_CREATE_INFO_KHR };
                desc.type = type;
                desc.buffer = target.storage->buffer;
                desc.size = required.accelerationStructureSize;
                if (create(device, &desc, nullptr, &target.handle) != VK_SUCCESS) return false;

                RayScene::Buffer scratch(DVKBuffer::CreateBuffer(command.vulkanDevice,
                    VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT_KHR,
                    VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, required.buildScratchSize + alignment - 1));
                info.scratchData.deviceAddress = (Address(scratch) + alignment - 1) & ~(alignment - 1);
                info.dstAccelerationStructure = target.handle;
                VkAccelerationStructureBuildRangeInfoKHR range = {count, 0, 0, 0};
                const auto* ranges = &range;
                command.Begin();
                build(command.cmdBuffer, 1, &info, &ranges);
                VkMemoryBarrier barrier = { VK_STRUCTURE_TYPE_MEMORY_BARRIER };
                barrier.srcAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_WRITE_BIT_KHR;
                barrier.dstAccessMask = VK_ACCESS_ACCELERATION_STRUCTURE_READ_BIT_KHR;
                vkCmdPipelineBarrier(command.cmdBuffer, VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR,
                    VK_PIPELINE_STAGE_ACCELERATION_STRUCTURE_BUILD_BIT_KHR | VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
                    0, 1, &barrier, 0, nullptr, 0, nullptr);
                command.Submit();
                return true;
            }
        };
    }

    bool RayScene::Load(DVKCommandBuffer& command, int sample)
    {
        Builder builder = {command, command.vulkanDevice->GetInstanceHandle()};
        Geometry data;
        if (!builder.Init(*this) || !data.Load(sample, command, textures)) return false;
        auto gpu = command.vulkanDevice;
        constexpr VkBufferUsageFlags input = VK_BUFFER_USAGE_ACCELERATION_STRUCTURE_BUILD_INPUT_READ_ONLY_BIT_KHR |
            VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT_KHR | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        constexpr VkMemoryPropertyFlags host = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        vertices.reset(DVKBuffer::CreateBuffer(gpu, input, host, data.vertices.size() * sizeof(Vertex), data.vertices.data()));
        indices.reset(DVKBuffer::CreateBuffer(gpu, input, host, data.indices.size() * sizeof(uint32), data.indices.data()));
        materials.reset(DVKBuffer::CreateBuffer(gpu, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, host,
            data.materials.size() * sizeof(Material), data.materials.data()));

        VkAccelerationStructureGeometryKHR triangles = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR };
        triangles.geometryType = VK_GEOMETRY_TYPE_TRIANGLES_KHR;
        triangles.flags = VK_GEOMETRY_OPAQUE_BIT_KHR;
        auto& mesh = triangles.geometry.triangles;
        mesh.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_TRIANGLES_DATA_KHR;
        mesh.vertexFormat = VK_FORMAT_R32G32B32_SFLOAT;
        mesh.vertexData.deviceAddress = builder.Address(vertices);
        mesh.vertexStride = sizeof(Vertex);
        mesh.maxVertex = static_cast<uint32>(data.vertices.size() - 1);
        mesh.indexType = VK_INDEX_TYPE_UINT32;
        mesh.indexData.deviceAddress = builder.Address(indices);
        uint32 count = static_cast<uint32>(data.indices.size() / 3);
        if (!builder.Build(bottom, VK_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL_KHR, triangles, count)) return false;

        VkAccelerationStructureDeviceAddressInfoKHR address = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_DEVICE_ADDRESS_INFO_KHR };
        address.accelerationStructure = bottom.handle;
        VkAccelerationStructureInstanceKHR instance = {};
        for (int i = 0; i < 3; ++i) instance.transform.matrix[i][i] = 1;
        instance.mask = 0xff;
        instance.flags = VK_GEOMETRY_INSTANCE_TRIANGLE_FACING_CULL_DISABLE_BIT_KHR;
        instance.accelerationStructureReference = builder.reference(builder.device, &address);
        Buffer instances(DVKBuffer::CreateBuffer(gpu, input, host, sizeof(instance), &instance));
        VkAccelerationStructureGeometryKHR geometry = { VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_KHR };
        geometry.geometryType = VK_GEOMETRY_TYPE_INSTANCES_KHR;
        geometry.geometry.instances.sType = VK_STRUCTURE_TYPE_ACCELERATION_STRUCTURE_GEOMETRY_INSTANCES_DATA_KHR;
        geometry.geometry.instances.data.deviceAddress = builder.Address(instances);
        if (!builder.Build(top, VK_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL_KHR, geometry, 1)) return false;
        android_demo::Log(ANDROID_LOG_INFO, "rayQuery=on triangles=%u materials=%zu textures=%zu",
            count, data.materials.size(), textures.size());
        return true;
    }

    void RayScene::Release()
    {
        if (top.handle) destroy(top.storage->device, top.handle, nullptr);
        if (bottom.handle) destroy(bottom.storage->device, bottom.handle, nullptr);
        top = {};
        bottom = {};
        vertices.reset();
        indices.reset();
        materials.reset();
        textures.clear();
    }
}
