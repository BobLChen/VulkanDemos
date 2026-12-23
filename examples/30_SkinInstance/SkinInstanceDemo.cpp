#include "Common/Common.h"
#include "../common/ClassicPanel.h"
#include "../common/ClassicBackdrop.h"
#include "Common/Log.h"

#include "Demo/DVKCommon.h"

#include "Math/Vector4.h"
#include "Math/Matrix4x4.h"
#include "Math/Quat.h"
#include "../common/SkinAnimation.h"

#include <vector>

#define INSTANCE_COUNT 8000

class SkinInTextureDemo : public DemoBase
{
    classic::Backdrop m_Backdrop;

public:
    SkinInTextureDemo(int32 width, int32 height, const char* title, const std::vector<std::string>& cmdLine)
        : DemoBase(width, height, title, cmdLine)
    {

    }

    virtual ~SkinInTextureDemo()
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

        LoadAssets();
        InitParmas();
        CreateGUI();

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

    struct ParamDataBlock
    {
        Matrix4x4 model;
        Matrix4x4 view;
        Matrix4x4 projection;
        Vector4 animIndex;
    };

    struct InstanceData
    {
        Vector4 quat0;
        Vector4 quat1;
    };

    void UpdateAnimation(float time, float delta)
    {
        if (m_AutoAnimation)
        {
            m_AnimTime += delta;
        }

        if (m_AnimTime > m_RoleModel->GetAnimation(0).duration)
        {
            m_AnimTime = m_AnimTime - m_RoleModel->GetAnimation(0).duration;
        }

        // 计算出动画的索引
        const auto frame = std::lower_bound(m_Keys.begin(), m_Keys.end(), m_AnimTime);
        const size_t index = frame == m_Keys.end() ? m_Keys.size() - 1 : static_cast<size_t>(frame - m_Keys.begin());

        vk_demo::DVKMesh* mesh = m_RoleModel->meshes[0];

        m_ParamData.animIndex.x = static_cast<float>(m_AnimTexture->width);
        m_ParamData.animIndex.y = static_cast<float>(m_AnimTexture->height);
        m_ParamData.animIndex.z = static_cast<float>(index * mesh->bones.size() * 2);
        m_ParamData.animIndex.w = static_cast<float>(m_Keys.size() * mesh->bones.size() * 2);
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

        m_ParamData.view = m_ViewCamera.GetView();
        m_ParamData.projection = m_ViewCamera.GetProjection();

        UpdateAnimation(time, delta);

        m_RoleMaterial->BeginFrame();

        vk_demo::DVKMesh* mesh = m_RoleModel->meshes[0];
        m_ParamData.model = mesh->linkNode->GetGlobalMatrix();

        m_RoleMaterial->BeginObject();
        m_RoleMaterial->SetLocalUniform("paramData", &m_ParamData, sizeof(ParamDataBlock));
        m_RoleMaterial->EndObject();
        m_RoleMaterial->EndFrame();

        SetupCommandBuffers(bufferIndex);

        DemoBase::Present(bufferIndex);
    }

    bool UpdateUI(float time, float delta)
    {
        m_GUI->StartFrame(delta);

        {
            classic::Begin("30   /   Animated crowd");

            vk_demo::DVKPrimitive* primitive = m_RoleModel->meshes[0]->primitives[0];

            ImGui::SliderInt("Instance", &(primitive->indexBuffer->instanceCount), 1, INSTANCE_COUNT);
            ExerciseOption("Instance", primitive->indexBuffer->instanceCount, 2, 1, INSTANCE_COUNT - 1);

            ImGui::Checkbox("AutoPlay", &m_AutoAnimation);
            ExerciseOption("AutoPlay", m_AutoAnimation);

            if (!m_AutoAnimation)
            {
                ImGui::SliderFloat("Time", &m_AnimTime, 0.0f, m_AnimDuration);
            }

            ImGui::Text("DrawCall:1");
            classic::Stats();
            ImGui::End();
        }

        bool hovered = ImGui::IsAnyWindowHovered() || ImGui::IsAnyItemHovered() || ImGui::IsRootWindowOrAnyChildHovered();

        m_GUI->EndFrame();
        m_GUI->Update();

        return hovered;
    }

