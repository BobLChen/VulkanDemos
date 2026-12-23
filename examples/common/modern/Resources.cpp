#include "Lab.h"
#include <cstring>
#include "Demo/FileManager.h"

namespace modern
{
    Buffer* Lab::NewBuffer(VkDeviceSize size, VkBufferUsageFlags usage, void* initial, VkMemoryPropertyFlags memory)
    {
        auto* buffer = Buffer::CreateBuffer(m_VulkanDevice, usage, memory, size, initial);
        Defer(
            [buffer]()
            {
                delete buffer;
            });
        return buffer;
    }

    Texture* Lab::NewImage(VkFormat format, VkImageUsageFlags usage, VkExtent2D size, VkSampleCountFlagBits samples,
        VkImageAspectFlags aspect)
    {
        if (!size.width)
        {
            size = m_Extent;
        }
        auto* image =
            Texture::Create2D(m_VulkanDevice, nullptr, format, aspect, size.width, size.height, usage, samples);
        Defer(
            [image]()
            {
                delete image;
            });
        return image;
    }

    std::vector<uint32> Lab::Code(const char* path)
    {
        const auto asset = std::string("assets/shaders/") + path + ".spv";
        uint8* data = nullptr;
        uint32 size = 0;
        if (!FileManager::ReadFile(asset, data, size))
        {
            throw std::runtime_error(asset);
        }
        std::unique_ptr<uint8[]> bytes(data);
        if (!size || size % 4)
        {
            throw std::runtime_error("Invalid SPIR-V size");
        }
        std::vector<uint32> words(size / 4);
        std::memcpy(words.data(), data, size);
        return words;
    }

    VkDeviceAddress Lab::Address(Buffer* buffer)
    {
        VkBufferDeviceAddressInfo info{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
        info.buffer = buffer->buffer;
        const auto result = MODERN_DEVICE(vkGetBufferDeviceAddress)(m_Device, &info);
        if (!result)
        {
            throw std::runtime_error("Device address unavailable");
        }
        return result;
    }

    VkShaderModule Lab::Module(const char* path, VkShaderStageFlagBits stage)
    {
        const auto asset = std::string("assets/shaders/") + path + ".spv";
        auto* module = Shader::Create(m_VulkanDevice, asset.c_str(), stage);
        if (!module)
        {
            throw std::runtime_error(asset);
        }
        Defer(
            [module]()
            {
                delete module;
            });
        return module->handle;
    }

    VkPipelineLayout Lab::Layout(std::vector<VkDescriptorSetLayout> sets, uint32 bytes, VkShaderStageFlags stages,
        VkPipelineLayoutCreateFlags flags)
    {
        VkPushConstantRange range = {stages, 0, bytes};
        VkPipelineLayoutCreateInfo info{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
        info.flags = flags;
        info.setLayoutCount = uint32(sets.size());
        info.pSetLayouts = sets.data();
        info.pushConstantRangeCount = bytes ? 1 : 0;
        info.pPushConstantRanges = &range;
        VkPipelineLayout layout;
        MODERN_CHECK(vkCreatePipelineLayout(m_Device, &info, nullptr, &layout));
        Defer(
            [this, layout]()
            {
                vkDestroyPipelineLayout(m_Device, layout, nullptr);
            });
        return layout;
    }

    VkDescriptorSetLayout Lab::SetLayout(std::vector<VkDescriptorSetLayoutBinding> bindings,
        VkDescriptorSetLayoutCreateFlags flags, const void* next)
    {
        VkDescriptorSetLayoutCreateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        info.pNext = next;
        info.flags = flags;
        info.bindingCount = uint32(bindings.size());
        info.pBindings = bindings.data();
        VkDescriptorSetLayout layout;
        MODERN_CHECK(vkCreateDescriptorSetLayout(m_Device, &info, nullptr, &layout));
        Defer(
            [this, layout]()
            {
                vkDestroyDescriptorSetLayout(m_Device, layout, nullptr);
            });
        return layout;
    }

    VkDescriptorSet Lab::Allocate(VkDescriptorSetLayout layout, std::vector<VkDescriptorPoolSize> sizes,
        VkDescriptorPoolCreateFlags flags, const void* next)
    {
        VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        poolInfo.maxSets = 1;
        poolInfo.flags = flags;
        poolInfo.poolSizeCount = uint32(sizes.size());
        poolInfo.pPoolSizes = sizes.data();
        VkDescriptorPool pool;
        MODERN_CHECK(vkCreateDescriptorPool(m_Device, &poolInfo, nullptr, &pool));
        Defer(
            [this, pool]()
            {
                vkDestroyDescriptorPool(m_Device, pool, nullptr);
            });
        VkDescriptorSetAllocateInfo info{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        info.pNext = next;
        info.descriptorPool = pool;
        info.descriptorSetCount = 1;
        info.pSetLayouts = &layout;
        VkDescriptorSet set;
        MODERN_CHECK(vkAllocateDescriptorSets(m_Device, &info, &set));
        return set;
    }

    void Lab::WriteImage(VkDescriptorSet set, uint32 binding, Texture* image, VkDescriptorType type,
        VkImageLayout layout, uint32 element)
    {
        VkDescriptorImageInfo view = image->descriptorInfo;
        view.imageLayout = layout;
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet = set;
        write.dstBinding = binding;
        write.dstArrayElement = element;
        write.descriptorCount = 1;
        write.descriptorType = type;
        write.pImageInfo = &view;
        vkUpdateDescriptorSets(m_Device, 1, &write, 0, nullptr);
    }

    void Lab::WriteBuffer(VkDescriptorSet set, uint32 binding, Buffer* buffer, VkDescriptorType type)
    {
        VkWriteDescriptorSet write{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet = set;
        write.dstBinding = binding;
        write.descriptorCount = 1;
        write.descriptorType = type;
        write.pBufferInfo = &buffer->descriptor;
        vkUpdateDescriptorSets(m_Device, 1, &write, 0, nullptr);
    }

    VkPipeline Lab::Own(VkPipeline pipeline)
    {
        Defer(
            [this, pipeline]()
            {
                vkDestroyPipeline(m_Device, pipeline, nullptr);
            });
        return pipeline;
    }

    GraphicsPipelineState::GraphicsPipelineState()
    {
        stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
        stages[0].pName = "main";
        stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[1].pName = "main";

        assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        viewport.viewportCount = 1;
        viewport.scissorCount = 1;
        rasterization.polygonMode = VK_POLYGON_MODE_FILL;
        rasterization.frontFace = VK_FRONT_FACE_CLOCKWISE;
        rasterization.lineWidth = 1.0f;
        multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
        depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;
        colorBlend.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT |
                                    VK_COLOR_COMPONENT_A_BIT;
        blend.attachmentCount = 1;
        blend.pAttachments = &colorBlend;
        dynamic.dynamicStateCount = 2;
        dynamic.pDynamicStates = viewportStates;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachmentFormats = &colorFormat;

        pipeline.pNext = &rendering;
        pipeline.stageCount = 2;
        pipeline.pStages = stages;
        pipeline.pVertexInputState = &vertexInput;
        pipeline.pInputAssemblyState = &assembly;
        pipeline.pViewportState = &viewport;
        pipeline.pRasterizationState = &rasterization;
        pipeline.pMultisampleState = &multisample;
        pipeline.pDepthStencilState = &depthStencil;
        pipeline.pColorBlendState = &blend;
        pipeline.pDynamicState = &dynamic;
    }
}
