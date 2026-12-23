#include "../common/modern/Lab.h"

using namespace modern;

class LocalRead final : public Lab
{
public:
    explicit LocalRead(const std::vector<std::string>& args)
        : Lab(args, "85  /  Local Read", "Vulkan 1.4 / dynamicRenderingLocalRead",
              "Lighting\0Normals\0Contour\0", 3)
    {
        profile.Core14();
        profile.Need(profile.v14.dynamicRenderingLocalRead, "dynamicRenderingLocalRead");
    }


    Texture* gbuffer;
    VkDescriptorSet table;
    VkPipelineLayout firstLayout, secondLayout;
    VkPipeline geometry, light;
    uint32 first[2] = {0, VK_ATTACHMENT_UNUSED};
    uint32 second[2] = {VK_ATTACHMENT_UNUSED, 0};

    void Build() override
    {
        gbuffer = NewImage(VK_FORMAT_R8G8B8A8_UNORM,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT);
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
        table = Allocate(set, {{VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, 1}});
        WriteImage(table, 0, gbuffer, VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT, VK_IMAGE_LAYOUT_RENDERING_LOCAL_READ);
        firstLayout = Layout();
        secondLayout = Layout({set});
        Raster r;
        r.formats.push_back(VK_FORMAT_R8G8B8A8_UNORM);
        VkRenderingAttachmentLocationInfo slots{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_LOCATION_INFO};
        slots.colorAttachmentCount = 2;
        r.pipelineNext = &slots;
        slots.pColorAttachmentLocations = first;
        geometry = Graphics(firstLayout, "73_DynamicRendering/Screen.vert", "85_LocalRead/Geometry.frag", r);
        slots.pColorAttachmentLocations = second;
        light = Graphics(secondLayout, "73_DynamicRendering/Screen.vert", "85_LocalRead/Light.frag", r);
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        Transition(cmd, gbuffer->image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_RENDERING_LOCAL_READ);
        VkRenderingAttachmentInfo colors[2] = {};
        colors[0].sType = colors[1].sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        colors[0].imageView = gbuffer->descriptorInfo.imageView;
        colors[0].imageLayout = VK_IMAGE_LAYOUT_RENDERING_LOCAL_READ;
        colors[0].loadOp = VK_ATTACHMENT_LOAD_OP_NONE;
        colors[0].storeOp = VK_ATTACHMENT_STORE_OP_NONE;
        colors[1].imageView = canvas->descriptorInfo.imageView;
        colors[1].imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colors[1].loadOp = VK_ATTACHMENT_LOAD_OP_NONE;
        colors[1].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo pass{VK_STRUCTURE_TYPE_RENDERING_INFO};
        pass.renderArea.extent = extent;
        pass.layerCount = 1;
        pass.colorAttachmentCount = 2;
        pass.pColorAttachments = colors;
        beginRendering(cmd, &pass);
        Viewport(cmd);

        auto remap = MODERN_DEVICE(vkCmdSetRenderingAttachmentLocations);
        VkRenderingAttachmentLocationInfo slots{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_LOCATION_INFO};
        slots.colorAttachmentCount = 2;
        slots.pColorAttachmentLocations = first;
        remap(cmd, &slots);
        Draw(cmd, geometry, firstLayout);

        VkMemoryBarrier2 memory{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        memory.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT;
        memory.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
        memory.dstStageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT;
        memory.dstAccessMask = VK_ACCESS_2_INPUT_ATTACHMENT_READ_BIT;
        VkDependencyInfo dependency{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        dependency.dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;
        dependency.memoryBarrierCount = 1;
        dependency.pMemoryBarriers = &memory;
        pipelineBarrier2(cmd, &dependency);

        slots.pColorAttachmentLocations = second;
        remap(cmd, &slots);
        Draw(cmd, light, secondLayout, 3, 1, table);
        End(cmd);
        stats = "2 draws / 1 rendering scope";
    }
};

MODERN_DEMO(LocalRead)
