#include "Lab.h"
#include <cstring>
#include "Demo/FileManager.h"

namespace modern
{
    Buffer* Lab::NewBuffer(VkDeviceSize size, VkBufferUsageFlags usage, void* initial, VkMemoryPropertyFlags memory)
    {
        auto* buffer = Buffer::CreateBuffer(m_VulkanDevice, usage, memory, size, initial);
        Defer([buffer]() { delete buffer; });
        return buffer;
    }

    Texture* Lab::NewImage(VkFormat format, VkImageUsageFlags usage, VkExtent2D size,
                           VkSampleCountFlagBits samples, VkImageAspectFlags aspect)
    {
        if (!size.width) size = extent;
        auto* image = Texture::Create2D(m_VulkanDevice, nullptr, format, aspect, size.width, size.height, usage, samples);
        Defer([image]() { delete image; });
        return image;
    }

    std::vector<uint32> Lab::Code(const char* path)
    {
        const auto asset = std::string("assets/shaders/") + path + ".spv";
        uint8* data = nullptr;
        uint32 size = 0;
        if (!FileManager::ReadFile(asset, data, size)) throw std::runtime_error(asset);
        std::unique_ptr<uint8[]> bytes(data);
        if (!size || size % 4) throw std::runtime_error("Invalid SPIR-V size");
        std::vector<uint32> words(size / 4);
        std::memcpy(words.data(), data, size);
        return words;
    }

    VkDeviceAddress Lab::Address(Buffer* buffer)
    {
        VkBufferDeviceAddressInfo info{VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO};
        info.buffer = buffer->buffer;
        const auto result = MODERN_DEVICE(vkGetBufferDeviceAddress)(m_Device, &info);
        if (!result) throw std::runtime_error("Device address unavailable");
        return result;
    }

    VkShaderModule Lab::Module(const char* path, VkShaderStageFlagBits stage)
    {
        const auto asset = std::string("assets/shaders/") + path + ".spv";
        auto* module = Shader::Create(m_VulkanDevice, asset.c_str(), stage);
        if (!module) throw std::runtime_error(asset);
        Defer([module]() { delete module; });
        return module->handle;
    }

