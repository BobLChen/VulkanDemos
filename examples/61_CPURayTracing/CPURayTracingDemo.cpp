#include "Common/Common.h"
#include "Common/Log.h"

#include "Demo/DVKCommon.h"

#include "Math/Vector4.h"
#include "Math/Matrix4x4.h"

#include "Loader/ImageLoader.h"

#include "TaskThreadPool.h"
#include "RayTracing.h"

#include <vector>
#include <thread>

#define WIDTH 1400
#define HEIGHT 900

class CPURayTracingDemo : public DemoBase
{
public:
    CPURayTracingDemo(int32 width, int32 height, const char* title, const std::vector<std::string>& cmdLine)
        : DemoBase(width, height, title, cmdLine)
    {

    }

    virtual ~CPURayTracingDemo()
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

        CPURayTracing();
        LoadAssets();
        InitParmas();

        m_Ready = true;

        return true;
    }

    virtual void Exist() override
    {
        DestroyAssets();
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

    void CPURayTracing()
    {
        vk_demo::DVKCommandBuffer* cmdBuffer = vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool);

        // camera
        vk_demo::DVKCamera camera;
        camera.Perspective(PI / 4, WIDTH, HEIGHT, 0.01f, 100.0f);

        const Matrix4x4 invProj = camera.GetProjection().Inverse();
        const Matrix4x4 invView = camera.GetView().Inverse();

        DiffuseMaterial diffuse(Vector4(0.94f, 0.18f, 0.08f, 1.0f));
        MetalMaterial ground(Vector4(0.15f, 0.23f, 0.38f, 1.0f), 0.0f);
        MetalMaterial silver(Vector4(0.54f, 0.82f, 0.99f, 1.0f), 0.2f);
        MetalMaterial gold(Vector4(1.0f, 0.57f, 0.12f, 1.0f), 0.2f);

        Scene scene;
        scene.spheres.emplace_back(Vector3(0, 0, 5), 0.5f, &diffuse);
        scene.spheres.emplace_back(Vector3(0, -100.5f, 5), 100.0f, &ground);
        scene.spheres.emplace_back(Vector3(-1, 0, 5), 0.5f, &silver);
        scene.spheres.emplace_back(Vector3(1, 0, 5), 0.5f, &gold);

        std::vector<uint8> rgba(WIDTH * HEIGHT * 4);
        std::vector<Raytracing> rows;
        rows.reserve(HEIGHT);
        for (int32 y = 0; y < HEIGHT; ++y) {
            rows.emplace_back(scene, invProj, invView, y, WIDTH, HEIGHT, rgba.data() + y * WIDTH * 4);
        }

        TaskThreadPool pool;
        const uint32 workers = MMath::Clamp<uint32>(std::thread::hardware_concurrency(), 1, HEIGHT);
        pool.Create(workers);
        for (auto& row : rows) {
            pool.AddTask(&row);
        }
        pool.WaitIdle();

        m_Texture = vk_demo::DVKTexture::Create2D(rgba.data(), WIDTH * HEIGHT * 4, VK_FORMAT_R8G8B8A8_UNORM, WIDTH, HEIGHT, m_VulkanDevice, cmdBuffer);
        m_Texture->UpdateSampler(VK_FILTER_LINEAR, VK_FILTER_LINEAR, VK_SAMPLER_MIPMAP_MODE_LINEAR, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE);

        delete cmdBuffer;
    }

    void Draw(float time, float delta)
    {
        int32 bufferIndex;
        if (!AcquireBackbufferIndex(bufferIndex)) {
            return;
        }

        SetupGfxCommand(bufferIndex);

        DemoBase::Present(bufferIndex);
    }

    void LoadAssets()
    {
        vk_demo::DVKCommandBuffer* cmdBuffer = vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool);

        m_Quad = vk_demo::DVKDefaultRes::fullQuad;

        m_Shader = vk_demo::DVKShader::Create(
            m_VulkanDevice,
            true,
            "assets/shaders/61_CPURayTracing/Texture.vert.spv",
            "assets/shaders/61_CPURayTracing/Texture.frag.spv"
        );

        m_Material = vk_demo::DVKMaterial::Create(
            m_VulkanDevice,
            m_RenderPass,
            m_PipelineCache,
            m_Shader
        );
        m_Material->pipelineInfo.rasterizationState.cullMode = VK_CULL_MODE_NONE;
        m_Material->PreparePipeline();

        m_SceneModel = vk_demo::DVKModel::LoadFromFile(
            "assets/models/simplescene.obj",
            m_VulkanDevice,
            nullptr,
            {
                VertexAttribute::VA_Position
            }
        );

        m_Material->SetTexture("diffuseMap", m_Texture);

        delete cmdBuffer;
    }

    void DestroyAssets()
    {
        delete m_Texture;
        delete m_Material;
        delete m_Shader;
        delete m_SceneModel;
    }

    void SetupGfxCommand(int32 backBufferIndex)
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
            { 0.2f, 0.2f, 0.2f, 1.0f }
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

        vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
        vkCmdSetScissor(commandBuffer,  0, 1, &scissor);

        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Material->GetPipeline());

        m_Material->BeginFrame();
        m_Material->BindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, 0);
        m_Quad->meshes[0]->BindDrawCmd(commandBuffer);
        m_Material->EndFrame();

        vkCmdEndRenderPass(commandBuffer);
        VERIFYVULKANRESULT(vkEndCommandBuffer(commandBuffer));
    }

    void InitParmas()
    {
        vk_demo::DVKCamera camera;
        camera.SetPosition(0, 2.5f, -10.0f);
        camera.LookAt(0, 2.5f, 0);
        camera.Perspective(PI / 4, static_cast<float>(GetWidth()), static_cast<float>(GetHeight()), 1.0f, 1500.0f);
    }

private:

    bool                            m_Ready = false;

    vk_demo::DVKModel*              m_SceneModel = nullptr;

    vk_demo::DVKTexture*            m_Texture = nullptr;
    vk_demo::DVKModel*              m_Quad = nullptr;
    vk_demo::DVKMaterial*           m_Material = nullptr;
    vk_demo::DVKShader*             m_Shader = nullptr;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<CPURayTracingDemo>(WIDTH, HEIGHT, "CPURayTracingDemo", cmdLine);
}
