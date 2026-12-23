#include "Common/Common.h"
#include "../common/ClassicPanel.h"
#include "../common/ClassicBackdrop.h"
#include "Common/Log.h"

#include "Demo/DVKCommon.h"

#include "Math/Vector4.h"
#include "Math/Matrix4x4.h"

#include "meshoptimizer.h"
#include "../common/DemoLimits.h"

#include <vector>

#define LOD_GROUP_SIZE 15

struct LodGroup
{
    uint32 start;
    uint32 count;
};

struct ModelViewProjectionBlock
{
    Matrix4x4 model;
    Matrix4x4 view;
    Matrix4x4 proj;
};

class MeshLodDemo : public DemoBase
{
    classic::Backdrop m_Backdrop;

public:
    MeshLodDemo(int32 width, int32 height, const char* title, const std::vector<std::string>& cmdLine)
        : DemoBase(width, height, title, cmdLine)
    {

    }

    virtual ~MeshLodDemo()
    {

    }

    virtual bool PreInit() override
    {
        return true;
    }

    virtual bool Init() override
    {
        DemoBase::Setup();
        DemoBase::Prepare();
        m_Backdrop.Init(m_VulkanDevice, m_RenderPass, m_PipelineCache);

        CreateGUI();
        InitParmas();
        LoadAssets();

        m_Ready = true;

        return true;
    }

    virtual void Exist() override
    {
        m_Backdrop.Destroy();
        DemoBase::Release();

        DestroyAssets();
        DestroyGUI();
    }

    virtual void Loop(float time, float delta) override
    {
        if (!m_Ready)
        {
            return;
        }
        Draw(time, delta);
    }

private:

    void Draw(float time, float delta)
    {
        int32 bufferIndex;
        if (!AcquireBackbufferIndex(bufferIndex)) {
            return;
        }

        bool hovered = UpdateUI(time, delta);

        if (!hovered)
        {
            m_ViewCamera.Update(time, delta);
        }

        SetupCommandBuffers(bufferIndex);

        DemoBase::Present(bufferIndex);
    }

    bool UpdateUI(float time, float delta)
    {
        m_GUI->StartFrame(delta);

        {
            classic::Begin("72   /   Mesh detail");

            int32 totalCount = m_IndexBuffer->indexCount;

            ImGui::SliderInt("LOD", &m_LodIndex, 0, LOD_GROUP_SIZE - 1);
            ExerciseOption("LOD", m_LodIndex, LOD_GROUP_SIZE);
            ImGui::Text("Tri:%u\n", m_LodGroups[m_LodIndex].count / 3);

            classic::Stats();
            ImGui::End();
        }

        bool hovered = ImGui::IsAnyWindowHovered() || ImGui::IsAnyItemHovered() || ImGui::IsRootWindowOrAnyChildHovered();

        m_GUI->EndFrame();
        m_GUI->Update();

        return hovered;
    }

