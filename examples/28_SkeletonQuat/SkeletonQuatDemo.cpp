#include "Common/Common.h"
#include "../common/ClassicPanel.h"
#include "../common/ClassicBackdrop.h"
#include "Common/Log.h"

#include "Demo/DVKCommon.h"

#include "Math/Vector4.h"
#include "Math/Matrix4x4.h"
#include "Math/Quat.h"

#include <vector>

class SkeletonQuatDemo : public DemoBase
{
    classic::Backdrop m_Backdrop;

public:
    SkeletonQuatDemo(int32 width, int32 height, const char* title, const std::vector<std::string>& cmdLine)
        : DemoBase(width, height, title, cmdLine)
    {

    }

    virtual ~SkeletonQuatDemo()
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

    struct ModelViewProjectionBlock
    {
        Matrix4x4 model;
        Matrix4x4 view;
        Matrix4x4 projection;
    };

#define MAX_BONES 64
    struct BonesTransformBlock
    {
        Vector4 dualQuats[MAX_BONES * 2];
        Vector4 debugParam;
    };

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

        m_MVPData.view = m_ViewCamera.GetView();
        m_MVPData.projection = m_ViewCamera.GetProjection();

        UpdateAnimation(time, delta);

        // 设置Room参数
        // m_RoleModel->rootNode->localMatrix.AppendRotation(delta * 90.0f, Vector3::UpVector);
        m_RoleMaterial->BeginFrame();
        for (int32 i = 0; i < m_RoleModel->meshes.size(); ++i)
        {
            vk_demo::DVKMesh* mesh = m_RoleModel->meshes[i];

            // model data
            m_MVPData.model = mesh->linkNode->GetGlobalMatrix();

            // bones data
            for (int32 j = 0; j < MAX_BONES && j < mesh->bones.size(); ++j)
            {
                int32 boneIndex = mesh->bones[j];
                vk_demo::DVKBone* bone = m_RoleModel->bones[boneIndex];

                // 获取骨骼的最终Transform矩阵
                // 也可以使用对偶四元素来替换矩阵的计算
                Matrix4x4 boneTransform = bone->finalTransform;
                boneTransform.Append(mesh->linkNode->GetGlobalMatrix().Inverse());

                // 从Transform矩阵中获取四元数以及位移信息
                Quat quat   = boneTransform.ToQuat();
                Vector3 pos = boneTransform.GetOrigin();

                // 转为使用对偶四元数
                float dx = (+0.5f) * ( pos.x * quat.w + pos.y * quat.z - pos.z * quat.y);
                float dy = (+0.5f) * (-pos.x * quat.z + pos.y * quat.w + pos.z * quat.x);
                float dz = (+0.5f) * ( pos.x * quat.y - pos.y * quat.x + pos.z * quat.w);
                float dw = (-0.5f) * ( pos.x * quat.x + pos.y * quat.y + pos.z * quat.z);

                // 设置参数
                m_BonesData.dualQuats[j * 2 + 0].Set(quat.x, quat.y, quat.z, quat.w);
                m_BonesData.dualQuats[j * 2 + 1].Set(dx, dy, dz, dw);
            }

            // 没有骨骼数据设置默认
            if (mesh->bones.size() == 0)
            {
                m_BonesData.dualQuats[0].Set(0, 0, 0, 1);
                m_BonesData.dualQuats[1].Set(0, 0, 0, 0);
            }

            m_RoleMaterial->BeginObject();
            m_RoleMaterial->SetLocalUniform("bonesData", &m_BonesData, sizeof(BonesTransformBlock));
            m_RoleMaterial->SetLocalUniform("uboMVP",    &m_MVPData,   sizeof(ModelViewProjectionBlock));
            m_RoleMaterial->EndObject();
        }
        m_RoleMaterial->EndFrame();

        SetupCommandBuffers(bufferIndex);

