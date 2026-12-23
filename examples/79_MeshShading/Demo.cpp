#include "../common/modern/Lab.h"

using namespace modern;

class MeshShading final : public Lab
{
public:
    explicit MeshShading(const std::vector<std::string>& args)
        : Lab(args, "79  /  Mesh Shading", "VK_EXT_mesh_shader",
              "Ocean\0Meshlets\0Island mask\0", 3)
    {
        Extension("VK_EXT_mesh_shader");
        profile.Attach(mesh);
        profile.Need(mesh.meshShader, "meshShader");
        profile.Need(mesh.taskShader, "taskShader");
    }

    VkPhysicalDeviceMeshShaderFeaturesEXT mesh{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MESH_SHADER_FEATURES_EXT};

    VkPipelineLayout layout;
    VkPipeline pipeline;

    void Build() override
    {
        layout = Layout();
        pipeline = Graphics(layout, "79_MeshShading/Sea.mesh", "79_MeshShading/Sea.frag", {}, "79_MeshShading/Sea.task");
    }

    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        const auto p = Params();
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        MODERN_DEVICE(vkCmdDrawMeshTasksEXT)(cmd, 24, 16, 1);
        End(cmd);
        stats = "384 tasks / 32 triangles per meshlet";
    }
};

MODERN_DEMO(MeshShading)