    void ProcessMesh(vk_demo::DVKCommandBuffer* cmdBuffer)
    {
        const uint32 VertexStride = 6;

        std::vector<float> tempVertices;
        std::vector<uint32> tempIndices;

        for (int32 m = 0; m < m_Model->meshes.size(); ++m)
        {
            vk_demo::DVKMesh* mesh = m_Model->meshes[m];
            for (int32 p = 0; p < mesh->primitives.size(); ++p)
            {
                vk_demo::DVKPrimitive* primitive = mesh->primitives[p];
                const uint32 indexStart = demo::CheckedUint32(tempVertices.size() / VertexStride);

                for (int32 i = 0; i < primitive->vertices.size(); ++i)
                {
                    tempVertices.push_back(primitive->vertices[i]);
                }

                for (int32 i = 0; i < primitive->indices.size(); ++i)
                {
                    tempIndices.push_back(primitive->indices[i] + indexStart);
                }
            }
        }

        // Indexing
        std::vector<uint32> remap;
        remap.resize(tempVertices.size() / VertexStride);
        size_t totalVertices = meshopt_generateVertexRemap(
            remap.data(),
            tempIndices.data(),
            tempIndices.size(),
            tempVertices.data(),
            tempVertices.size() / VertexStride,
            sizeof(float) * VertexStride
        );

        std::vector<uint32> indices;
        indices.resize(tempIndices.size());
        meshopt_remapIndexBuffer(
            indices.data(),
            tempIndices.data(),
            tempIndices.size(),
            remap.data()
        );

        std::vector<float> vertices;
        vertices.resize(totalVertices * VertexStride);
        meshopt_remapVertexBuffer(
            vertices.data(),
            tempVertices.data(),
            tempVertices.size() / VertexStride,
            sizeof(float) * VertexStride,
            remap.data()
        );

        // Vertex cache optimization
        meshopt_optimizeVertexCache(
            indices.data(),
            indices.data(),
            indices.size(),
            vertices.size() / VertexStride
        );

        // Overdraw optimization
        meshopt_optimizeOverdraw(
            indices.data(),
            indices.data(),
            indices.size(),
            vertices.data(),
            vertices.size() / VertexStride,
            sizeof(float) * VertexStride,
            3.0f
        );

        // Vertex fetch optimization
        meshopt_optimizeVertexFetch(
            vertices.data(),
            indices.data(),
            indices.size(),
            vertices.data(),
            vertices.size() / VertexStride,
            sizeof(float) * VertexStride
        );

        // Simplification
        const uint32 indexCount = demo::CheckedUint32(indices.size());
        m_LodGroups[0].start = 0;
        m_LodGroups[0].count = indexCount;
        for (int lodIdx = 1; lodIdx < LOD_GROUP_SIZE; ++lodIdx)
        {
            const size_t targetTriangles = (indexCount / 3ull) * (LOD_GROUP_SIZE - lodIdx) / LOD_GROUP_SIZE;
            const size_t lodIndexCount = targetTriangles * 3;
            std::vector<uint32> lodIndices(lodIndexCount);
            const size_t realCount = meshopt_simplifySloppy(
                lodIndices.data(),
                indices.data(),
                indexCount,
                vertices.data(),
                vertices.size() / VertexStride,
                sizeof(float) * VertexStride,
                lodIndexCount
            );
            if (realCount == 0)
            {
                m_LodGroups[lodIdx] = m_LodGroups[lodIdx - 1];
                continue;
            }
            m_LodGroups[lodIdx].start = demo::CheckedUint32(indices.size());
            m_LodGroups[lodIdx].count = demo::CheckedUint32(realCount);
            indices.insert(indices.end(), lodIndices.begin(), lodIndices.begin() + realCount);
        }

        m_VertexBuffer = vk_demo::DVKVertexBuffer::Create(m_VulkanDevice, cmdBuffer, vertices, { VertexAttribute::VA_Position, VertexAttribute::VA_Normal });
        m_IndexBuffer  = vk_demo::DVKIndexBuffer::Create(m_VulkanDevice, cmdBuffer, indices);
    }

    void LoadAssets()
    {
        vk_demo::DVKCommandBuffer* cmdBuffer = vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool);

        m_Model = vk_demo::DVKModel::LoadFromFile(
            "assets/models/suzanne.obj",
            m_VulkanDevice,
            cmdBuffer,
            {
                VertexAttribute::VA_Position,
                VertexAttribute::VA_Normal
            }
        );

