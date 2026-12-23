#include "../common/modern/Lab.h"

using namespace modern;

class DynamicVertex final : public Lab
{
public:
    explicit DynamicVertex(const std::vector<std::string>& args)
        : Lab(args, "78  /  Dynamic Vertex", "vkCmdSetVertexInputEXT / extended dynamic state 1 + 2",
              "Interleaved\0Planar\0Opposite winding\0", 3)
    {
        Extension("VK_EXT_vertex_input_dynamic_state");
        profile.Attach(vi);
        profile.Need(vi.vertexInputDynamicState, "vertexInputDynamicState");
        Extension("VK_EXT_provoking_vertex");
        profile.Attach(pv);
        profile.Need(pv.provokingVertexLast, "provokingVertexLast");
        Extension("VK_EXT_primitive_topology_list_restart");
        profile.Attach(pr);
        profile.Need(pr.primitiveTopologyListRestart, "primitiveTopologyListRestart");
    }

    VkPhysicalDeviceVertexInputDynamicStateFeaturesEXT vi{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_INPUT_DYNAMIC_STATE_FEATURES_EXT};
    VkPhysicalDeviceProvokingVertexFeaturesEXT pv{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROVOKING_VERTEX_FEATURES_EXT};
    VkPhysicalDevicePrimitiveTopologyListRestartFeaturesEXT pr{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVE_TOPOLOGY_LIST_RESTART_FEATURES_EXT};

    VkPipelineLayout layout;
    VkPipeline pipeline;
    Buffer *packed, *separate, *indices;

    void Build() override
    {
        // The same input locations can come from different byte layouts at draw time.
        float interleaved[] = {-1,-1,0, 1,-1,1, 1,1,2, -1,1,3};
        float planar[] = {-1,0, 0,-1, 1,0, 0,1, 1,2,0,3};
        uint16 ids[] = {0,1,2,0xffff, 0,2,3,0xffff, 0,2,1,0xffff, 0,3,2};
        packed = NewBuffer(sizeof(interleaved), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, interleaved);
        separate = NewBuffer(sizeof(planar), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT, planar);
        indices = NewBuffer(sizeof(ids), VK_BUFFER_USAGE_INDEX_BUFFER_BIT, ids);
        layout = Layout();
        Raster r;
        for (auto state : {VK_DYNAMIC_STATE_VERTEX_INPUT_EXT, VK_DYNAMIC_STATE_CULL_MODE,
             VK_DYNAMIC_STATE_FRONT_FACE, VK_DYNAMIC_STATE_PRIMITIVE_TOPOLOGY,
             VK_DYNAMIC_STATE_PRIMITIVE_RESTART_ENABLE}) r.dynamic.push_back(state);
        VkPipelineRasterizationProvokingVertexStateCreateInfoEXT last{
            VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_PROVOKING_VERTEX_STATE_CREATE_INFO_EXT};
        last.provokingVertexMode = VK_PROVOKING_VERTEX_MODE_LAST_VERTEX_EXT;
        r.rasterNext = &last;
        pipeline = Graphics(layout, "78_DynamicVertex/Panel.vert", "78_DynamicVertex/Panel.frag", r);
    }

    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        const bool planar = mode == 1;
        VkVertexInputBindingDescription2EXT bindings[2] = {
            {VK_STRUCTURE_TYPE_VERTEX_INPUT_BINDING_DESCRIPTION_2_EXT, nullptr, 0, planar ? 8u : 12u, VK_VERTEX_INPUT_RATE_VERTEX, 1},
            {VK_STRUCTURE_TYPE_VERTEX_INPUT_BINDING_DESCRIPTION_2_EXT, nullptr, 1, 4, VK_VERTEX_INPUT_RATE_VERTEX, 1}};
        VkVertexInputAttributeDescription2EXT attr[2] = {
            {VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT, nullptr, 0, 0, VK_FORMAT_R32G32_SFLOAT, 0},
            {VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT, nullptr, 1, planar ? 1u : 0u, VK_FORMAT_R32_SFLOAT, planar ? 0u : 8u}};
        VkBuffer streams[] = {planar ? separate->buffer : packed->buffer, separate->buffer};
        VkDeviceSize offsets[] = {0, 32};
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        MODERN_DEVICE(vkCmdSetVertexInputEXT)(cmd, planar ? 2 : 1, bindings, 2, attr);
        MODERN_DEVICE(vkCmdSetFrontFace)(cmd, mode == 2 ? VK_FRONT_FACE_COUNTER_CLOCKWISE : VK_FRONT_FACE_CLOCKWISE);
        MODERN_DEVICE(vkCmdSetCullMode)(cmd, VK_CULL_MODE_BACK_BIT);
        MODERN_DEVICE(vkCmdSetPrimitiveTopology)(cmd, VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
        MODERN_DEVICE(vkCmdSetPrimitiveRestartEnable)(cmd, VK_TRUE);
        vkCmdBindVertexBuffers(cmd, 0, planar ? 2 : 1, streams, offsets);
        vkCmdBindIndexBuffer(cmd, indices->buffer, 0, VK_INDEX_TYPE_UINT16);
        const auto p = Params();
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDrawIndexed(cmd, 7, 96, mode == 2 ? 8 : 0, 0, 0);
        End(cmd);
        stats = planar ? "2 streams / 1 pipeline" : "1 stream / 1 pipeline";
    }
};

MODERN_DEMO(DynamicVertex)
