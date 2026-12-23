#include "AndroidPresentation.h"
#include "Demo/DVKTexture.h"
#include "Demo/DVKUtils.h"

AndroidPresentation::AndroidPresentation(std::shared_ptr<VulkanDevice> gpu,
        const VkSwapchainCreateInfoKHR& info, VkExtent2D logical, std::vector<VkImage>& images)
    : device(gpu->GetInstanceHandle()), frames(images.size())
{
    const auto count = static_cast<uint32>(images.size());
    VkCommandPoolCreateInfo commands = {VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    commands.queueFamilyIndex = gpu->GetGraphicsQueue()->GetFamilyIndex();
    VERIFYVULKANRESULT(vkCreateCommandPool(device, &commands, VULKAN_CPU_ALLOCATOR, &pool));

    VkDescriptorPoolSize size = {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, count};
    VkDescriptorPoolCreateInfo desc = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    desc.poolSizeCount = 1;
    desc.pPoolSizes = &size;
    desc.maxSets = count;
    VERIFYVULKANRESULT(vkCreateDescriptorPool(device, &desc, VULKAN_CPU_ALLOCATOR, &descriptors));

    VkDescriptorSetLayoutBinding binding = {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT};
    VkDescriptorSetLayoutCreateInfo bindings = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    bindings.bindingCount = 1;
    bindings.pBindings = &binding;
    VERIFYVULKANRESULT(vkCreateDescriptorSetLayout(device, &bindings, VULKAN_CPU_ALLOCATOR, &setLayout));
    CreatePipeline(info);

    for (uint32 i = 0; i < count; ++i) {
        auto& frame = frames[i];
        VkImageViewCreateInfo view = {VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        view.image = images[i];
        view.format = info.imageFormat;
        view.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        VERIFYVULKANRESULT(vkCreateImageView(device, &view, VULKAN_CPU_ALLOCATOR, &frame.view));

        VkFramebufferCreateInfo fb = {VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};
        fb.renderPass = pass;
        fb.width = info.imageExtent.width;
        fb.height = info.imageExtent.height;
        fb.layers = 1;
        fb.attachmentCount = 1;
        fb.pAttachments = &frame.view;
        VERIFYVULKANRESULT(vkCreateFramebuffer(device, &fb, VULKAN_CPU_ALLOCATOR, &frame.framebuffer));

        frame.color.reset(vk_demo::DVKTexture::CreateRenderTarget(
            gpu, info.imageFormat, VK_IMAGE_ASPECT_COLOR_BIT, logical.width, logical.height,
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT));
        images[i] = frame.color->image;

        VkDescriptorSet set;
        VkDescriptorSetAllocateInfo allocation = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        allocation.descriptorPool = descriptors;
        allocation.descriptorSetCount = 1;
        allocation.pSetLayouts = &setLayout;
        VERIFYVULKANRESULT(vkAllocateDescriptorSets(device, &allocation, &set));
        VkWriteDescriptorSet write = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet = set;
        write.descriptorCount = 1;
        write.descriptorType = binding.descriptorType;
        write.pImageInfo = &frame.color->descriptorInfo;
        vkUpdateDescriptorSets(device, 1, &write, 0, nullptr);

        VkCommandBufferAllocateInfo alloc = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        alloc.commandPool = pool;
        alloc.commandBufferCount = 1;
        alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        VERIFYVULKANRESULT(vkAllocateCommandBuffers(device, &alloc, &frame.command));
        Record(frame, set, info);
    }
}

void AndroidPresentation::CreatePipeline(const VkSwapchainCreateInfoKHR& info)
{
    VkAttachmentDescription color = {};
    color.format = info.imageFormat;
    color.samples = VK_SAMPLE_COUNT_1_BIT;
    color.loadOp = color.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    color.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    color.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    color.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    VkAttachmentReference reference = {0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass = {};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &reference;
    VkRenderPassCreateInfo render = {VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};
    render.attachmentCount = 1;
    render.pAttachments = &color;
    render.subpassCount = 1;
    render.pSubpasses = &subpass;
    // The initial transition must wait for the acquired image at the semaphore wait stage.
    VkSubpassDependency acquire = {};
    acquire.srcSubpass = VK_SUBPASS_EXTERNAL;
    acquire.dstSubpass = 0;
    acquire.srcStageMask = acquire.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    acquire.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    render.dependencyCount = 1;
    render.pDependencies = &acquire;
    VERIFYVULKANRESULT(vkCreateRenderPass(device, &render, VULKAN_CPU_ALLOCATOR, &pass));

    VkPushConstantRange rotation = {VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(uint32)};
    VkPipelineLayoutCreateInfo config = {VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    config.pSetLayouts = &setLayout;
    config.setLayoutCount = 1;
    config.pushConstantRangeCount = 1;
    config.pPushConstantRanges = &rotation;
    VERIFYVULKANRESULT(vkCreatePipelineLayout(device, &config, VULKAN_CPU_ALLOCATOR, &layout));

    VkPipelineShaderStageCreateInfo stages[2] = {};
    for (auto& stage : stages) {
        stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stage.pName = "main";
    }
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vk_demo::LoadSPIPVShader(device, "shaders/present.vert.spv");
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = vk_demo::LoadSPIPVShader(device, "shaders/present.frag.spv");
    VkPipelineVertexInputStateCreateInfo vertices = {VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    VkPipelineInputAssemblyStateCreateInfo assembly = {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkViewport vp = {0, 0, float(info.imageExtent.width), float(info.imageExtent.height), 0, 1};
    VkRect2D scissor = {{0, 0}, info.imageExtent};
    VkPipelineViewportStateCreateInfo viewport = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewport.viewportCount = viewport.scissorCount = 1;
    viewport.pViewports = &vp;
    viewport.pScissors = &scissor;
    VkPipelineRasterizationStateCreateInfo raster = {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.lineWidth = 1;
    VkPipelineMultisampleStateCreateInfo ms = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineColorBlendAttachmentState channels = {};
    channels.colorWriteMask = 0xf;
    VkPipelineColorBlendStateCreateInfo blend = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    blend.attachmentCount = 1;
    blend.pAttachments = &channels;
    VkGraphicsPipelineCreateInfo pipe = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    pipe.stageCount = 2;
    pipe.pStages = stages;
    pipe.pVertexInputState = &vertices;
    pipe.pInputAssemblyState = &assembly;
    pipe.pViewportState = &viewport;
    pipe.pRasterizationState = &raster;
    pipe.pMultisampleState = &ms;
    pipe.pColorBlendState = &blend;
    pipe.layout = layout;
    pipe.renderPass = pass;
    VERIFYVULKANRESULT(vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipe, VULKAN_CPU_ALLOCATOR, &pipeline));
    for (const auto& stage : stages) {
        vkDestroyShaderModule(device, stage.module, VULKAN_CPU_ALLOCATOR);
    }
}

void AndroidPresentation::Record(const Frame& frame, VkDescriptorSet set, const VkSwapchainCreateInfoKHR& info)
{
    const auto cmd = frame.command;
    VkCommandBufferBeginInfo begin = {VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    VERIFYVULKANRESULT(vkBeginCommandBuffer(cmd, &begin));
    VkImageMemoryBarrier barrier = {VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    barrier.image = frame.color->image;
    barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
    barrier.oldLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    barrier.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_TRANSFER_READ_BIT;
    barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_TRANSFER_BIT,
                         VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);

    VkRenderPassBeginInfo render = {VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    render.renderPass = pass;
    render.framebuffer = frame.framebuffer;
    render.renderArea.extent = info.imageExtent;
    vkCmdBeginRenderPass(cmd, &render, VK_SUBPASS_CONTENTS_INLINE);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &set, 0, nullptr);
    const uint32 transform = info.preTransform;
    vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(transform), &transform);
    vkCmdDraw(cmd, 3, 1, 0, 0);
    vkCmdEndRenderPass(cmd);
    VERIFYVULKANRESULT(vkEndCommandBuffer(cmd));
}

void AndroidPresentation::Append(VkSubmitInfo& submit, uint32 index)
{
    submission.assign(submit.pCommandBuffers, submit.pCommandBuffers + submit.commandBufferCount);
    submission.push_back(frames[index].command);
    submit.pCommandBuffers = submission.data();
    submit.commandBufferCount = static_cast<uint32>(submission.size());
}

AndroidPresentation::~AndroidPresentation()
{
    vkDestroyCommandPool(device, pool, VULKAN_CPU_ALLOCATOR);
    vkDestroyDescriptorPool(device, descriptors, VULKAN_CPU_ALLOCATOR);
    for (auto& frame : frames) {
        vkDestroyFramebuffer(device, frame.framebuffer, VULKAN_CPU_ALLOCATOR);
        vkDestroyImageView(device, frame.view, VULKAN_CPU_ALLOCATOR);
    }
    vkDestroyPipeline(device, pipeline, VULKAN_CPU_ALLOCATOR);
    vkDestroyPipelineLayout(device, layout, VULKAN_CPU_ALLOCATOR);
    vkDestroyDescriptorSetLayout(device, setLayout, VULKAN_CPU_ALLOCATOR);
    vkDestroyRenderPass(device, pass, VULKAN_CPU_ALLOCATOR);
}
