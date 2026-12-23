#include "../common/modern/Lab.h"

using namespace modern;

class DescriptorBuffer final : public Lab
{
public:
    explicit DescriptorBuffer(const std::vector<std::string>& args)
        : Lab(args, "83  /  Descriptor Buffer", "VK_EXT_descriptor_buffer",
              "Coral\0Abyss\0Alternate\0", 3)
    {
        profile.Need(profile.v12.bufferDeviceAddress, "bufferDeviceAddress");
        Extension("VK_EXT_descriptor_buffer");
        profile.Attach(db);
        profile.Need(db.descriptorBuffer, "descriptorBuffer");
    }

    VkPhysicalDeviceDescriptorBufferFeaturesEXT db{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_BUFFER_FEATURES_EXT};

    VkPipeline pipeline;
    VkPipelineLayout layout;
    Buffer* records;
    VkDeviceSize stride;

    void Build() override
    {
        auto props = Properties<VkPhysicalDeviceDescriptorBufferPropertiesEXT>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_BUFFER_PROPERTIES_EXT);
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
                              {1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}},
                             VK_DESCRIPTOR_SET_LAYOUT_CREATE_DESCRIPTOR_BUFFER_BIT_EXT);
        layout = Layout({set});
        VkDeviceSize size, imageOffset, paramsOffset;
        MODERN_DEVICE(vkGetDescriptorSetLayoutSizeEXT)(m_Device, set, &size);
        auto offset = MODERN_DEVICE(vkGetDescriptorSetLayoutBindingOffsetEXT);
        offset(m_Device, set, 0, &imageOffset);
        offset(m_Device, set, 1, &paramsOffset);
        const auto alignment = props.descriptorBufferOffsetAlignment;
        stride = (size + alignment - 1) & ~(alignment - 1);
        records = NewBuffer(2 * stride, VK_BUFFER_USAGE_RESOURCE_DESCRIPTOR_BUFFER_BIT_EXT |
                            VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
        MODERN_CHECK(records->Map());
        float colors[2][4] = {{1.0f, .31f, .17f, 5.f}, {.07f, .72f, 1.f, 9.f}};
        for (int i = 0; i < 2; ++i) {
            uint8* start = static_cast<uint8*>(records->mapped) + i * stride;
            auto* data = NewBuffer(16, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT |
                                    VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, colors[i]);
            VkDescriptorImageInfo image{VK_NULL_HANDLE, canvas->descriptorInfo.imageView, VK_IMAGE_LAYOUT_GENERAL};
            VkDescriptorGetInfoEXT get{VK_STRUCTURE_TYPE_DESCRIPTOR_GET_INFO_EXT};
            get.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
            get.data.pStorageImage = &image;
            auto encode = MODERN_DEVICE(vkGetDescriptorEXT);
            encode(m_Device, &get, props.storageImageDescriptorSize, start + imageOffset);
            VkDescriptorAddressInfoEXT address{VK_STRUCTURE_TYPE_DESCRIPTOR_ADDRESS_INFO_EXT};
            address.address = Address(data);
            address.range = 16;
            get.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            get.data.pUniformBuffer = &address;
            const size_t bytes = profile.root.features.robustBufferAccess ?
                props.robustUniformBufferDescriptorSize : props.uniformBufferDescriptorSize;
            encode(m_Device, &get, bytes, start + paramsOffset);
        }
        pipeline = Compute(layout, "83_DescriptorBuffer/Bloom.comp", nullptr, VK_PIPELINE_CREATE_DESCRIPTOR_BUFFER_BIT_EXT);
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        VkDescriptorBufferBindingInfoEXT binding{VK_STRUCTURE_TYPE_DESCRIPTOR_BUFFER_BINDING_INFO_EXT};
        binding.address = Address(records);
        binding.usage = VK_BUFFER_USAGE_RESOURCE_DESCRIPTOR_BUFFER_BIT_EXT;
        MODERN_DEVICE(vkCmdBindDescriptorBuffersEXT)(cmd, 1, &binding);
        const uint32 index = 0;
        const VkDeviceSize offset = stride * (mode == 2 ? (int(seconds * 2) % 2) : mode);
        MODERN_DEVICE(vkCmdSetDescriptorBufferOffsetsEXT)(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, layout,
                                                        0, 1, &index, &offset);
        const auto p = Params();
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDispatch(cmd, (extent.width + 7) / 8, (extent.height + 7) / 8, 1);
        stats = "Record offset " + std::to_string(offset) + " / stride " + std::to_string(stride);
    }
};

MODERN_DEMO(DescriptorBuffer)