    void SetAnimation(int32 index)
    {
        m_RoleModel->SetAnimation(index);
        m_AnimDuration = m_RoleModel->animations[index].duration;
        m_AnimTime     = 0.0f;
        m_AnimIndex    = index;
    }

    void CreateAnimTexture(vk_demo::DVKCommandBuffer* cmdBuffer)
    {
        m_AnimTexture = skin_demo::BakeAnimation(*m_RoleModel, m_Keys, true, m_VulkanDevice, cmdBuffer);
        m_AnimTexture->UpdateSampler(
            VK_FILTER_NEAREST,
            VK_FILTER_NEAREST,
            VK_SAMPLER_MIPMAP_MODE_NEAREST,
            VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
            VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
            VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE
        );
    }

    void LoadAssets()
    {
        vk_demo::DVKCommandBuffer* cmdBuffer = vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool);

        // shader
        m_RoleShader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/30_SkinInstance/obj.vert.spv",
            "assets/shaders/30_SkinInstance/obj.frag.spv"
        );

        // model
        m_RoleModel = vk_demo::DVKModel::LoadFromFile(
            "assets/models/xiaonan/nvhai.fbx",
            m_VulkanDevice,
            cmdBuffer,
            {
                VertexAttribute::VA_Position,
                VertexAttribute::VA_UV0,
                VertexAttribute::VA_Normal,
                VertexAttribute::VA_SkinPack,
            }
        );

        // animation
        SetAnimation(0);
        CreateAnimTexture(cmdBuffer);

        // instance data
        vk_demo::DVKMesh* mesh = m_RoleModel->meshes[0];
        Matrix4x4 meshGlobal = mesh->linkNode->GetGlobalMatrix();
        vk_demo::DVKPrimitive* primitive = m_RoleModel->meshes[0]->primitives[0];
        primitive->instanceDatas.resize(9 * INSTANCE_COUNT);
        auto bounds = m_RoleModel->rootNode->GetBounds();
        float pitch = (bounds.max - bounds.min).Size() * 0.57f;

        for (int32 i = 0; i < INSTANCE_COUNT; ++i)
        {
            // Stagger the first five ranks so the individual poses remain legible.
            int rank = i / 9;
            float lane = float((i + 4) % 9) - 4.0f + 0.5f * (rank % 2);
            Vector3 translate(lane * pitch, (rank - 1.5f) * pitch * 0.64f,
                (rank * 1.32f + lane * lane * 0.062f) * pitch);
            if (i >= 45)
            {
                translate.x = MMath::RandRange(-300.0f, 300.0f);
                translate.y = MMath::RandRange(-180.0f, 180.0f);
                translate.z = MMath::RandRange(6.0f * pitch, 6.0f * pitch + 300.0f);
            }

            Matrix4x4 matrix = meshGlobal;
            matrix.AppendRotation(i < 45 ? -7.0f * lane : MMath::RandRange(0.0f, 360.0f), Vector3::UpVector);
            matrix.AppendTranslation(translate);

            Quat quat   = matrix.ToQuat();
            Vector3 pos = matrix.GetOrigin();
            float dx = (+0.5f) * ( pos.x * quat.w + pos.y * quat.z - pos.z * quat.y);
            float dy = (+0.5f) * (-pos.x * quat.z + pos.y * quat.w + pos.z * quat.x);
            float dz = (+0.5f) * ( pos.x * quat.y - pos.y * quat.x + pos.z * quat.w);
            float dw = (-0.5f) * ( pos.x * quat.x + pos.y * quat.y + pos.z * quat.z);

            int32 index = i * 9;
            primitive->instanceDatas[index + 0] = quat.x;
            primitive->instanceDatas[index + 1] = quat.y;
            primitive->instanceDatas[index + 2] = quat.z;
            primitive->instanceDatas[index + 3] = quat.w;
            primitive->instanceDatas[index + 4] = dx;
            primitive->instanceDatas[index + 5] = dy;
            primitive->instanceDatas[index + 6] = dz;
            primitive->instanceDatas[index + 7] = dw;
            primitive->instanceDatas[index + 8] = static_cast<float>(MMath::RandRange(0, static_cast<int32>(m_Keys.size()) - 1) * mesh->bones.size() * 2);
        }

        primitive->indexBuffer->instanceCount = 45;
        primitive->instanceBuffer = vk_demo::DVKVertexBuffer::Create(m_VulkanDevice, cmdBuffer, primitive->instanceDatas, m_RoleShader->instancesAttributes);

        // texture
        m_RoleDiffuse = vk_demo::DVKTexture::Create2D(
            "assets/models/xiaonan/b001.jpg",
            m_VulkanDevice,
            cmdBuffer
        );

        // material
        m_RoleMaterial = vk_demo::DVKMaterial::Create(
            m_VulkanDevice,
            m_RenderPass,
            m_PipelineCache,
            m_RoleShader
        );
        m_RoleMaterial->PreparePipeline();
        m_RoleMaterial->SetTexture("diffuseMap", m_RoleDiffuse);
        m_RoleMaterial->SetTexture("animMap", m_AnimTexture);

        delete cmdBuffer;
    }

    void DestroyAssets()
    {
        delete m_RoleShader;
        delete m_RoleDiffuse;
        delete m_RoleMaterial;
        delete m_RoleModel;
        delete m_AnimTexture;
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
        m_Backdrop.Draw(commandBuffer, renderPassBeginInfo.renderArea, 30);

        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer,  0, 1, &scissor);

        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_RoleMaterial->GetPipeline());
        m_RoleMaterial->BindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, 0);
        m_RoleModel->meshes[0]->BindDrawCmd(commandBuffer);

        m_GUI->BindDrawCmd(commandBuffer, m_RenderPass);

        vkCmdEndRenderPass(commandBuffer);

        VERIFYVULKANRESULT(vkEndCommandBuffer(commandBuffer));
    }

    void InitParmas()
    {
        vk_demo::DVKBoundingBox bounds = m_RoleModel->rootNode->GetBounds();
        Vector3 boundSize   = bounds.max - bounds.min;
        Vector3 boundCenter = bounds.min + boundSize * 0.5f;

        m_ViewCamera.SetPosition(boundCenter.x, boundCenter.y, boundCenter.z - boundSize.Size() * 3.75f);
        m_ViewCamera.Perspective(PI / 4, static_cast<float>(GetWidth()), static_cast<float>(GetHeight()), 0.10f, 3000.0f);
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

    bool                        m_Ready = false;
    vk_demo::DVKCamera          m_ViewCamera;

    ParamDataBlock              m_ParamData;

    vk_demo::DVKModel*          m_RoleModel = nullptr;
    vk_demo::DVKShader*         m_RoleShader = nullptr;
    vk_demo::DVKTexture*        m_RoleDiffuse = nullptr;
    vk_demo::DVKMaterial*       m_RoleMaterial = nullptr;

    ImageGUIContext*            m_GUI = nullptr;

    vk_demo::DVKTexture*        m_AnimTexture = nullptr;
    std::vector<float>          m_Keys;
    bool                        m_AutoAnimation = true;
    float                       m_AnimDuration = 0.0f;
    float                       m_AnimTime = 0.0f;
    int32                       m_AnimIndex = 0;

};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<SkinInTextureDemo>(1400, 900, "SkinInTextureDemo", cmdLine);
}
