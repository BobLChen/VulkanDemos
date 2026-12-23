#include "Common/Common.h"
#include "../common/ClassicPanel.h"
#include "../common/DemoLimits.h"
#include "Common/Log.h"

#include "Demo/DVKCommon.h"
#include "../common/ShadowCascades.h"

#include "Math/Vector4.h"
#include "Math/Matrix4x4.h"

#include <vector>

#define SHADOW_TEX_SIZE 2048
#define INSTANCE_COUNT 512
#define GROUND_RADIUS 15000.0f

class IndirectDrawDemo : public DemoBase
{
public:
    IndirectDrawDemo(int32 width, int32 height, const char* title, const std::vector<std::string>& cmdLine)
        : DemoBase(width, height, title, cmdLine)
    {

    }

    virtual ~IndirectDrawDemo()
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

        CreateRenderTarget();
        CreateGUI();
        LoadAssets();
        InitParmas();

        m_Ready = true;

        return true;
    }

    virtual void Exist() override
    {
        DemoBase::Release();

        DestroyRenderTarget();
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

    struct ModelViewProjectionBlock
    {
        Matrix4x4 model;
        Matrix4x4 view;
        Matrix4x4 proj;
    };

    struct CascadeParamBlock
    {
        Matrix4x4 view;
        Vector4   cascadeScale[4];
        Vector4   cascadeOffset[4];
        Matrix4x4 cascadeProj[4];
        Vector4   offset[4];
        Vector4   direction;
        Vector4   bias;
        Vector4   debug;
    };

    void UpdateCascade()
    {
        // The ground and instanced trees are distributed around the origin.
        const Vector4 extent(GROUND_RADIUS, GROUND_RADIUS, GROUND_RADIUS, 0.0f);
        const Vector4 center(0.0f, 0.0f, 0.0f, 1.0f);
        ShadowCascades::Update(m_ViewCamera, m_LightCamera, static_cast<float>(m_ShadowMap->width),
                               m_CascadePartitions, m_CascadeCamera, m_CascadePartitionsFrustum, center, extent);
    }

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

        UpdateCascade();

        SetupCommandBuffers(bufferIndex);

        DemoBase::Present(bufferIndex);
    }

    bool UpdateUI(float time, float delta)
    {
        m_GUI->StartFrame(delta);

        {
            classic::Begin("38   /   Indirect meadow");
            ImGui::Text("Supported:%s", m_VulkanDevice->GetPhysicalFeatures().multiDrawIndirect ? "True" : "False");

            // shadow bias
            ImGui::SliderFloat("Bias", &m_CascadeParam.bias.x, 0.0f, 0.05f, "%.4f");
            ImGui::SliderFloat("Step", &m_CascadeParam.bias.y, 0.0f, 10.0f);
            ImGui::Separator();

            // Cascade
            ImGui::SliderFloat("Level1", &m_CascadePartitions[0], 1.0f, m_CascadePartitions[1] - 1.0f);
            ImGui::SliderFloat("Level2", &m_CascadePartitions[1], m_CascadePartitions[0] + 1.0f, m_CascadePartitions[2] - 1.0f);
            ImGui::SliderFloat("Level3", &m_CascadePartitions[2], m_CascadePartitions[1] + 1.0f, m_CascadePartitions[3] - 1.0f);
            ImGui::SliderFloat("Level4", &m_CascadePartitions[3], m_CascadePartitions[2] + 1.0f, 100.0f);

            bool check = m_CascadeParam.debug.x > 0;
            ImGui::Checkbox("Debug", &check);
            ExerciseOption("Debug", check);
            m_CascadeParam.debug.x = check ? 1.0f : 0.0f;

            ImGui::Separator();

            classic::Stats();
            ImGui::End();
        }

        bool hovered = ImGui::IsAnyWindowHovered() || ImGui::IsAnyItemHovered() || ImGui::IsRootWindowOrAnyChildHovered();

        m_GUI->EndFrame();
        m_GUI->Update();

        return hovered;
    }

    void CreateRenderTarget()
    {
        m_ShadowMap = vk_demo::DVKTexture::CreateRenderTarget(
            m_VulkanDevice,
            PixelFormatToVkFormat(m_DepthFormat, false),
            VK_IMAGE_ASPECT_DEPTH_BIT,
            SHADOW_TEX_SIZE,
            SHADOW_TEX_SIZE,
            VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT
        );

        vk_demo::DVKRenderPassInfo passInfo(m_ShadowMap, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE);
        m_ShadowRTT = vk_demo::DVKRenderTarget::Create(m_VulkanDevice, passInfo);
    }

    void DestroyRenderTarget()
    {
        delete m_ShadowMap;
        delete m_ShadowRTT;
    }

    void LoadAssets()
    {
        vk_demo::DVKCommandBuffer* cmdBuffer = vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool);

        m_Quad = vk_demo::DVKDefaultRes::fullQuad;

        // depth
        m_DepthShader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/38_IndirectDraw/Depth.vert.spv",
            "assets/shaders/38_IndirectDraw/Depth.frag.spv"
        );

        m_DepthMaterial = vk_demo::DVKMaterial::Create(
            m_VulkanDevice,
            m_ShadowRTT,
            m_PipelineCache,
            m_DepthShader
        );
        m_DepthMaterial->pipelineInfo.colorAttachmentCount = 0;
        m_DepthMaterial->PreparePipeline();

        // pcf shadow
        m_PCFShadowShader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/38_IndirectDraw/PCFShadow.vert.spv",
            "assets/shaders/38_IndirectDraw/PCFShadow.frag.spv"
        );

        m_PCFShadowMaterial = vk_demo::DVKMaterial::Create(
            m_VulkanDevice,
            m_RenderPass,
            m_PipelineCache,
            m_PCFShadowShader
        );
        m_PCFShadowMaterial->PreparePipeline();
        m_PCFShadowMaterial->SetTexture("shadowMap", m_ShadowMap);

        // debug
        m_DebugShader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/38_IndirectDraw/Debug.vert.spv",
            "assets/shaders/38_IndirectDraw/Debug.frag.spv"
        );

        m_DebugMaterial = vk_demo::DVKMaterial::Create(
            m_VulkanDevice,
            m_RenderPass,
            m_PipelineCache,
            m_DebugShader
        );

        m_DebugMaterial->PreparePipeline();
        m_DebugMaterial->SetTexture("depthTexture", m_ShadowMap);

        // ground model
        m_GroundModel = vk_demo::DVKModel::LoadFromFile(
            "assets/models/plane_circle.fbx",
            m_VulkanDevice,
            cmdBuffer,
            {
                VertexAttribute::VA_Position,
                VertexAttribute::VA_Color,
                VertexAttribute::VA_Normal
            }
        );
        m_GroundModel->rootNode->localMatrix.AppendScale(Vector3(GROUND_RADIUS, GROUND_RADIUS, GROUND_RADIUS));
        m_GroundModel->rootNode->localMatrix.AppendRotation(270.0f, Vector3::RightVector);
        m_GroundModel->rootNode->localMatrix.AppendTranslation(Vector3(0, -0.0f, 0));

        m_GroundShader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/38_IndirectDraw/Ground.vert.spv",
            "assets/shaders/38_IndirectDraw/Ground.frag.spv"
        );

        m_GroundMaterial = vk_demo::DVKMaterial::Create(
            m_VulkanDevice,
            m_RenderPass,
            m_PipelineCache,
            m_GroundShader
        );
        m_GroundMaterial->PreparePipeline();
        m_GroundMaterial->SetTexture("shadowMap", m_ShadowMap);

        // plants model
        m_PlantsModel = vk_demo::DVKModel::LoadFromFile(
            "assets/models/low_poly_tree.fbx",
            m_VulkanDevice,
            nullptr,
            {
                VertexAttribute::VA_Position,
                VertexAttribute::VA_Color,
                VertexAttribute::VA_Normal
            }
        );

        m_PlantsShader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/38_IndirectDraw/Obj.vert.spv",
            "assets/shaders/38_IndirectDraw/Obj.frag.spv"
        );

        m_PlantsMaterial = vk_demo::DVKMaterial::Create(
            m_VulkanDevice,
            m_RenderPass,
            m_PipelineCache,
            m_PlantsShader
        );
        m_PlantsMaterial->pipelineInfo.rasterizationState.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        m_PlantsMaterial->PreparePipeline();

        // indirect
        std::vector<float> vertices;
        std::vector<float> instanceDatas;
        std::vector<uint32> indices;
        int32 objCount = 0;
        uint64 vertexBase = 0;
        m_IndirectCommands.clear();

        std::vector<Vector4> instancePositions(INSTANCE_COUNT);
        std::vector<Quat> instanceRotations(INSTANCE_COUNT);
        std::vector<float> instanceScales(INSTANCE_COUNT);
        for (int32 i = 0; i < INSTANCE_COUNT; ++i)
        {
            float radius = MMath::FRandRange(0.0f, GROUND_RADIUS);
            float angle  = MMath::FRandRange(-PI, PI);

            Matrix4x4 matrix;
            matrix.AppendRotation(MMath::RandRange(0.0f, 360.0f), Vector3::UpVector);
            matrix.AppendTranslation(Vector3(MMath::Sin(angle) * radius, 0.0f, MMath::Cos(angle) * radius));

            Quat quat   = matrix.ToQuat();
            Vector3 pos = matrix.GetOrigin();
            float dx = (+0.5f) * ( pos.x * quat.w + pos.y * quat.z - pos.z * quat.y);
            float dy = (+0.5f) * (-pos.x * quat.z + pos.y * quat.w + pos.z * quat.x);
            float dz = (+0.5f) * ( pos.x * quat.y - pos.y * quat.x + pos.z * quat.w);
            float dw = (-0.5f) * ( pos.x * quat.x + pos.y * quat.y + pos.z * quat.z);

            float scale = 10.0f + MMath::FRandRange(0.0f, 5.0f);

            instancePositions[i] = Vector4(dx, dy, dz, dw);
            instanceRotations[i] = quat;
            instanceScales[i]    = scale;
        }

        // 准备Buffer
        for (int32 i = 0; i < m_PlantsModel->meshes.size(); ++i)
        {
            for (int32 p = 0; p < m_PlantsModel->meshes[i]->primitives.size(); ++p)
            {
                vk_demo::DVKPrimitive* primitive = m_PlantsModel->meshes[i]->primitives[p];

                // vertices
                for (int32 n = 0; n < primitive->vertices.size(); ++n)
                {
                    vertices.push_back(primitive->vertices[n]);
                }

                // indices
                for (int32 n = 0; n < primitive->indices.size(); ++n)
                {
                    indices.push_back(primitive->indices[n]);
                }

                // instance
                for (int32 n = 0; n < INSTANCE_COUNT; ++n)
                {
                    Quat quat   = instanceRotations[n];
                    Vector4 pos = instancePositions[n];

                    instanceDatas.push_back(quat.x);
                    instanceDatas.push_back(quat.y);
                    instanceDatas.push_back(quat.z);
                    instanceDatas.push_back(quat.w);

                    instanceDatas.push_back(pos.x);
                    instanceDatas.push_back(pos.y);
                    instanceDatas.push_back(pos.z);
                    instanceDatas.push_back(pos.w);

                    instanceDatas.push_back(instanceScales[n]);
                    instanceDatas.push_back(static_cast<float>(i));
                }

                VkDrawIndexedIndirectCommand indirectCommand = {};
                indirectCommand.instanceCount = INSTANCE_COUNT;
                indirectCommand.firstInstance = INSTANCE_COUNT * objCount;
                // Index entries and unique vertices advance by different counts.
                indirectCommand.firstIndex = demo::CheckedUint32(indices.size() - primitive->indices.size());
                indirectCommand.indexCount = demo::CheckedUint32(primitive->indices.size());
                indirectCommand.vertexOffset = demo::CheckedInt32(vertexBase);
                m_IndirectCommands.push_back(indirectCommand);

                objCount += 1;
                vertexBase += primitive->vertexCount;
            }
        }

        // 创建上传Buffer
        {
            vk_demo::DVKBuffer* instanceStagingBuffer = vk_demo::DVKBuffer::CreateBuffer(
                m_VulkanDevice,
                VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                instanceDatas.size() * sizeof(float),
                instanceDatas.data()
            );

            vk_demo::DVKBuffer* vertStagingBuffer = vk_demo::DVKBuffer::CreateBuffer(
                m_VulkanDevice,
                VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                vertices.size() * sizeof(float),
                vertices.data()
            );

            vk_demo::DVKBuffer* indexStagingBuffer = vk_demo::DVKBuffer::CreateBuffer(
                m_VulkanDevice,
                VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                indices.size() * sizeof(uint32),
                indices.data()
            );

            vk_demo::DVKBuffer* cmdStagingBuffer = vk_demo::DVKBuffer::CreateBuffer(
                m_VulkanDevice,
                VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                m_IndirectCommands.size() * sizeof(VkDrawIndexedIndirectCommand),
                m_IndirectCommands.data()
            );

            m_IndirectVertexBuffer = vk_demo::DVKBuffer::CreateBuffer(
                m_VulkanDevice,
                VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                vertStagingBuffer->size
            );

            m_IndirectInstanceBuffer = vk_demo::DVKBuffer::CreateBuffer(
                m_VulkanDevice,
                VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                instanceStagingBuffer->size
            );

            m_IndirectIndexBuffer = vk_demo::DVKBuffer::CreateBuffer(
                m_VulkanDevice,
                VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                indexStagingBuffer->size
            );

            m_IndirectCmdBuffer = vk_demo::DVKBuffer::CreateBuffer(
                m_VulkanDevice,
                VK_BUFFER_USAGE_INDIRECT_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT,
                cmdStagingBuffer->size
            );

            cmdBuffer->Begin();

            VkBufferCopy copyRegion = {};

            copyRegion.size = vertices.size() * sizeof(float);
            vkCmdCopyBuffer(cmdBuffer->cmdBuffer, vertStagingBuffer->buffer, m_IndirectVertexBuffer->buffer, 1, &copyRegion);

            copyRegion.size = instanceDatas.size() * sizeof(float);
            vkCmdCopyBuffer(cmdBuffer->cmdBuffer, instanceStagingBuffer->buffer, m_IndirectInstanceBuffer->buffer, 1, &copyRegion);

            copyRegion.size = indices.size() * sizeof(uint32),
            vkCmdCopyBuffer(cmdBuffer->cmdBuffer, indexStagingBuffer->buffer, m_IndirectIndexBuffer->buffer, 1, &copyRegion);

            copyRegion.size = m_IndirectCommands.size() * sizeof(VkDrawIndexedIndirectCommand);
            vkCmdCopyBuffer(cmdBuffer->cmdBuffer, cmdStagingBuffer->buffer, m_IndirectCmdBuffer->buffer, 1, &copyRegion);

            cmdBuffer->End();
            cmdBuffer->Submit();

            delete vertStagingBuffer;
            delete instanceStagingBuffer;
            delete indexStagingBuffer;
            delete cmdStagingBuffer;
        }

        delete cmdBuffer;
    }

    void DestroyAssets()
    {
        delete m_DepthShader;
        delete m_DepthMaterial;

        delete m_DebugMaterial;
        delete m_DebugShader;

        delete m_PCFShadowShader;
        delete m_PCFShadowMaterial;

        delete m_PlantsModel;
        delete m_PlantsShader;
        delete m_PlantsMaterial;

        delete m_IndirectCmdBuffer;
        delete m_IndirectVertexBuffer;
        delete m_IndirectInstanceBuffer;
        delete m_IndirectIndexBuffer;

        delete m_GroundModel;
        delete m_GroundShader;
        delete m_GroundMaterial;
    }

    void RenderPlantsDepth(VkCommandBuffer commandBuffer)
    {
        float half = SHADOW_TEX_SIZE * 0.5f;

        VkViewport viewport = {};
        viewport.x        = 0;
        viewport.y        = half;
        viewport.width    = half;
        viewport.height   = half * -1;
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;

        VkRect2D scissor = {};
        scissor.offset.x = 0;
        scissor.offset.y = 0;
        scissor.extent.width  = static_cast<uint32>(half);
        scissor.extent.height = static_cast<uint32>(half);

        m_ShadowRTT->BeginRenderPass(commandBuffer);
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_DepthMaterial->GetPipeline());
        m_DepthMaterial->BeginFrame();

        Vector2 offsets[4] = {
            Vector2(0,    half),
            Vector2(half, half),
            Vector2(0,    half * 2),
            Vector2(half, half * 2)
        };

        for (int32 cascade = 0; cascade < 4; ++cascade)
        {
            viewport.x = offsets[cascade].x;
            viewport.y = offsets[cascade].y;
            scissor.offset.x = static_cast<int32>(offsets[cascade].x);
            scissor.offset.y = static_cast<int32>(offsets[cascade].y - half);

            vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
            vkCmdSetScissor(commandBuffer,  0, 1, &scissor);

            m_MVPParam.model.SetIdentity();
            m_MVPParam.view = m_CascadeCamera[cascade].GetView();
            m_MVPParam.proj = m_CascadeCamera[cascade].GetProjection();

            m_DepthMaterial->BeginObject();
            m_DepthMaterial->SetLocalUniform("uboMVP", &m_MVPParam, sizeof(ModelViewProjectionBlock));
            m_DepthMaterial->EndObject();
            m_DepthMaterial->BindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, cascade);

            VkDeviceSize offsets[1] = { 0 };
            vkCmdBindVertexBuffers(commandBuffer, 0, 1, &(m_IndirectVertexBuffer->buffer), offsets);
            vkCmdBindVertexBuffers(commandBuffer, 1, 1, &(m_IndirectInstanceBuffer->buffer), offsets);
            vkCmdBindIndexBuffer(commandBuffer, m_IndirectIndexBuffer->buffer, 0, VK_INDEX_TYPE_UINT32);

            if (m_VulkanDevice->GetPhysicalFeatures().multiDrawIndirect)
            {
                vkCmdDrawIndexedIndirect(commandBuffer, m_IndirectCmdBuffer->buffer, 0, demo::CheckedUint32(m_IndirectCommands.size()), sizeof(VkDrawIndexedIndirectCommand));
            }
            else
            {
                for (int32 i = 0; i < m_IndirectCommands.size(); ++i)
                {
                    vkCmdDrawIndexedIndirect(commandBuffer, m_IndirectCmdBuffer->buffer, i * sizeof(VkDrawIndexedIndirectCommand), 1, sizeof(VkDrawIndexedIndirectCommand));
                }
            }
        }

        m_DepthMaterial->EndFrame();
        m_ShadowRTT->EndRenderPass(commandBuffer);
    }

    void RenderGround(VkCommandBuffer commandBuffer)
    {
        m_CascadeParam.view = m_LightCamera.GetView();
        m_CascadeParam.direction = m_LightCamera.GetTransform().GetForward() * -1;

        Matrix4x4 textureScale;
        textureScale.AppendScale(Vector3(0.5f, -0.5f, 1.0f));
        textureScale.AppendTranslation(Vector3(0.5f, 0.5f, 0.0f));
        for (int32 i = 0; i < 4; ++i)
        {
            Matrix4x4 shadowTextre;
            shadowTextre.Append(m_CascadeCamera[i].GetProjection());
            shadowTextre.Append(textureScale);

            m_CascadeParam.cascadeScale[i].x = shadowTextre.m[0][0];
            m_CascadeParam.cascadeScale[i].y = shadowTextre.m[1][1];
            m_CascadeParam.cascadeScale[i].z = shadowTextre.m[2][2];
            m_CascadeParam.cascadeScale[i].w = 1.0f;

            m_CascadeParam.cascadeOffset[i].x = shadowTextre.m[3][0];
            m_CascadeParam.cascadeOffset[i].y = shadowTextre.m[3][1];
            m_CascadeParam.cascadeOffset[i].z = shadowTextre.m[3][2];
            m_CascadeParam.cascadeOffset[i].w = 0;

            m_CascadeParam.cascadeProj[i] = m_CascadeCamera[i].GetProjection();
        }

        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_GroundMaterial->GetPipeline());
        m_GroundMaterial->BeginFrame();

        for (int32 j = 0; j < m_GroundModel->meshes.size(); ++j)
        {
            m_MVPParam.model = m_GroundModel->meshes[j]->linkNode->GetGlobalMatrix();
            m_MVPParam.view  = m_ViewCamera.GetView();
            m_MVPParam.proj  = m_ViewCamera.GetProjection();

            m_GroundMaterial->BeginObject();
            m_GroundMaterial->SetLocalUniform("uboMVP",      &m_MVPParam,         sizeof(ModelViewProjectionBlock));
            m_GroundMaterial->SetLocalUniform("lightMVP",    &m_CascadeParam,     sizeof(CascadeParamBlock));
            m_GroundMaterial->EndObject();

            m_GroundMaterial->BindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, j);
            m_GroundModel->meshes[j]->BindDrawCmd(commandBuffer);
        }

        m_GroundMaterial->EndFrame();
    }

    void RenderPlants(VkCommandBuffer commandBuffer)
    {
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_PlantsMaterial->GetPipeline());
        m_PlantsMaterial->BeginFrame();

        m_MVPParam.model.SetIdentity();
        m_MVPParam.view = m_ViewCamera.GetView();
        m_MVPParam.proj = m_ViewCamera.GetProjection();

        m_PlantsMaterial->BeginObject();
        m_PlantsMaterial->SetLocalUniform("uboMVP", &m_MVPParam, sizeof(ModelViewProjectionBlock));
        m_PlantsMaterial->EndObject();

        m_PlantsMaterial->BindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, 0);

        VkDeviceSize offsets[1] = { 0 };
        vkCmdBindVertexBuffers(commandBuffer, 0, 1, &(m_IndirectVertexBuffer->buffer), offsets);
        vkCmdBindVertexBuffers(commandBuffer, 1, 1, &(m_IndirectInstanceBuffer->buffer), offsets);
        vkCmdBindIndexBuffer(commandBuffer, m_IndirectIndexBuffer->buffer, 0, VK_INDEX_TYPE_UINT32);

        if (m_VulkanDevice->GetPhysicalFeatures().multiDrawIndirect)
        {
            vkCmdDrawIndexedIndirect(commandBuffer, m_IndirectCmdBuffer->buffer, 0, demo::CheckedUint32(m_IndirectCommands.size()), sizeof(VkDrawIndexedIndirectCommand));
        }
        else
        {
            for (int32 i = 0; i < m_IndirectCommands.size(); ++i)
            {
                vkCmdDrawIndexedIndirect(commandBuffer, m_IndirectCmdBuffer->buffer, i * sizeof(VkDrawIndexedIndirectCommand), 1, sizeof(VkDrawIndexedIndirectCommand));
            }
        }

        m_PlantsMaterial->EndFrame();
    }

    void BeginMainPass(VkCommandBuffer commandBuffer, int32 backBufferIndex)
    {
        VkClearValue clearValues[2];
        clearValues[0].color        = {
            { 0.27f, 0.56f, 0.72f, 1.0f }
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

        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer,  0, 1, &scissor);
    }

    void RenderDebug(VkCommandBuffer commandBuffer)
    {
        VkViewport viewport = {};
        viewport.x        = m_FrameWidth * 0.75f;
        viewport.y        = m_FrameHeight * 0.25f;
        viewport.width    = m_FrameWidth * 0.25f;
        viewport.height   = -(float)m_FrameHeight * 0.25f;    // flip y axis
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;

        VkRect2D scissor = {};
        scissor.offset.x = m_FrameWidth * 3 / 4;
        scissor.offset.y = 0;
        scissor.extent.width  = m_FrameWidth / 4;
        scissor.extent.height = m_FrameHeight / 4;

        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer,  0, 1, &scissor);

        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_DebugMaterial->GetPipeline());
        m_DebugMaterial->BindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, 0);
        m_Quad->meshes[0]->BindDrawCmd(commandBuffer);
    }

    void SetupCommandBuffers(int32 backBufferIndex)
    {
        VkCommandBuffer commandBuffer = m_CommandBuffers[backBufferIndex];

        VkCommandBufferBeginInfo cmdBeginInfo;
        ZeroVulkanStruct(cmdBeginInfo, VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO);
        VERIFYVULKANRESULT(vkBeginCommandBuffer(commandBuffer, &cmdBeginInfo));

        // render target pass
        RenderPlantsDepth(commandBuffer);

        // second pass
        BeginMainPass(commandBuffer, backBufferIndex);

        RenderPlants(commandBuffer);
        RenderGround(commandBuffer);
        RenderDebug(commandBuffer);

        m_GUI->BindDrawCmd(commandBuffer, m_RenderPass);

        vkCmdEndRenderPass(commandBuffer);
        VERIFYVULKANRESULT(vkEndCommandBuffer(commandBuffer));
    }

    void InitParmas()
    {
        m_ViewCamera.SetRotation(Vector3(23, 80, 0));
        m_ViewCamera.SetPosition(-10710, 2860, -2154);
        m_ViewCamera.Perspective(PI / 4, (float)GetWidth(), (float)GetHeight(), 1.0f, 100000.0f);

        m_LightCamera.SetPosition(-30000.0f, 25000.0f, -5000.0f);
        m_LightCamera.LookAt(0, 0, 0);
        m_LightCamera.Perspective(PI / 4, SHADOW_TEX_SIZE, SHADOW_TEX_SIZE, 10000.0f, 500000.0f);

        m_CascadeParam.bias.x = 0.0005f;
        m_CascadeParam.bias.y = 1.0f;
        m_CascadeParam.bias.z = 0.5f;
        m_CascadeParam.bias.w = 0.5f;

        m_CascadeParam.debug.x = 0;
        m_CascadeParam.debug.y = 0;
        m_CascadeParam.debug.z = 0;
        m_CascadeParam.debug.w = 0;

        m_CascadeParam.offset[0].Set(0.0f, 0.0f, 0.0f, 0.0f);
        m_CascadeParam.offset[1].Set(0.5f, 0.0f, 0.0f, 0.0f);
        m_CascadeParam.offset[2].Set(0.0f, 0.5f, 0.0f, 0.0f);
        m_CascadeParam.offset[3].Set(0.5f, 0.5f, 0.0f, 0.0f);

        m_CascadePartitions[0] = 4.0f;
        m_CascadePartitions[1] = 8.0f;
        m_CascadePartitions[2] = 12.0f;
        m_CascadePartitions[3] = 25.0f;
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

    typedef std::vector<vk_demo::DVKTexture*>           TextureArray;
    typedef std::vector<vk_demo::DVKMaterial*>          MaterialArray;
    typedef std::vector<std::vector<vk_demo::DVKMesh*>> MatMeshArray;
    typedef std::vector<VkDrawIndexedIndirectCommand>   IndirectCommandArray;

    bool                        m_Ready = false;

    // Debug
    vk_demo::DVKModel*          m_Quad = nullptr;
    vk_demo::DVKMaterial*       m_DebugMaterial;
    vk_demo::DVKShader*         m_DebugShader;

    // depth
    vk_demo::DVKShader*         m_DepthShader = nullptr;
    vk_demo::DVKMaterial*       m_DepthMaterial = nullptr;

    vk_demo::DVKShader*         m_PCFShadowShader = nullptr;
    vk_demo::DVKMaterial*       m_PCFShadowMaterial = nullptr;

    // shadow map
    vk_demo::DVKRenderTarget*   m_ShadowRTT = nullptr;
    vk_demo::DVKTexture*        m_ShadowMap = nullptr;

    // cascade
    float                       m_CascadePartitionsFrustum[4];
    vk_demo::DVKCamera          m_CascadeCamera[4];
    float                       m_CascadePartitions[4];

    // light camera
    vk_demo::DVKCamera          m_LightCamera;

    // plants
    vk_demo::DVKModel*          m_PlantsModel = nullptr;
    vk_demo::DVKShader*         m_PlantsShader = nullptr;
    vk_demo::DVKMaterial*       m_PlantsMaterial = nullptr;

    IndirectCommandArray        m_IndirectCommands;
    vk_demo::DVKBuffer*         m_IndirectCmdBuffer = nullptr;
    vk_demo::DVKBuffer*         m_IndirectVertexBuffer = nullptr;
    vk_demo::DVKBuffer*         m_IndirectInstanceBuffer = nullptr;
    vk_demo::DVKBuffer*         m_IndirectIndexBuffer = nullptr;

    // ground
    vk_demo::DVKModel*          m_GroundModel = nullptr;
    vk_demo::DVKShader*         m_GroundShader = nullptr;
    vk_demo::DVKMaterial*       m_GroundMaterial = nullptr;

    // view
    vk_demo::DVKCamera          m_ViewCamera;

    // params
    ModelViewProjectionBlock    m_MVPParam;
    CascadeParamBlock           m_CascadeParam;

    ImageGUIContext*            m_GUI = nullptr;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<IndirectDrawDemo>(1400, 900, "IndirectDrawDemo", cmdLine);
}
