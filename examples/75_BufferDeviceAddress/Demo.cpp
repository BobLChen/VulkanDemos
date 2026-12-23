#include "../common/modern/Lab.h"

using namespace modern;

class BufferDeviceAddress final : public Lab
{
public:
    explicit BufferDeviceAddress(const std::vector<std::string>& args)
        : Lab(args, "75  /  Buffer Device Address", "bufferDeviceAddress / scalarBlockLayout",
              "Archipelago\0Binary stars\0Helix\0", 3)
    {
        profile.Need(profile.v12.bufferDeviceAddress, "bufferDeviceAddress");
        profile.Need(profile.v13.shaderDemoteToHelperInvocation, "shaderDemoteToHelperInvocation");
        profile.Need(profile.v12.scalarBlockLayout, "scalarBlockLayout");
    }

    struct Node
    {
        float shade[3];
        float phase;
        VkDeviceAddress next;
    };
    static_assert(sizeof(Node) == 24, "scalar shader layout");

    VkPipelineLayout layout;
    VkPipeline pipeline;
    VkDeviceAddress head = 0;
    static constexpr uint32 count = 48;

    void Build() override
    {
        // Nodes in two distinct allocations are interleaved in a single linked list.
        Buffer* buffers[2];
        VkDeviceAddress addresses[2];
        for (int i = 0; i < 2; ++i) {
            buffers[i] = NewBuffer(sizeof(Node) * (count / 2),
                VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
            VkBufferDeviceAddressInfo info{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
            info.buffer = buffers[i]->buffer;
            addresses[i] = MODERN_DEVICE(vkGetBufferDeviceAddress)(m_Device, &info);
            if (!addresses[i]) throw std::runtime_error("No device address");
            MODERN_CHECK(buffers[i]->Map());
        }
        for (uint32 i = 0; i < count; ++i) {
            auto& node = static_cast<Node*>(buffers[i % 2]->mapped)[i / 2];
            const float t = float(i) / count;
            node.shade[0] = 0.15f + t * 0.85f;
            node.shade[1] = 0.90f - t * 0.55f;
            node.shade[2] = 1.00f - t * 0.84f;
            node.phase = t;
            node.next = addresses[(i + 1) % 2] + ((i + 1) % count / 2) * sizeof(Node);
        }
        head = addresses[0];
        layout = Layout();
        pipeline = Graphics(layout, "75_BufferDeviceAddress/Trail.vert", "75_BufferDeviceAddress/Glow.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        Push params = Params();
        std::memcpy(params.data, &head, sizeof(head));
        const uint32 visible = 8 + uint32(value * (count - 8));
        stats = std::to_string(visible) + " linked nodes / 2 buffers";
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 6, visible, 0, 0);
        End(cmd);
    }
};

MODERN_DEMO(BufferDeviceAddress)