    VkPipelineLayout Lab::Layout(std::vector<VkDescriptorSetLayout> sets, uint32 bytes,
                                 VkShaderStageFlags stages, VkPipelineLayoutCreateFlags flags)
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
        Defer([this, layout]() { vkDestroyPipelineLayout(m_Device, layout, nullptr); });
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
        Defer([this, layout]() { vkDestroyDescriptorSetLayout(m_Device, layout, nullptr); });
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
        Defer([this, pool]() { vkDestroyDescriptorPool(m_Device, pool, nullptr); });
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
        Defer([this, pipeline]() { vkDestroyPipeline(m_Device, pipeline, nullptr); });
        return pipeline;
    }

    VkPipeline Lab::Graphics(VkPipelineLayout layout, const char* vertex, const char* fragment,
                             const Raster& raster, const char* task)
    {
        std::vector<VkPipelineShaderStageCreateInfo> shaders;
        auto stage = [&](const char* path, VkShaderStageFlagBits flag) {
            VkPipelineShaderStageCreateInfo info{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};
            info.stage = flag;
            info.module = Module(path, flag);
            info.pName = "main";
            shaders.push_back(info);
        };
        if (task) stage(task, VK_SHADER_STAGE_TASK_BIT_EXT);
        const bool mesh = std::strstr(vertex, ".mesh") != nullptr;
        stage(vertex, mesh ? VK_SHADER_STAGE_MESH_BIT_EXT : VK_SHADER_STAGE_VERTEX_BIT);
        stage(fragment, VK_SHADER_STAGE_FRAGMENT_BIT);

        VkPipelineVertexInputStateCreateInfo input{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        input.pNext = raster.vertexNext;
        input.vertexBindingDescriptionCount = uint32(raster.bindings.size());
        input.pVertexBindingDescriptions = raster.bindings.data();
        input.vertexAttributeDescriptionCount = uint32(raster.attributes.size());
        input.pVertexAttributeDescriptions = raster.attributes.data();
        VkPipelineInputAssemblyStateCreateInfo assembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
        assembly.topology = raster.topology;
        assembly.primitiveRestartEnable = raster.restart;
        VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        viewport.pNext = raster.viewportNext;
        viewport.viewportCount = viewport.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        rs.pNext = raster.rasterNext;
        rs.depthClampEnable = raster.clampDepth;
        rs.depthBiasEnable = raster.biasDepth;
        rs.polygonMode = raster.polygon;
        rs.lineWidth = raster.width;
        rs.frontFace = VK_FRONT_FACE_CLOCKWISE;
        VkPipelineMultisampleStateCreateInfo msaa{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        msaa.rasterizationSamples = raster.samples;
        VkPipelineDepthStencilStateCreateInfo depth{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        depth.depthTestEnable = depth.depthWriteEnable = raster.depth;
        depth.depthCompareOp = VK_COMPARE_OP_LESS;
        std::vector<VkPipelineColorBlendAttachmentState> attachments(raster.formats.size());
        for (auto& a : attachments) a.colorWriteMask = 0xf;
        VkPipelineColorBlendStateCreateInfo blend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        blend.attachmentCount = uint32(attachments.size());
        blend.pAttachments = attachments.data();
        VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
        dynamic.dynamicStateCount = uint32(raster.dynamic.size());
        dynamic.pDynamicStates = raster.dynamic.data();

        VkPipelineRenderingCreateInfo rendering{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
        rendering.colorAttachmentCount = uint32(raster.formats.size());
        rendering.pColorAttachmentFormats = raster.formats.data();
        rendering.depthAttachmentFormat = raster.depth ? VK_FORMAT_D32_SFLOAT : VK_FORMAT_UNDEFINED;
        rendering.pNext = raster.pipelineNext;
        VkGraphicsPipelineCreateInfo pipeline{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        pipeline.renderPass = raster.renderPass;
        pipeline.pNext = raster.renderPass ? raster.pipelineNext : &rendering;
        pipeline.stageCount = uint32(shaders.size());
        pipeline.pStages = shaders.data();
        pipeline.pVertexInputState = mesh || raster.noVertexInput ? nullptr : &input;
        pipeline.pInputAssemblyState = mesh ? nullptr : &assembly;
        pipeline.pViewportState = &viewport;
        pipeline.pRasterizationState = &rs;
        pipeline.pMultisampleState = &msaa;
        pipeline.pDepthStencilState = &depth;
        pipeline.pColorBlendState = &blend;
        pipeline.pDynamicState = &dynamic;
        pipeline.flags = raster.flags;
        pipeline.layout = layout;
        VkPipeline handle;
#if defined(VK_EXT_graphics_pipeline_library) && !PLATFORM_ANDROID
        if (raster.libraries) {
            if (mesh) throw std::runtime_error("This linker expects vertex + fragment");
            VkPipeline libraries[4] = {};
            const VkGraphicsPipelineLibraryFlagsEXT parts[] = {
                VK_GRAPHICS_PIPELINE_LIBRARY_VERTEX_INPUT_INTERFACE_BIT_EXT,
                VK_GRAPHICS_PIPELINE_LIBRARY_PRE_RASTERIZATION_SHADERS_BIT_EXT,
                VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_SHADER_BIT_EXT,
                VK_GRAPHICS_PIPELINE_LIBRARY_FRAGMENT_OUTPUT_INTERFACE_BIT_EXT};
            for (int i = 0; i < 4; ++i) {
                VkGraphicsPipelineLibraryCreateInfoEXT piece{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_LIBRARY_CREATE_INFO_EXT};
                piece.flags = parts[i];
                VkPipelineRenderingCreateInfo formats = rendering;
                if (i != 3) {
                    formats.colorAttachmentCount = 0;
                    formats.pColorAttachmentFormats = nullptr;
                }
                piece.pNext = &formats;
                VkGraphicsPipelineCreateInfo p{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
                p.flags = VK_PIPELINE_CREATE_LIBRARY_BIT_KHR;
                p.pNext = &piece;
                if (i == 0) {
                    p.pVertexInputState = &input;
                    p.pInputAssemblyState = &assembly;
                } else if (i == 1 || i == 2) {
                    p.layout = layout;
                    p.stageCount = 1;
                    p.pStages = &shaders[i - 1];
                    if (i == 1) {
                        p.pRasterizationState = &rs;
                        p.pViewportState = &viewport;
                        p.pDynamicState = &dynamic;
                    } else {
                        p.pDepthStencilState = &depth;
                        p.pMultisampleState = &msaa;
                    }
                } else {
                    p.pMultisampleState = &msaa;
                    p.pColorBlendState = &blend;
                }
                MODERN_CHECK(vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &p, nullptr, &libraries[i]));
                Own(libraries[i]);
            }
            VkPipelineLibraryCreateInfoKHR link{VK_STRUCTURE_TYPE_PIPELINE_LIBRARY_CREATE_INFO_KHR};
            link.libraryCount = 4;
            link.pLibraries = libraries;
            VkGraphicsPipelineCreateInfo executable{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
            executable.pNext = &link;
            executable.layout = layout;
            MODERN_CHECK(vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &executable, nullptr, &handle));
            return Own(handle);
        }
#endif
        MODERN_CHECK(vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipeline, nullptr, &handle));
        return Own(handle);
    }

    VkPipeline Lab::Compute(VkPipelineLayout layout, const char* path, const void* next,
                            VkPipelineCreateFlags flags, const void* shaderNext)
    {
        VkComputePipelineCreateInfo info{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        info.pNext = next;
        info.flags = flags;
        info.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        info.stage.pNext = shaderNext;
        info.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        info.stage.module = Module(path, VK_SHADER_STAGE_COMPUTE_BIT);
        info.stage.pName = "main";
        info.layout = layout;
        VkPipeline result;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &info, nullptr, &result));
        return Own(result);
    }

    void Lab::Draw(VkCommandBuffer cmd, VkPipeline pipeline, VkPipelineLayout layout, uint32 vertices,
                   uint32 instances, VkDescriptorSet set)
    {
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        if (set) vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &set, 0, nullptr);
        const auto params = Params();
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, vertices, instances, 0, 0);
    }

    void Lab::Dispatch(VkCommandBuffer cmd, VkPipeline pipeline, VkPipelineLayout layout, VkDescriptorSet set,
                       uint32 x, uint32 y)
    {
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
        if (set) vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0, 1, &set, 0, nullptr);
        const auto params = Params();
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDispatch(cmd, x ? x : (extent.width + 7) / 8, y ? y : (extent.height + 7) / 8, 1);
    }
}
