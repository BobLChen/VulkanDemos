#include "Common/Common.h"
#include "../common/ClassicPanel.h"
#include "../common/ClassicBackdrop.h"
#include "Common/Log.h"

#include "Demo/DVKCommon.h"

#include "Math/Vector4.h"
#include "Math/Matrix4x4.h"

#include <vector>

class PNTessellationDemo : public DemoBase
{
    classic::Backdrop m_Backdrop;

public:
    PNTessellationDemo(int32 width, int32 height, const char* title, const std::vector<std::string>& cmdLine)
        : DemoBase(width, height, title, cmdLine)
    {

    }

    virtual ~PNTessellationDemo()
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
        LoadAssets();
        InitParmas();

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
        Matrix4x4 proj;
    };

    struct TessParamBlock
    {
        Vector4 level;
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

        SetupCommandBuffers(bufferIndex);

        DemoBase::Present(bufferIndex);
    }

    bool UpdateUI(float time, float delta)
    {
        m_GUI->StartFrame(delta);

        {
            classic::Begin("50   /   PN triangles");

            ImGui::SliderFloat("Level0:", &m_TessParam.level.x, 0.1f, 5.0f);
            ImGui::SliderFloat("Level1:", &m_TessParam.level.y, 0.1f, 5.0f);

            classic::Stats();
            ImGui::End();
        }

        bool hovered = ImGui::IsAnyWindowHovered() || ImGui::IsAnyItemHovered() || ImGui::IsRootWindowOrAnyChildHovered();

        m_GUI->EndFrame();
        m_GUI->Update();

        return hovered;
    }

    void LoadAssets()
    {
        vk_demo::DVKCommandBuffer* cmdBuffer = vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool);

        m_Model = vk_demo::DVKModel::LoadFromFile(
            "assets/models/LizardMage/LizardMage_Lowpoly.obj",
            m_VulkanDevice,
            cmdBuffer,
            {
                VertexAttribute::VA_Position,
                VertexAttribute::VA_Normal,
                VertexAttribute::VA_UV0
            }
        );
        m_Model->rootNode->localMatrix.AppendRotation(180, Vector3::UpVector);

        m_Shader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/50_PNTessellation/Simple.vert.spv",
            "assets/shaders/50_PNTessellation/Simple.frag.spv",
            nullptr,
            nullptr,
            "assets/shaders/50_PNTessellation/Simple.tesc.spv",
            "assets/shaders/50_PNTessellation/Simple.tese.spv"
        );

        m_Material = vk_demo::DVKMaterial::Create(
            m_VulkanDevice,
            m_RenderPass,
            m_PipelineCache,
            m_Shader
        );
        m_Material->pipelineInfo.rasterizationState.cullMode = VK_CULL_MODE_NONE;
        m_Material->pipelineInfo.rasterizationState.polygonMode = VK_POLYGON_MODE_LINE;
        m_Material->pipelineInfo.inputAssemblyState.topology = VK_PRIMITIVE_TOPOLOGY_PATCH_LIST;
        m_Material->pipelineInfo.tessellationState.patchControlPoints = 3;
        m_Material->PreparePipeline();

        delete cmdBuffer;
    }

    void DestroyAssets()
    {
        delete m_Model;
        delete m_Shader;
        delete m_Material;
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
        m_Backdrop.Draw(commandBuffer, renderPassBeginInfo.renderArea, 50);

        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer,  0, 1, &scissor);

        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Material->GetPipeline());

        m_Material->BeginFrame();
        for (int32 i = 0; i < m_Model->meshes.size(); ++i)
        {
            m_MVPParam.model = m_Model->meshes[i]->linkNode->GetGlobalMatrix();
            m_MVPParam.view  = m_ViewCamera.GetView();
            m_MVPParam.proj  = m_ViewCamera.GetProjection();

            m_Material->BeginObject();
            m_Material->SetLocalUniform("tessParam", &m_TessParam, sizeof(TessParamBlock));
            m_Material->SetLocalUniform("uboMVP", &m_MVPParam, sizeof(ModelViewProjectionBlock));
            m_Material->EndObject();

            m_Material->BindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, i);
            m_Model->meshes[i]->BindDrawCmd(commandBuffer);
        }
        m_Material->EndFrame();

        m_GUI->BindDrawCmd(commandBuffer, m_RenderPass);
        vkCmdEndRenderPass(commandBuffer);
        VERIFYVULKANRESULT(vkEndCommandBuffer(commandBuffer));
    }

    void InitParmas()
    {
        m_TessParam.level.Set(3.0f, 1.0f, 0.0f, 0.0f);

        auto bounds = m_Model->rootNode->GetBounds();
        Vector3 center = (bounds.max + bounds.min) * 0.5f;

        m_ViewCamera.SetPosition(center.x, center.y, center.z - 8.4f);
        m_ViewCamera.LookAt(center);
        m_ViewCamera.Perspective(PI / 4, (float)GetWidth(), (float)GetHeight(), 1.0f, 1500.0f);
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
    vk_demo::DVKShader*             m_Shader = nullptr;
    vk_demo::DVKMaterial*           m_Material = nullptr;

    vk_demo::DVKCamera              m_ViewCamera;
    ModelViewProjectionBlock        m_MVPParam;
    TessParamBlock                  m_TessParam;

    ImageGUIContext*                m_GUI = nullptr;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<PNTessellationDemo>(1400, 900, "PNTessellationDemo", cmdLine);
}
