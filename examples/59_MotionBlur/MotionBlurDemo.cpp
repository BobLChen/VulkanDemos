#include "Common/Common.h"
#include "../common/ClassicPanel.h"
#include "Common/Log.h"

#include "Demo/DVKCommon.h"

#include "Math/Vector4.h"
#include "Math/Matrix4x4.h"

#if PLATFORM_LINUX
    #include <unistd.h>
#endif

#include <vector>

#define MESH_SIZE 11

class MotionBlurDemo : public DemoBase
{
public:
    MotionBlurDemo(int32 width, int32 height, const char* title, const std::vector<std::string>& cmdLine)
        : DemoBase(width, height, title, cmdLine)
    {

    }

    virtual ~MotionBlurDemo()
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

        CreateGUI();
        InitParmas();
        CreateSourceRT();
        LoadAssets();
        FitSkyToViewport();
        StorePreviousTransforms();

        m_Ready = true;
        return true;
    }

    virtual void Exist() override
    {
        DestroyAssets();
        DestroyGUI();
        DemoBase::Release();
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

        auto bounds = m_Model->meshes[5]->bounding;
        Vector3 center = (bounds.max - bounds.min) * 0.5f + bounds.min;
        m_Model->meshes[5]->linkNode->localMatrix.RotateZ(360 * delta * m_Speed, true, &center);

        SetupCommandBuffers(bufferIndex);
        DemoBase::Present(bufferIndex);

        StorePreviousTransforms();

        #if PLATFORM_LINUX
        usleep(1400);
        #endif

        #if PLATFORM_WINDOWS
        Sleep(14);
        #endif
    }

    bool UpdateUI(float time, float delta)
    {
        m_GUI->StartFrame(delta);

        {
            classic::Begin("59   /   Motion blur");

            ImGui::Checkbox("Motion Blur", &m_Enable);
            ImGui::SliderFloat("Speed", &m_Speed, 0.1f, 10.0f);

            classic::Stats();
            ImGui::End();
        }

        bool hovered = ImGui::IsAnyWindowHovered() || ImGui::IsAnyItemHovered() || ImGui::IsRootWindowOrAnyChildHovered();

        m_GUI->EndFrame();
        m_GUI->Update();

        return hovered;
    }

    void CreateSourceRT()
    {
        m_TexSourceColor = vk_demo::DVKTexture::CreateRenderTarget(
            m_VulkanDevice,
            VK_FORMAT_R8G8B8A8_UNORM,
            VK_IMAGE_ASPECT_COLOR_BIT,
            m_FrameWidth,
            m_FrameHeight,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT
        );
        m_TexSourceColor->UpdateSampler(VK_FILTER_LINEAR, VK_FILTER_LINEAR, VK_SAMPLER_MIPMAP_MODE_LINEAR, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);

        m_TexSourceVelocity = vk_demo::DVKTexture::CreateRenderTarget(
            m_VulkanDevice,
            VK_FORMAT_R16G16_SFLOAT,
            VK_IMAGE_ASPECT_COLOR_BIT,
            m_FrameWidth,
            m_FrameHeight,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT
        );
        m_TexSourceVelocity->UpdateSampler(VK_FILTER_LINEAR, VK_FILTER_LINEAR, VK_SAMPLER_MIPMAP_MODE_LINEAR, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);

        m_TexSourceDepth = vk_demo::DVKTexture::CreateRenderTarget(
            m_VulkanDevice,
            PixelFormatToVkFormat(m_DepthFormat, false),
            VK_IMAGE_ASPECT_DEPTH_BIT,
            m_FrameWidth,
            m_FrameHeight,
            VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT
        );

        vk_demo::DVKTexture* rtColors[2];
        rtColors[0] = m_TexSourceColor;
        rtColors[1] = m_TexSourceVelocity;

        vk_demo::DVKRenderPassInfo rttInfo(
            2, rtColors, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE,
            m_TexSourceDepth, VK_ATTACHMENT_LOAD_OP_CLEAR, VK_ATTACHMENT_STORE_OP_STORE
        );
        m_RTSource = vk_demo::DVKRenderTarget::Create(m_VulkanDevice, rttInfo);
    }

    void LoadAssets()
    {
        vk_demo::DVKCommandBuffer* cmdBuffer = vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool);

        // fullscreen
        m_Quad = vk_demo::DVKDefaultRes::fullQuad;

        // scene model
        m_Model = vk_demo::DVKModel::LoadFromFile(
            "assets/models/Papercraft Windmills/Papercraft Windmills.obj",
            m_VulkanDevice,
            cmdBuffer,
            {
                VertexAttribute::VA_Position,
                VertexAttribute::VA_UV0,
                VertexAttribute::VA_Normal
            }
        );

        m_Shader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/59_MotionBlur/obj.vert.spv",
            "assets/shaders/59_MotionBlur/obj.frag.spv"
        );

        const char* textures[MESH_SIZE] = {
            "assets/models/Papercraft Windmills/terrain.jpg",
            "assets/models/Papercraft Windmills/rocks.jpg",
            "assets/models/Papercraft Windmills/stolbiki.jpg",
            "assets/models/Papercraft Windmills/animals.jpg",
            "assets/models/Papercraft Windmills/mill1day.jpg",
            "assets/models/Papercraft Windmills/wingl1day.png",
            "assets/models/Papercraft Windmills/trees.jpg",
            "assets/models/Papercraft Windmills/telega.jpg",
            "assets/models/Papercraft Windmills/sky_clear.jpg",
            "assets/models/Papercraft Windmills/wingl2day.png",
            "assets/models/Papercraft Windmills/mill2day.jpg"
        };

        for (int32 i = 0; i < MESH_SIZE; ++i)
        {
            m_Textures[i] = vk_demo::DVKTexture::Create2D(
                textures[i],
                m_VulkanDevice,
                cmdBuffer
            );

            m_Materials[i] = vk_demo::DVKMaterial::Create(
                m_VulkanDevice,
                m_RTSource->GetRenderPass(),
                m_PipelineCache,
                m_Shader
            );
            m_Materials[i]->pipelineInfo.colorAttachmentCount = 2;
            m_Materials[i]->PreparePipeline();
            m_Materials[i]->SetTexture("diffuseMap", m_Textures[i]);
        }

        // final
        m_CombineShader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/59_MotionBlur/combine.vert.spv",
            "assets/shaders/59_MotionBlur/combine.frag.spv"
        );

        m_CombineMaterial = vk_demo::DVKMaterial::Create(
            m_VulkanDevice,
            m_RenderPass,
            m_PipelineCache,
            m_CombineShader
        );
        m_CombineMaterial->PreparePipeline();
        m_CombineMaterial->SetTexture("originTexture",    m_TexSourceColor);
        m_CombineMaterial->SetTexture("velocityTexture",  m_TexSourceVelocity);

        delete cmdBuffer;
    }

    void DestroyAssets()
    {
        delete m_Model;
        delete m_Shader;

        for (int32 i = 0; i < MESH_SIZE; ++i)
        {
            delete m_Textures[i];
            delete m_Materials[i];
        }

        // source
        {
            delete m_TexSourceColor;
            delete m_TexSourceVelocity;
            delete m_TexSourceDepth;
            delete m_RTSource;
        }

        // final
        {
            delete m_CombineShader;
            delete m_CombineMaterial;
        }
    }

    void VelocityPass(VkCommandBuffer commandBuffer)
    {
        m_RTSource->BeginRenderPass(commandBuffer);

        for (int32 i = 0; i < m_Model->meshes.size(); ++i)
        {
            vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Materials[i]->GetPipeline());

            m_MVPParam.model = m_Model->meshes[i]->linkNode->GetGlobalMatrix();
            m_MVPParam.view  = m_ViewCamera.GetView();
            m_MVPParam.proj  = m_ViewCamera.GetProjection();

            m_Materials[i]->BeginFrame();
            m_Materials[i]->BeginObject();
            m_Materials[i]->SetLocalUniform("uboMVP",      &m_MVPParam,         sizeof(ModelViewProjectionBlock));
            m_Materials[i]->SetLocalUniform("uboPrevMVP",  &(m_PreviousMVP[i]), sizeof(ModelViewProjectionBlock));
            m_Materials[i]->EndObject();
            m_Materials[i]->EndFrame();

            m_Materials[i]->BindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, 0);
            m_Model->meshes[i]->BindDrawCmd(commandBuffer);
        }

        m_RTSource->EndRenderPass(commandBuffer);
    }

    void RenderFinal(VkCommandBuffer commandBuffer, int32 backBufferIndex)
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

        // combine pass
        {
            float w  = static_cast<float>(m_FrameWidth);
            float h  = static_cast<float>(m_FrameHeight);
            float tx = 0;
            float ty = 0;

            VkViewport viewport = {};
            viewport.x        = tx;
            viewport.y        = m_FrameHeight - ty;
            viewport.width    = w;
            viewport.height   = -h;    // flip y axis
            viewport.minDepth = 0.0f;
            viewport.maxDepth = 1.0f;

            VkRect2D scissor = {};
            scissor.extent.width  = static_cast<uint32>(w);
            scissor.extent.height = static_cast<uint32>(h);
            scissor.offset.x = static_cast<int32>(tx);
            scissor.offset.y = static_cast<int32>(ty);

            vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
            vkCmdSetScissor(commandBuffer,  0, 1, &scissor);

            m_DebugParam.x = m_Enable ? 1.0f : 0.0f;

            m_CombineMaterial->BeginFrame();
            m_CombineMaterial->BeginObject();
            m_CombineMaterial->SetLocalUniform("paramData",       &m_DebugParam,        sizeof(Vector4));
            m_CombineMaterial->EndObject();
            m_CombineMaterial->EndFrame();

            vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_CombineMaterial->GetPipeline());
            m_CombineMaterial->BindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, 0);
            m_Quad->meshes[0]->BindDrawCmd(commandBuffer);
        }

        // ui pass
        m_GUI->BindDrawCmd(commandBuffer, m_RenderPass);

        vkCmdEndRenderPass(commandBuffer);
    }

    void SetupCommandBuffers(int32 backBufferIndex)
    {
        VkCommandBuffer commandBuffer = m_CommandBuffers[backBufferIndex];

        VkCommandBufferBeginInfo cmdBeginInfo;
        ZeroVulkanStruct(cmdBeginInfo, VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO);
        VERIFYVULKANRESULT(vkBeginCommandBuffer(commandBuffer, &cmdBeginInfo));

        VelocityPass(commandBuffer);
        RenderFinal(commandBuffer, backBufferIndex);

        VERIFYVULKANRESULT(vkEndCommandBuffer(commandBuffer));
    }

    void InitParmas()
    {
        m_ViewCamera.SetPosition(-425.0f, 445.0f, -845.0f);
        m_ViewCamera.SetOrientation(Vector3(0.663033128f, -0.179494619f, 0.726750910f));
        m_ViewCamera.Perspective(PI / 4, (float)GetWidth(), (float)GetHeight(), 1.0f, 5000.0f);
        m_ViewCamera.speedFactor = 2.0f;
        m_ViewCamera.smooth = 0.5f;
    }

    void StorePreviousTransforms()
    {
        for (int32 i = 0; i < MESH_SIZE; ++i)
        {
            m_PreviousMVP[i].model = m_Model->meshes[i]->linkNode->GetGlobalMatrix();
            m_PreviousMVP[i].view  = m_ViewCamera.GetView();
            m_PreviousMVP[i].proj  = m_ViewCamera.GetProjection();
        }
    }

    void FitSkyToViewport()
    {
        // The sky is a finite quad. Keep the original 1400 x 900 camera framing.
        const float referenceAspect = 1400.0f / 900.0f;
        if (m_FrameHeight == 0 || m_FrameWidth <= referenceAspect * m_FrameHeight)
        {
            return;
        }

        // Mesh 8 uses sky_clear.jpg. Scale around the upper part of the sky
        // so the clouds stay in view and the tilted lower edge covers both corners.
        auto* sky = m_Model->meshes[8];
        const auto& bounds = sky->bounding;
        Vector3 pivot = (bounds.min + bounds.max) * 0.5f;
        pivot.y += (bounds.max.y - bounds.min.y) * 0.25f;
        const float aspect = float(m_FrameWidth) / float(m_FrameHeight);
        const float scale = 1.0f + (aspect - referenceAspect);

        Matrix4x4& transform = sky->linkNode->localMatrix;
        transform.AppendTranslation(-pivot);
        transform.AppendScale(Vector3(scale, scale, scale));
        transform.AppendTranslation(pivot);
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

    vk_demo::DVKModel*          m_Quad = nullptr;

    // scene
    vk_demo::DVKModel*          m_Model = nullptr;
    vk_demo::DVKShader*         m_Shader = nullptr;
    vk_demo::DVKTexture*        m_Textures[MESH_SIZE];
    vk_demo::DVKMaterial*       m_Materials[MESH_SIZE];

    // Velocity
    ModelViewProjectionBlock    m_PreviousMVP[MESH_SIZE];

    // source
    vk_demo::DVKTexture*        m_TexSourceColor = nullptr;
    vk_demo::DVKTexture*        m_TexSourceVelocity = nullptr;
    vk_demo::DVKTexture*        m_TexSourceDepth = nullptr;
    vk_demo::DVKRenderTarget*   m_RTSource = nullptr;

    // finnal pass
    vk_demo::DVKShader*         m_CombineShader = nullptr;
    vk_demo::DVKMaterial*       m_CombineMaterial = nullptr;

    vk_demo::DVKCamera          m_ViewCamera;

    ModelViewProjectionBlock    m_MVPParam;

    float                       m_Speed = 1.2f;
    bool                        m_Enable = true;
    Vector4                     m_DebugParam;

    ImageGUIContext*            m_GUI = nullptr;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<MotionBlurDemo>(1400, 900, "MotionBlurDemo", cmdLine);
}