        m_Shader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/72_MeshLOD/obj.vert.spv",
            "assets/shaders/72_MeshLOD/obj.frag.spv",
            nullptr
        );

        m_Material = vk_demo::DVKMaterial::Create(
            m_VulkanDevice,
            m_RenderPass,
            m_PipelineCache,
            m_Shader
        );
        m_Material->PreparePipeline();

        ProcessMesh(cmdBuffer);

        delete cmdBuffer;
    }

    void DestroyAssets()
    {
        delete m_Model;

        delete m_Material;
        delete m_Shader;

        delete m_VertexBuffer;
        delete m_IndexBuffer;
    }

    void SetupCommandBuffers(int32 backBufferIndex)
    {
        VkViewport viewport = {};
        viewport.x        = 0;
        viewport.y        = static_cast<float>(m_FrameHeight);
        viewport.width    = static_cast<float>(m_FrameWidth);
        viewport.height   = -(float)m_FrameHeight;    // flip y axis
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;

        VkRect2D scissor = {};
        scissor.extent.width  = m_FrameWidth;
        scissor.extent.height = m_FrameHeight;
        scissor.offset.x = 0;
        scissor.offset.y = 0;

        VkCommandBuffer commandBuffer = m_CommandBuffers[backBufferIndex];

        VkCommandBufferBeginInfo cmdBeginInfo;
        ZeroVulkanStruct(cmdBeginInfo, VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO);
        VERIFYVULKANRESULT(vkBeginCommandBuffer(commandBuffer, &cmdBeginInfo));

        VkClearValue clearValues[2];
        clearValues[0].color        = {
            { 0.016f, 0.035f, 0.075f, 1.0f }
        };
        clearValues[1].depthStencil = { 1.0f, 0 };

        VkRenderPassBeginInfo renderPassBeginInfo;
        ZeroVulkanStruct(renderPassBeginInfo, VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO);
        renderPassBeginInfo.renderPass               = m_RenderPass;
        renderPassBeginInfo.framebuffer              = m_FrameBuffers[backBufferIndex];
        renderPassBeginInfo.clearValueCount          = 2;
        renderPassBeginInfo.pClearValues             = clearValues;
        renderPassBeginInfo.renderArea.offset.x      = 0;
        renderPassBeginInfo.renderArea.offset.y      = 0;
        renderPassBeginInfo.renderArea.extent.width  = m_FrameWidth;
        renderPassBeginInfo.renderArea.extent.height = m_FrameHeight;
        vkCmdBeginRenderPass(commandBuffer, &renderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);
        m_Backdrop.Draw(commandBuffer, renderPassBeginInfo.renderArea, 72);

        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer,  0, 1, &scissor);

        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Material->GetPipeline());
        m_Material->BeginFrame();
        m_MVPParam.model.SetIdentity();
        m_MVPParam.model.RotateY(180);
        m_MVPParam.view  = m_ViewCamera.GetView();
        m_MVPParam.proj  = m_ViewCamera.GetProjection();

        m_Material->BeginObject();
        m_Material->SetLocalUniform("uboMVP",      &m_MVPParam,         sizeof(ModelViewProjectionBlock));
        m_Material->EndObject();

        m_Material->BindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, 0);

        const uint32 indexCount = m_LodGroups[m_LodIndex].count;
        const uint32 indexStart = m_LodGroups[m_LodIndex].start;

        vkCmdBindVertexBuffers(commandBuffer, 0, 1, &(m_VertexBuffer->dvkBuffer->buffer), &(m_VertexBuffer->offset));
        vkCmdBindIndexBuffer(commandBuffer, m_IndexBuffer->dvkBuffer->buffer, 0, m_IndexBuffer->indexType);
        vkCmdDrawIndexed(commandBuffer, indexCount, 1, indexStart, 0, 0);

        m_Material->EndFrame();

        m_GUI->BindDrawCmd(commandBuffer, m_RenderPass);
        vkCmdEndRenderPass(commandBuffer);
        VERIFYVULKANRESULT(vkEndCommandBuffer(commandBuffer));
    }

    void InitParmas()
    {
        m_ViewCamera.SetPosition(0, 0, -37.0f);
        m_ViewCamera.LookAt(0, 0, 0);
        m_ViewCamera.Perspective(PI / 4, (float)GetWidth(), (float)GetHeight(), 1.0f, 500.0f);
    }

    void CreateGUI()
    {
        m_GUI = new ImageGUIContext();
        m_GUI->Init("assets/fonts/Ubuntu-Regular.ttf");
        classic::Theme();
    }

    void DestroyGUI()
    {
        m_GUI->Destroy();
        delete m_GUI;
    }

private:

    bool                            m_Ready = false;

    vk_demo::DVKModel*              m_Model = nullptr;
    vk_demo::DVKMaterial*           m_Material = nullptr;
    vk_demo::DVKShader*             m_Shader = nullptr;

    vk_demo::DVKCamera              m_ViewCamera;
    ModelViewProjectionBlock        m_MVPParam;

    LodGroup                        m_LodGroups[LOD_GROUP_SIZE];
    int32                           m_LodIndex = 0;
    vk_demo::DVKVertexBuffer*       m_VertexBuffer = nullptr;
    vk_demo::DVKIndexBuffer*        m_IndexBuffer = nullptr;

    ImageGUIContext*                m_GUI = nullptr;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<MeshLodDemo>(1400, 900, "MeshLodDemo", cmdLine);
}
