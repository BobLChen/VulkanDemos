#include "../common/modern/Lab.h"
#include "../common/modern/Kernel.h"

using namespace modern;

class ShaderObjects final : public Kernel
{
public:
    explicit ShaderObjects(const std::vector<std::string>& args)
        : Kernel(args, "82  /  Shader Objects", "VK_EXT_shader_object",
              "Spirals\0Hex cells\0Reloaded binary\0", 3)
    {
        Extension("VK_EXT_shader_object");
        profile.Attach(object);
        profile.Need(object.shaderObject, "shaderObject");
    }

    VkPhysicalDeviceShaderObjectFeaturesEXT object{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT};

    VkShaderEXT shaders[3] = {};

    void Build() override
    {
        Output();
        VkPushConstantRange range{VK_SHADER_STAGE_ALL, 0, sizeof(Push)};
        VkShaderCreateInfoEXT info{VK_STRUCTURE_TYPE_SHADER_CREATE_INFO_EXT};
        info.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        info.pName = "main";
        info.setLayoutCount = 1;
        info.pSetLayouts = &binding;
        info.pushConstantRangeCount = 1;
        info.pPushConstantRanges = &range;
        auto create = [&](int i, const void* bytes, size_t size, VkShaderCodeTypeEXT type) {
            info.codeType = type;
            info.pCode = bytes;
            info.codeSize = size;
            MODERN_CHECK(MODERN_DEVICE(vkCreateShadersEXT)(m_Device, 1, &info, nullptr, &shaders[i]));
            Defer([this, i]() { MODERN_DEVICE(vkDestroyShaderEXT)(m_Device, shaders[i], nullptr); });
        };
        const auto spiral = Code("82_ShaderObjects/Spiral.comp"), cells = Code("82_ShaderObjects/Cells.comp");
        create(0, spiral.data(), spiral.size() * 4, VK_SHADER_CODE_TYPE_SPIRV_EXT);
        create(1, cells.data(), cells.size() * 4, VK_SHADER_CODE_TYPE_SPIRV_EXT);
        auto get = MODERN_DEVICE(vkGetShaderBinaryDataEXT);
        size_t size = 0;
        MODERN_CHECK(get(m_Device, shaders[0], &size, nullptr));
        struct alignas(16) Block { uint8 bytes[16]; };
        std::vector<Block> binary((size + 15) / 16);
        MODERN_CHECK(get(m_Device, shaders[0], &size, binary.data()));
        create(2, binary.data(), size, VK_SHADER_CODE_TYPE_BINARY_EXT);
        stats = "Driver binary / " + std::to_string(size) + " bytes";
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        VkShaderStageFlagBits stage = VK_SHADER_STAGE_COMPUTE_BIT;
        MODERN_DEVICE(vkCmdBindShadersEXT)(cmd, 1, &stage, &shaders[mode]);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0, 1, &table, 0, nullptr);
        const auto p = Params();
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDispatch(cmd, (extent.width + 7) / 8, (extent.height + 7) / 8, 1);
    }
};

MODERN_DEMO(ShaderObjects)
