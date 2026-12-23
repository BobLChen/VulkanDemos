#define TINYGLTF_IMPLEMENTATION
#include "RayTracingScene.h"
#include "Demo/FileManager.h"
#include <cstdio>
#include <cstring>
#include <memory>

namespace rt_demo
{
    namespace
    {
        // A view may be interleaved or unaligned. Check the complete span before copying.
        struct Stream
        {
            const uint8* data = nullptr;
            size_t stride = 0;
            size_t count = 0;

            bool Open(const tinygltf::Model& model, int index, int type, int component, size_t bytes)
            {
                if (index < 0 || size_t(index) >= model.accessors.size()) {
                    return false;
                }
                const auto& a = model.accessors[index];
                if (a.type != type || a.componentType != component || !a.count || a.count > MAX_uint32 ||
                    a.bufferView < 0 || size_t(a.bufferView) >= model.bufferViews.size()) {
                    return false;
                }
                const auto& view = model.bufferViews[a.bufferView];
                if (view.buffer < 0 || size_t(view.buffer) >= model.buffers.size()) {
                    return false;
                }
                const auto& buffer = model.buffers[view.buffer].data;
                const int step = a.ByteStride(view);
                if (step <= 0 || size_t(step) < bytes || view.byteOffset > buffer.size() ||
                    view.byteLength > buffer.size() - view.byteOffset || a.byteOffset > view.byteLength) {
                    return false;
                }
                const size_t remaining = view.byteLength - a.byteOffset;
                if (remaining < bytes || a.count - 1 > (remaining - bytes) / size_t(step)) {
                    return false;
                }
                data = buffer.data() + view.byteOffset + a.byteOffset;
                stride = size_t(step);
                count = a.count;
                return true;
            }
        };

        bool ReadMesh(const tinygltf::Model& model, const tinygltf::Primitive& primitive, MeshData& mesh)
        {
            auto attribute = [&](const char* name, int type, size_t components, Stream& stream) {
                auto it = primitive.attributes.find(name);
                return it != primitive.attributes.end() &&
                    stream.Open(model, it->second, type, TINYGLTF_COMPONENT_TYPE_FLOAT, components * sizeof(float));
            };
            Stream positions, normals, uv, tangents, indices;
            const bool hasTangent = primitive.attributes.count("TANGENT") != 0;
            if (!attribute("POSITION", TINYGLTF_TYPE_VEC3, 3, positions) ||
                !attribute("NORMAL", TINYGLTF_TYPE_VEC3, 3, normals) ||
                !attribute("TEXCOORD_0", TINYGLTF_TYPE_VEC2, 2, uv) ||
                (hasTangent && !attribute("TANGENT", TINYGLTF_TYPE_VEC4, 4, tangents)) ||
                positions.count != normals.count || positions.count != uv.count || (hasTangent && positions.count != tangents.count) ||
                primitive.indices < 0 || size_t(primitive.indices) >= model.accessors.size() ||
                primitive.material < 0 || size_t(primitive.material) >= model.materials.size()) {
                return false;
            }

            const int kind = model.accessors[primitive.indices].componentType;
            size_t bytes;
            switch (kind)
            {
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:  bytes = 1; break;
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT: bytes = 2; break;
                case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:   bytes = 4; break;
                default: return false;
            }
            if (!indices.Open(model, primitive.indices, TINYGLTF_TYPE_SCALAR, kind, bytes) || indices.count % 3 != 0) {
                return false;
            }

            mesh.material = primitive.material;
            mesh.vertices.resize(positions.count);
            for (size_t i = 0; i < positions.count; ++i)
            {
                Vertex& v = mesh.vertices[i];
                std::memcpy(v.position, positions.data + i * positions.stride, sizeof(v.position));
                std::memcpy(v.normal, normals.data + i * normals.stride, sizeof(v.normal));
                std::memcpy(v.uv, uv.data + i * uv.stride, sizeof(v.uv));
                // glTF stores a fourth tangent component for handedness, unused by these shaders.
                if (hasTangent) {
                    std::memcpy(v.tangent, tangents.data + i * tangents.stride, sizeof(v.tangent));
                } else {
                    std::memset(v.tangent, 0, sizeof(v.tangent));
                }
                const Vector3 pos(v.position[0], v.position[1], v.position[2]);
                if (!i) {
                    mesh.bounds.min = mesh.bounds.max = pos;
                } else {
                    mesh.bounds.min.x = MMath::Min(mesh.bounds.min.x, pos.x);
                    mesh.bounds.min.y = MMath::Min(mesh.bounds.min.y, pos.y);
                    mesh.bounds.min.z = MMath::Min(mesh.bounds.min.z, pos.z);
                    mesh.bounds.max.x = MMath::Max(mesh.bounds.max.x, pos.x);
                    mesh.bounds.max.y = MMath::Max(mesh.bounds.max.y, pos.y);
                    mesh.bounds.max.z = MMath::Max(mesh.bounds.max.z, pos.z);
                }
            }
            mesh.indices.resize(indices.count);
            for (size_t i = 0; i < indices.count; ++i)
            {
                const uint8* src = indices.data + i * indices.stride;
                uint32 index = 0;
                for (size_t b = 0; b < bytes; ++b) {
                    index |= uint32(src[b]) << (8 * b);
                }
                if (index >= positions.count) {
                    return false;
                }
                mesh.indices[i] = index;
            }
            return true;
        }

