#pragma once

#include "Demo/DVKCommon.h"
#define TINYGLTF_NO_STB_IMAGE_WRITE
#include "tinygltf/tiny_gltf.h"

struct BoundingBox
{
    Vector3 min;
    Vector3 max;
};

struct Mesh
{
    uint32 vertexCount = 0;
    uint32 vertexStride = 0;
    vk_demo::DVKBuffer* vertexBuffer = nullptr;

    uint32 indexCount = 0;
    vk_demo::DVKBuffer* indexBuffer = nullptr;

    int32 material = -1;

    BoundingBox bounds;

    ~Mesh()
    {
        if (vertexBuffer)
        {
            delete vertexBuffer;
            vertexBuffer = nullptr;
        }

        if (indexBuffer)
        {
            delete indexBuffer;
            indexBuffer = nullptr;
        }
    }
};

struct Node
{
    std::string name;

    Matrix4x4 transform;

    int32 mesh = -1;

    Node* parent = nullptr;
    std::vector<Node*> children;

    Matrix4x4 GetWorldTransform()
    {
        Matrix4x4 worldTransform = transform;
        if (parent)
        {
            worldTransform.Append(parent->GetWorldTransform());
        }
        return worldTransform;
    }
};

namespace rt_demo
{
    // Packed storage-buffer layout shared by the closest-hit shaders.
    struct Vertex
    {
        float position[3];
        float uv[2];
        float normal[3];
        float tangent[3];
    };
    static_assert(sizeof(Vertex) == 11 * sizeof(float), "Vertex must match the hit shaders");

    struct MeshData
    {
        std::vector<Vertex> vertices;
        std::vector<uint32> indices;
        BoundingBox bounds;
        int32 material;
    };

    struct SceneData
    {
        tinygltf::Model model;
        std::vector<MeshData> meshes;

        bool Load(const char* path);
        void Upload(vk_demo::DVKCommandBuffer* command, std::vector<Mesh*>& output);
    };

    Matrix4x4 NodeTransform(const tinygltf::Node& node);
}