        DemoBase::Present(bufferIndex);
    }

    void UpdateAnimation(float time, float delta)
    {
        if (m_AutoAnimation)
        {
            m_RoleModel->Update(time, delta);
        }
        else
        {
            m_RoleModel->GotoAnimation(m_AnimTime);
        }
    }

    bool UpdateUI(float time, float delta)
    {
        m_GUI->StartFrame(delta);

        {
            classic::Begin("28   /   Quaternion skinning");

            if (ImGui::SliderInt("Anim", &m_AnimIndex, 0, static_cast<int32>(m_RoleModel->animations.size()) - 1) ||
                ExerciseOption("Anim", m_AnimIndex, static_cast<int32>(m_RoleModel->animations.size())))
            {
                SetAnimation(m_AnimIndex);
            }

            bool checked = m_BonesData.debugParam.x >= 1.0f;
            ImGui::Checkbox("Optimize", &checked);
            ExerciseOption("Optimize", checked);
            m_BonesData.debugParam.x = checked ? 1.0f : 0.0f;

            ImGui::SliderFloat("Speed", &(m_RoleModel->GetAnimation().speed), 0.0f, 10.0f);

            ImGui::Checkbox("AutoPlay", &m_AutoAnimation);
            ExerciseOption("AutoPlay", m_AutoAnimation);

            if (!m_AutoAnimation)
            {
                ImGui::SliderFloat("Time", &m_AnimTime, 0.0f, m_AnimDuration);
            }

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

    void LoadAssets()
    {
        vk_demo::DVKCommandBuffer* cmdBuffer = vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool);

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
        m_RoleModel->rootNode->localMatrix.AppendRotation(180, Vector3::UpVector);

        SetAnimation(0);

        // shader
        m_RoleShader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/28_SkeletonQuat/obj.vert.spv",
            "assets/shaders/28_SkeletonQuat/obj.frag.spv"
        );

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

        delete cmdBuffer;
    }

    void DestroyAssets()
    {
        delete m_RoleShader;
        delete m_RoleDiffuse;
        delete m_RoleMaterial;
        delete m_RoleModel;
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
        m_Backdrop.Draw(commandBuffer, renderPassBeginInfo.renderArea, 28);

        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer,  0, 1, &scissor);

        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_RoleMaterial->GetPipeline());
        for (int32 j = 0; j < m_RoleModel->meshes.size(); ++j)
        {
            m_RoleMaterial->BindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, j);
            m_RoleModel->meshes[j]->BindDrawCmd(commandBuffer);
        }

        m_GUI->BindDrawCmd(commandBuffer, m_RenderPass);

        vkCmdEndRenderPass(commandBuffer);

        VERIFYVULKANRESULT(vkEndCommandBuffer(commandBuffer));
    }

    void InitParmas()
    {
        vk_demo::DVKBoundingBox bounds = m_RoleModel->rootNode->GetBounds();
        Vector3 boundSize   = bounds.max - bounds.min;
        Vector3 boundCenter = bounds.min + boundSize * 0.5f;

        m_ViewCamera.SetPosition(boundCenter.x, boundCenter.y, boundCenter.z - boundSize.Size() * 1.26f);
        m_ViewCamera.Perspective(PI / 4, static_cast<float>(GetWidth()), static_cast<float>(GetHeight()), 0.10f, 3000.0f);

        m_BonesData.debugParam.Set(0, 0, 0, 0);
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

    ModelViewProjectionBlock    m_MVPData;
    BonesTransformBlock         m_BonesData;

    vk_demo::DVKModel*          m_RoleModel = nullptr;
    vk_demo::DVKShader*         m_RoleShader = nullptr;
    vk_demo::DVKTexture*        m_RoleDiffuse = nullptr;
    vk_demo::DVKMaterial*       m_RoleMaterial = nullptr;

    ImageGUIContext*            m_GUI = nullptr;

    bool                        m_AutoAnimation = true;
    float                       m_AnimDuration = 0.0f;
    float                       m_AnimTime = 0.0f;
    int32                       m_AnimIndex = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<SkeletonQuatDemo>(1400, 900, "SkeletonQuatDemo", cmdLine);
}