        bool CheckNode(const tinygltf::Model& model, int id, std::vector<bool>& seen, unsigned depth)
        {
            if (id < 0 || size_t(id) >= model.nodes.size() || seen[id] || depth > 256) {
                return false;
            }
            seen[id] = true;
            const auto& node = model.nodes[id];
            if (node.mesh >= 0 && size_t(node.mesh) >= model.meshes.size()) {
                return false;
            }
            for (int child : node.children) {
                if (!CheckNode(model, child, seen, depth + 1)) {
                    return false;
                }
            }
            return true;
        }
    }

    bool SceneData::Load(const char* path)
    {
        uint8* raw = nullptr;
        uint32 size = 0;
        if (!FileManager::ReadFile(path, raw, size)) {
            return false;
        }
        std::unique_ptr<uint8[]> bytes(raw);
        tinygltf::TinyGLTF reader;
        std::string error, warning;
        if (!reader.LoadBinaryFromMemory(&model, &error, &warning, bytes.get(), size) ||
            model.scenes.empty() || model.meshes.empty()) {
            std::fprintf(stderr, "[Demo] Could not load %s: %s\n", path, error.c_str());
            return false;
        }
        // The supplied scenes use one indexed triangle primitive per mesh, matching the instance table.
        meshes.resize(model.meshes.size());
        for (size_t i = 0; i < meshes.size(); ++i) {
            const auto& parts = model.meshes[i].primitives;
            if (parts.size() != 1 || !ReadMesh(model, parts.front(), meshes[i])) {
                std::fprintf(stderr, "[Demo] Invalid mesh %zu in %s\n", i, path);
                return false;
            }
        }
        std::vector<bool> seen(model.nodes.size());
        for (int root : model.scenes[0].nodes) {
            if (!CheckNode(model, root, seen, 0)) {
                return false;
            }
        }
        return true;
    }

    void SceneData::Upload(vk_demo::DVKCommandBuffer* command, std::vector<Mesh*>& output)
    {
        using vk_demo::DVKBuffer;
        const auto device = command->vulkanDevice;
        const VkBufferUsageFlags usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
        const VkMemoryPropertyFlags host = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
        for (MeshData& data : meshes)
        {
            auto mesh = new Mesh();
            mesh->bounds = data.bounds;
            mesh->material = data.material;
            mesh->vertexStride = sizeof(Vertex);
            mesh->vertexCount = static_cast<uint32>(data.vertices.size());
            mesh->indexCount = static_cast<uint32>(data.indices.size());

            const VkDeviceSize vb = data.vertices.size() * sizeof(Vertex);
            const VkDeviceSize ib = data.indices.size() * sizeof(uint32);
            std::unique_ptr<DVKBuffer> staging(DVKBuffer::CreateBuffer(device, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, host, vb + ib));
            VERIFYVULKANRESULT(staging->Map());
            std::memcpy(staging->mapped, data.vertices.data(), static_cast<size_t>(vb));
            std::memcpy(static_cast<uint8*>(staging->mapped) + vb, data.indices.data(), static_cast<size_t>(ib));
            staging->UnMap();
            mesh->vertexBuffer = DVKBuffer::CreateBuffer(device, usage | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, vb);
            mesh->indexBuffer = DVKBuffer::CreateBuffer(device, usage | VK_BUFFER_USAGE_INDEX_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, ib);
            const VkBufferCopy vertices = { 0, 0, vb };
            const VkBufferCopy indices = { vb, 0, ib };
            command->Begin();
            vkCmdCopyBuffer(command->cmdBuffer, staging->buffer, mesh->vertexBuffer->buffer, 1, &vertices);
            vkCmdCopyBuffer(command->cmdBuffer, staging->buffer, mesh->indexBuffer->buffer, 1, &indices);
            command->Submit();
            output.push_back(mesh);
        }
    }

    Matrix4x4 NodeTransform(const tinygltf::Node& node)
    {
        Matrix4x4 result;
        result.SetIdentity();
        if (node.matrix.size() == 16) {
            for (int n = 0; n < 16; ++n) {
                result.m[n / 4][n % 4] = static_cast<float>(node.matrix[n]);
            }
            return result;
        }
        if (node.scale.size() == 3) {
            result.AppendScale(Vector3(float(node.scale[0]), float(node.scale[1]), float(node.scale[2])));
        }
        if (node.rotation.size() == 4) {
            const Quat rotation(float(node.rotation[0]), float(node.rotation[1]), float(node.rotation[2]), float(node.rotation[3]));
            result.Append(rotation.ToMatrix());
        }
        if (node.translation.size() == 3) {
            result.AppendTranslation(Vector3(float(node.translation[0]), float(node.translation[1]), float(node.translation[2])));
        }
        return result;
    }
}
