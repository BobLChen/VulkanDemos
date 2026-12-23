#include "Common/Common.h"
#include "../common/ClassicPanel.h"
#include "../common/ClassicBackdrop.h"
#include "../common/DemoLimits.h"
#include "Common/Log.h"

#include "Demo/DVKCommon.h"
#include "../common/ShadowCascades.h"

#include "Math/Vector4.h"
#include "Math/Matrix4x4.h"

#include <vector>

#define SHADOW_TEX_SIZE 1024

class CascadedShadowDemo : public DemoBase
{
    classic::Backdrop m_Backdrop;

public:
    CascadedShadowDemo(int32 width, int32 height, const char* title, const std::vector<std::string>& cmdLine)
        : DemoBase(width, height, title, cmdLine)
    {

    }

    virtual ~CascadedShadowDemo()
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

        CreateRenderTarget();
        CreateGUI();
        LoadAssets();
        InitParmas();

        m_Ready = true;

        return true;
    }

    virtual void Exist() override
    {
        m_Backdrop.Destroy();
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
        const auto bounds = m_ModelScene->rootNode->GetBounds();
        const Vector4 extent((bounds.max - bounds.min) * 0.5f, 0.0f);
        const Vector4 center(bounds.min + extent, 1.0f);
        ShadowCascades::Update(m_ViewCamera, m_LightCamera, static_cast<float>(m_ShadowMap->width),
                               m_CascadePartitions, m_CascadeCamera, m_CascadePartitionsFrustum, center, extent);
    }

    vk_demo::DVKCamera* GetActiveCamera()
    {
        vk_demo::DVKCamera* activeCamera = nullptr;
        if (m_CameraIndex == 0)
        {
            activeCamera = &m_ViewCamera;
        }
        else if (m_CameraIndex == 1)
        {
            activeCamera = &m_LightCamera;
        }
        else
        {
            activeCamera = &(m_CascadeCamera[m_CameraIndex - 2]);
        }
        return activeCamera;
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
            GetActiveCamera()->Update(time, delta);
        }

        UpdateCascade();
        SetupCommandBuffers(bufferIndex);

        DemoBase::Present(bufferIndex);
    }

    bool UpdateUI(float time, float delta)
    {
        m_GUI->StartFrame(delta);

        {
            classic::Begin("37   /   Shadow cascades");

            // shadow bias
            ImGui::Combo("Shadow", &m_SelectedShadow, m_ShadowNames.data(), demo::CheckedInt32(m_ShadowNames.size()));
            ExerciseOption("Shadow", m_SelectedShadow, demo::CheckedInt32(m_ShadowNames.size()));
            ImGui::SliderFloat("Bias", &m_CascadeParam.bias.x, 0.0f, 0.05f, "%.4f");
            if (m_SelectedShadow != 0)
            {
                ImGui::SliderFloat("Step", &m_CascadeParam.bias.y, 0.0f, 10.0f);
            }

            ImGui::Separator();

            // Light Camera
            ImGui::Combo("Camera", &m_CameraIndex, m_CameraNames.data(), demo::CheckedInt32(m_CameraNames.size()));
            ExerciseOption("Camera", m_CameraIndex, demo::CheckedInt32(m_CameraNames.size()));

            ImGui::Separator();

            // Cascade

            ImGui::SliderFloat("Level1", &m_CascadePartitions[0], 1.0f, m_CascadePartitions[1] - 1.0f);
            ImGui::SliderFloat("Level2", &m_CascadePartitions[1], m_CascadePartitions[0] + 1.0f, m_CascadePartitions[2] - 1.0f);
            ImGui::SliderFloat("Level3", &m_CascadePartitions[2], m_CascadePartitions[1] + 1.0f, m_CascadePartitions[3] - 1.0f);
            ImGui::SliderFloat("Level4", &m_CascadePartitions[3], m_CascadePartitions[2] + 1.0f, 100.0f);

            ImGui::Separator();

            bool check = m_CascadeParam.debug.x > 0;
            ImGui::Checkbox("Debug", &check);
            ExerciseOption("Debug", check);
            m_CascadeParam.debug.x = check ? 1.0f : 0.0f;

            ImGui::Separator();

            ImGui::Text("ShadowMap:%dx%d", m_ShadowMap->width, m_ShadowMap->height);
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
        delete m_ShadowRTT;
    }

    void LoadAssets()
    {
        vk_demo::DVKCommandBuffer* cmdBuffer = vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool);

        m_Quad = vk_demo::DVKDefaultRes::fullQuad;

        // room model
        m_ModelScene = vk_demo::DVKModel::LoadFromFile(
            "assets/models/simplify_BOTI_Dreamsong_Bridge1.fbx",
            m_VulkanDevice,
            cmdBuffer,
            {
                VertexAttribute::VA_Position,
                VertexAttribute::VA_Normal
            }
        );

        // depth
        m_DepthShader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/37_CascadedShadow/Depth.vert.spv",
            "assets/shaders/37_CascadedShadow/Depth.frag.spv"
        );

        m_DepthMaterial = vk_demo::DVKMaterial::Create(
            m_VulkanDevice,
            m_ShadowRTT,
            m_PipelineCache,
            m_DepthShader
        );
        m_DepthMaterial->pipelineInfo.colorAttachmentCount = 0;
        m_DepthMaterial->PreparePipeline();

        // simple shadow
        m_SimpleShadowShader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/37_CascadedShadow/SimpleShadow.vert.spv",
            "assets/shaders/37_CascadedShadow/SimpleShadow.frag.spv"
        );

        m_SimpleShadowMaterial = vk_demo::DVKMaterial::Create(
            m_VulkanDevice,
            m_RenderPass,
            m_PipelineCache,
            m_SimpleShadowShader
        );
        m_SimpleShadowMaterial->PreparePipeline();
        m_SimpleShadowMaterial->SetTexture("shadowMap", m_ShadowMap);

        // pcf shadow
        m_PCFShadowShader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/37_CascadedShadow/PCFShadow.vert.spv",
            "assets/shaders/37_CascadedShadow/PCFShadow.frag.spv"
        );

        m_PCFShadowMaterial = vk_demo::DVKMaterial::Create(
            m_VulkanDevice,
            m_RenderPass,
            m_PipelineCache,
            m_PCFShadowShader
        );
        m_PCFShadowMaterial->PreparePipeline();
        m_PCFShadowMaterial->SetTexture("shadowMap", m_ShadowMap);

        // ui used
        m_CameraNames.push_back("ViewCamera");
        m_CameraNames.push_back("LightCamera");
        m_CameraNames.push_back("Cascade0");
        m_CameraNames.push_back("Cascade1");
        m_CameraNames.push_back("Cascade2");
        m_CameraNames.push_back("Cascade3");

        m_ShadowNames.push_back("Simple");
        m_ShadowNames.push_back("PCF");
        m_ShadowList.push_back(m_SimpleShadowMaterial);
        m_ShadowList.push_back(m_PCFShadowMaterial);

        // debug
        m_DebugShader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/37_CascadedShadow/Debug.vert.spv",
            "assets/shaders/37_CascadedShadow/Debug.frag.spv"
        );

        m_DebugMaterial = vk_demo::DVKMaterial::Create(
            m_VulkanDevice,
            m_RenderPass,
            m_PipelineCache,
            m_DebugShader
        );

        m_DebugMaterial->PreparePipeline();
        m_DebugMaterial->SetTexture("depthTexture", m_ShadowMap);

        delete cmdBuffer;
    }

    void DestroyAssets()
    {
        delete m_ModelScene;

        delete m_DepthShader;
        delete m_DepthMaterial;

        delete m_DebugMaterial;
        delete m_DebugShader;

        delete m_ShadowMap;

        delete m_SimpleShadowShader;
        delete m_SimpleShadowMaterial;

        delete m_PCFShadowShader;
        delete m_PCFShadowMaterial;
    }

    void RenderDepthScene(VkCommandBuffer commandBuffer)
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

        int32 count = 0;
        for (int32 cascade = 0; cascade < 4; ++cascade)
        {
            viewport.x = offsets[cascade].x;
            viewport.y = offsets[cascade].y;
            scissor.offset.x = static_cast<int32>(offsets[cascade].x);
            scissor.offset.y = static_cast<int32>(offsets[cascade].y - half);

            vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
            vkCmdSetScissor(commandBuffer,  0, 1, &scissor);

            vk_demo::DVKCamera* activeCamera = &(m_CascadeCamera[cascade]);
            for (int32 j = 0; j < m_ModelScene->meshes.size(); ++j)
            {
                m_MVPParam.model = m_ModelScene->meshes[j]->linkNode->GetGlobalMatrix();
                m_MVPParam.view  = activeCamera->GetView();
                m_MVPParam.proj  = activeCamera->GetProjection();

                m_DepthMaterial->BeginObject();
                m_DepthMaterial->SetLocalUniform("uboMVP", &m_MVPParam, sizeof(ModelViewProjectionBlock));
                m_DepthMaterial->EndObject();

                m_DepthMaterial->BindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, count);
                m_ModelScene->meshes[j]->BindDrawCmd(commandBuffer);

                count += 1;
            }
        }

        m_DepthMaterial->EndFrame();
        m_ShadowRTT->EndRenderPass(commandBuffer);
    }

    void RenderScene(VkCommandBuffer commandBuffer)
    {
        vk_demo::DVKMaterial* shadowMaterial = m_ShadowList[m_SelectedShadow];
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, shadowMaterial->GetPipeline());

        vk_demo::DVKCamera* activeCamera = GetActiveCamera();
        shadowMaterial->BeginFrame();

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

        for (int32 j = 0; j < m_ModelScene->meshes.size(); ++j)
        {
            m_MVPParam.model = m_ModelScene->meshes[j]->linkNode->GetGlobalMatrix();
            m_MVPParam.view  = activeCamera->GetView();
            m_MVPParam.proj  = activeCamera->GetProjection();

            shadowMaterial->BeginObject();
            shadowMaterial->SetLocalUniform("uboMVP",      &m_MVPParam,         sizeof(ModelViewProjectionBlock));
            shadowMaterial->SetLocalUniform("lightMVP",    &m_CascadeParam,     sizeof(CascadeParamBlock));
            shadowMaterial->EndObject();

            shadowMaterial->BindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, j);
            m_ModelScene->meshes[j]->BindDrawCmd(commandBuffer);
        }

        shadowMaterial->EndFrame();
    }

    void BeginMainPass(VkCommandBuffer commandBuffer, int32 backBufferIndex)
    {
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
        m_Backdrop.Draw(commandBuffer, renderPassBeginInfo.renderArea, 37);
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

        // render target pass
        RenderDepthScene(commandBuffer);

        // second pass
        BeginMainPass(commandBuffer, backBufferIndex);

        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer,  0, 1, &scissor);

        // shade
        RenderScene(commandBuffer);

        // debug
        viewport.x = m_FrameWidth * 0.75f;
        viewport.y = m_FrameHeight * 0.25f;
        viewport.width  = m_FrameWidth * 0.25f;
        viewport.height = -(float)m_FrameHeight * 0.25f;    // flip y axis

        scissor.offset.x = m_FrameWidth * 3 / 4;
        scissor.offset.y = 0;
        scissor.extent.width  = m_FrameWidth / 4;
        scissor.extent.height = m_FrameHeight / 4;

        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer,  0, 1, &scissor);

        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_DebugMaterial->GetPipeline());
        m_DebugMaterial->BindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, 0);
        m_Quad->meshes[0]->BindDrawCmd(commandBuffer);

        m_GUI->BindDrawCmd(commandBuffer, m_RenderPass);

        vkCmdEndRenderPass(commandBuffer);

        VERIFYVULKANRESULT(vkEndCommandBuffer(commandBuffer));
    }

    void InitParmas()
    {
        m_ViewCamera.SetPosition(-575, 765, -205);
        m_ViewCamera.LookAt(0, 135, 0);
        m_ViewCamera.Perspective(PI / 4, (float)GetWidth(), (float)GetHeight(), 1.0f, 1500.0f);

        m_LightCamera.SetPosition(200, 700, -500);
        m_LightCamera.LookAt(0, 0, 0);
        m_LightCamera.Perspective(PI / 4, SHADOW_TEX_SIZE, SHADOW_TEX_SIZE, 1.0f, 1500.0f);

        m_CascadeParam.bias.x = 0.01f;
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

        m_CascadePartitions[0] = 15.0f;
        m_CascadePartitions[1] = 20.0f;
        m_CascadePartitions[2] = 25.0f;
        m_CascadePartitions[3] = 40.0f;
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

    bool                        m_Ready = false;

    // Debug
    vk_demo::DVKModel*          m_Quad = nullptr;
    vk_demo::DVKMaterial*       m_DebugMaterial;
    vk_demo::DVKShader*         m_DebugShader;

    // Shadow Rendertarget
    vk_demo::DVKRenderTarget*   m_ShadowRTT = nullptr;
    vk_demo::DVKTexture*        m_ShadowMap = nullptr;

    // depth
    vk_demo::DVKShader*         m_DepthShader = nullptr;
    vk_demo::DVKMaterial*       m_DepthMaterial = nullptr;

    // scene
    vk_demo::DVKModel*          m_ModelScene = nullptr;

    // view
    vk_demo::DVKCamera          m_ViewCamera;
    vk_demo::DVKCamera          m_LightCamera;

    // params
    ModelViewProjectionBlock    m_MVPParam;
    CascadeParamBlock           m_CascadeParam;

    // shadow render
    vk_demo::DVKShader*         m_SimpleShadowShader = nullptr;
    vk_demo::DVKMaterial*       m_SimpleShadowMaterial = nullptr;

    vk_demo::DVKShader*         m_PCFShadowShader = nullptr;
    vk_demo::DVKMaterial*       m_PCFShadowMaterial = nullptr;

    // cascade
    float                       m_CascadePartitionsFrustum[4];
    vk_demo::DVKCamera          m_CascadeCamera[4];
    float                       m_CascadePartitions[4];

    // ui
    int32                       m_SelectedShadow = 1;
    std::vector<const char*>    m_ShadowNames;
    MaterialArray               m_ShadowList;

    std::vector<const char*>    m_CameraNames;
    int32                       m_CameraIndex = 0;

    ImageGUIContext*            m_GUI = nullptr;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<CascadedShadowDemo>(1400, 900, "CascadedShadowDemo", cmdLine);
}
