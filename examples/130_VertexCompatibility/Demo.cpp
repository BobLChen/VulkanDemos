#include "../common/modern/Lab.h"
#include <cstring>

using namespace modern;

class VertexCompatibility final : public Lab
{
public:
    explicit VertexCompatibility(const std::vector<std::string>& args)
        : Lab(args, "130  /  Vertex Compatibility", "Legacy vertex attributes / restart / robustness",
              "Packed floats\0Missing tint\0Aligned\0", 3)
    {
        Extension("VK_EXT_vertex_input_dynamic_state");
        profile.Attach(input);
        profile.Need(input.vertexInputDynamicState, "vertexInputDynamicState");
        Extension("VK_EXT_legacy_vertex_attributes");
        profile.Attach(legacy);
        profile.Need(legacy.legacyVertexAttributes, "legacyVertexAttributes");
        Extension("VK_EXT_primitive_restart_index");
        profile.Attach(restart);
        profile.Need(restart.primitiveRestartIndex, "primitiveRestartIndex");
        Extension("VK_EXT_vertex_attribute_robustness");
        profile.Attach(robust);
        profile.Need(robust.vertexAttributeRobustness, "vertexAttributeRobustness");
    }

    VkPhysicalDeviceVertexInputDynamicStateFeaturesEXT input{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_INPUT_DYNAMIC_STATE_FEATURES_EXT};
    VkPhysicalDeviceLegacyVertexAttributesFeaturesEXT legacy{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_LEGACY_VERTEX_ATTRIBUTES_FEATURES_EXT};
    VkPhysicalDevicePrimitiveRestartIndexFeaturesEXT restart{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PRIMITIVE_RESTART_INDEX_FEATURES_EXT};
    VkPhysicalDeviceVertexAttributeRobustnessFeaturesEXT robust{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_ATTRIBUTE_ROBUSTNESS_FEATURES_EXT};

    VkPipelineLayout layout;
    VkPipeline pipeline;
    Buffer *packed,*aligned,*indices;

    void Build() override
    {
        // Three triangle strips. Index 42 separates them even though the indices are 16-bit.
        uint16 order[]={0,1,2,3,42,4,5,6,7,42,8,9,10,11};
        indices=NewBuffer(sizeof(order),VK_BUFFER_USAGE_INDEX_BUFFER_BIT,order);
        float triples[12][3];
        uint8 bytes[12][13];
        for (int i=0;i<12;++i) {
            triples[i][0]=(i/4-1)*.59f+((i&1)?.25f:-.25f);
            triples[i][1]=(i&2)?.67f:-.67f;
            triples[i][2]=.22f+.34f*(i/4);
            bytes[i][0]=uint8(i);
            std::memcpy(bytes[i]+1,triples[i],12);
        }
        packed=NewBuffer(sizeof(bytes),VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,bytes);
        aligned=NewBuffer(sizeof(triples),VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,triples);
        layout=Layout();
        Raster r;
        r.topology=VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
        r.restart=true;
        r.dynamic.push_back(VK_DYNAMIC_STATE_VERTEX_INPUT_EXT);
        pipeline=Graphics(layout,"130_VertexCompatibility/Strips.vert","130_VertexCompatibility/Palette.frag",r);
    }

    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        const uint32 offset=mode==2 ? 0 : 1;
        VkVertexInputBindingDescription2EXT stream{VK_STRUCTURE_TYPE_VERTEX_INPUT_BINDING_DESCRIPTION_2_EXT,
            nullptr,0,12+offset,VK_VERTEX_INPUT_RATE_VERTEX,1};
        VkVertexInputAttributeDescription2EXT attributes[]={
            {VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT,nullptr,0,0,VK_FORMAT_R32G32_SFLOAT,offset},
            {VK_STRUCTURE_TYPE_VERTEX_INPUT_ATTRIBUTE_DESCRIPTION_2_EXT,nullptr,1,0,VK_FORMAT_R32_SFLOAT,8+offset}};
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);
        MODERN_DEVICE(vkCmdSetVertexInputEXT)(cmd,1,&stream,mode==1?1:2,attributes);
        VkDeviceSize start=0;
        vkCmdBindVertexBuffers(cmd,0,1,mode==2?&aligned->buffer:&packed->buffer,&start);
        vkCmdBindIndexBuffer(cmd,indices->buffer,0,VK_INDEX_TYPE_UINT16);
        MODERN_DEVICE(vkCmdSetPrimitiveRestartIndexEXT)(cmd,42);
        auto pc=Params();
        vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_ALL,0,sizeof(pc),&pc);
        vkCmdDrawIndexed(cmd,14,1,0,0,0);
        End(cmd);
        stats=mode==1?"No tint / R = 0":mode==2?"12 byte stride":"13 byte stride / offset 1";
    }
};

MODERN_DEMO(VertexCompatibility)
