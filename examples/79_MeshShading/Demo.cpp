#include "../common/modern/Lab.h"

using namespace modern;

// 从 Record 的 24 × 16 个任务组进入 Sea.task，
// 再看 Sea.mesh 如何为一个通过筛选的网格簇输出三角形。
class MeshShadingDemo final : public Lab
{
public:
    explicit MeshShadingDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "79  /  Mesh Shading", "VK_EXT_mesh_shader", "Ocean\0Meshlets\0Island mask\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_mesh_shader");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan13Features supportedVulkan13 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceMeshShaderFeaturesEXT supportedMesh = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedMesh;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedMesh.meshShader)
        {
            return "meshShader";
        }
        if (!supportedMesh.taskShader)
        {
            return "taskShader";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Mesh.meshShader = VK_TRUE;
        m_Mesh.taskShader = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Mesh;
        m_Mesh.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        m_Layout = Layout();
        // A task shader emits mesh workgroups. No vertex or index buffers enter this pipeline.
        GraphicsPipelineState state;
        VkPipelineShaderStageCreateInfo stages[3] = {};
        stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[0].stage = VK_SHADER_STAGE_TASK_BIT_EXT;
        stages[0].module = Module("79_MeshShading/Sea.task", VK_SHADER_STAGE_TASK_BIT_EXT);
        stages[0].pName = "main";
        stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[1].stage = VK_SHADER_STAGE_MESH_BIT_EXT;
        stages[1].module = Module("79_MeshShading/Sea.mesh", VK_SHADER_STAGE_MESH_BIT_EXT);
        stages[1].pName = "main";
        stages[2].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[2].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[2].module = Module("79_MeshShading/Sea.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        stages[2].pName = "main";

        state.pipeline.layout = m_Layout;
        state.pipeline.pVertexInputState = nullptr;
        state.pipeline.pInputAssemblyState = nullptr;
        state.pipeline.stageCount = 3;
        state.pipeline.pStages = stages;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &state.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo colorTarget = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        colorTarget.imageView = m_Canvas->imageView;
        colorTarget.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorTarget.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorTarget.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorTarget.clearValue.color = {{0.013f, 0.024f, 0.053f, 1.0f}};

        VkRenderingInfo rendering = {VK_STRUCTURE_TYPE_RENDERING_INFO};
        rendering.renderArea.extent = m_Extent;
        rendering.layerCount = 1;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachments = &colorTarget;
        vkCmdBeginRendering(cmd, &rendering);
        Viewport(cmd);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        const auto p = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        auto vkCmdDrawMeshTasksEXT = DeviceProc<PFN_vkCmdDrawMeshTasksEXT>("vkCmdDrawMeshTasksEXT");
        vkCmdDrawMeshTasksEXT(cmd, 24, 16, 1);
        vkCmdEndRendering(cmd);
        m_Stats = "384 tasks / 32 triangles per meshlet";
    }

private:
    VkPhysicalDeviceMeshShaderFeaturesEXT m_Mesh{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<MeshShadingDemo>(cmdLine);
}
