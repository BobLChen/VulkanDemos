#include "../common/modern/Lab.h"

using namespace modern;

// 对照首次创建与从二进制重新创建的着色器。Record 直接绑定计算阶段的对象，
// 资源接口仍由布局约定。
class ShaderObjectsDemo final : public Lab
{
public:
    explicit ShaderObjectsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "82  /  Shader Objects", "VK_EXT_shader_object", "Spirals\0Hex cells\0Reloaded binary\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_shader_object");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceShaderObjectFeaturesEXT supportedObject = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT};
        supported.pNext = &supportedObject;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedObject.shaderObject)
        {
            return "shaderObject";
        }

        m_Object.shaderObject = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Object;
        m_Object.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        // The storage image at binding 0 is the image written by the compute shader.
        const VkDescriptorSetLayoutBinding output = {0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1,
            VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
        VkDescriptorSetLayout binding = SetLayout({output});
        m_Table = Allocate(binding, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}});
        WriteImage(m_Table, 0, m_Canvas, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_IMAGE_LAYOUT_GENERAL);
        m_Layout = Layout({binding});

        VkPushConstantRange range{VK_SHADER_STAGE_ALL, 0, sizeof(Push)};
        VkShaderCreateInfoEXT info{VK_STRUCTURE_TYPE_SHADER_CREATE_INFO_EXT};
        info.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        info.pName = "main";
        info.setLayoutCount = 1;
        info.pSetLayouts = &binding;
        info.pushConstantRangeCount = 1;
        info.pPushConstantRanges = &range;
        auto create = [&](int i, const void* bytes, size_t size, VkShaderCodeTypeEXT type)
        {
            info.codeType = type;
            info.pCode = bytes;
            info.codeSize = size;
            MODERN_CHECK(MODERN_DEVICE(vkCreateShadersEXT)(m_Device, 1, &info, nullptr, &m_Shaders[i]));
            Defer(
                [this, i]()
                {
                    MODERN_DEVICE(vkDestroyShaderEXT)(m_Device, m_Shaders[i], nullptr);
                });
        };
        const auto spiral = Code("82_ShaderObjects/Spiral.comp"), cells = Code("82_ShaderObjects/Cells.comp");
        create(0, spiral.data(), spiral.size() * 4, VK_SHADER_CODE_TYPE_SPIRV_EXT);
        create(1, cells.data(), cells.size() * 4, VK_SHADER_CODE_TYPE_SPIRV_EXT);
        auto get = MODERN_DEVICE(vkGetShaderBinaryDataEXT);
        size_t size = 0;
        MODERN_CHECK(get(m_Device, m_Shaders[0], &size, nullptr));

        struct alignas(16) Block
        {
            uint8 bytes[16];
        };

        std::vector<Block> binary((size + 15) / 16);
        MODERN_CHECK(get(m_Device, m_Shaders[0], &size, binary.data()));
        create(2, binary.data(), size, VK_SHADER_CODE_TYPE_BINARY_EXT);
        m_Stats = "Driver binary / " + std::to_string(size) + " bytes";
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        VkShaderStageFlagBits stage = VK_SHADER_STAGE_COMPUTE_BIT;
        MODERN_DEVICE(vkCmdBindShadersEXT)(cmd, 1, &stage, &m_Shaders[m_Mode]);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const auto p = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
    }

private:
    VkPhysicalDeviceShaderObjectFeaturesEXT m_Object{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_OBJECT_FEATURES_EXT};
    VkShaderEXT                     m_Shaders[3] = {};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<ShaderObjectsDemo>(cmdLine);
}
