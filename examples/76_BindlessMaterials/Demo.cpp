#include "../common/modern/Lab.h"

using namespace modern;

// 比较三个数字。布局允许 32 个槽，分配时要 12 个，
// 只向前 8 个写入纹理。观察录制后对槽 0 的更新。
class BindlessMaterialsDemo final : public Lab
{
public:
    explicit BindlessMaterialsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "76  /  Bindless Materials", "descriptorIndexing / nonuniformEXT",
              "Studio\0Glazed ceramic\0Weave\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan13Features supportedVulkan13 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedVulkan12;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan12.descriptorIndexing)
        {
            return "descriptorIndexing";
        }
        if (!supportedVulkan12.runtimeDescriptorArray)
        {
            return "runtimeDescriptorArray";
        }
        if (!supportedVulkan12.descriptorBindingPartiallyBound)
        {
            return "descriptorBindingPartiallyBound";
        }
        if (!supportedVulkan12.descriptorBindingVariableDescriptorCount)
        {
            return "descriptorBindingVariableDescriptorCount";
        }
        if (!supportedVulkan12.shaderSampledImageArrayNonUniformIndexing)
        {
            return "shaderSampledImageArrayNonUniformIndexing";
        }
        if (!supportedVulkan12.descriptorBindingSampledImageUpdateAfterBind)
        {
            return "descriptorBindingSampledImageUpdateAfterBind";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan12.descriptorIndexing = VK_TRUE;
        m_Vulkan12.runtimeDescriptorArray = VK_TRUE;
        m_Vulkan12.descriptorBindingPartiallyBound = VK_TRUE;
        m_Vulkan12.descriptorBindingVariableDescriptorCount = VK_TRUE;
        m_Vulkan12.shaderSampledImageArrayNonUniformIndexing = VK_TRUE;
        m_Vulkan12.descriptorBindingSampledImageUpdateAfterBind = VK_TRUE;
        return nullptr;
    }

    void CreateMaterialTable()
    {
        VkDescriptorBindingFlags flags = VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT |
                                         VK_DESCRIPTOR_BINDING_VARIABLE_DESCRIPTOR_COUNT_BIT |
                                         VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT;
        VkDescriptorSetLayoutBindingFlagsCreateInfo info{
            VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO};
        info.bindingCount = 1;
        info.pBindingFlags = &flags;
        const VkDescriptorSetLayoutBinding descriptorBindings[] = {
            {0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 32, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}};
        VkDescriptorSetLayoutCreateInfo layoutInfo = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        layoutInfo.pNext = &info;
        layoutInfo.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT;
        layoutInfo.bindingCount = 1;
        layoutInfo.pBindings = descriptorBindings;
        VkDescriptorSetLayout array = VK_NULL_HANDLE;
        MODERN_CHECK(vkCreateDescriptorSetLayout(m_Device, &layoutInfo, nullptr, &array));
        Defer(
            [this, array]()
            {
                vkDestroyDescriptorSetLayout(m_Device, array, nullptr);
            });

        const uint32 capacity = 12;
        VkDescriptorSetVariableDescriptorCountAllocateInfo count{
            VK_STRUCTURE_TYPE_DESCRIPTOR_SET_VARIABLE_DESCRIPTOR_COUNT_ALLOCATE_INFO};
        count.descriptorSetCount = 1;
        count.pDescriptorCounts = &capacity;
        // Some mobile drivers reserve space for the layout maximum in the pool.
        // The set still has 12 accessible slots and only 8 are ever populated.
        VkDescriptorPoolSize poolSize = {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 32};
        VkDescriptorPoolCreateInfo poolInfo = {VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
        poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT;
        poolInfo.maxSets = 1;
        poolInfo.poolSizeCount = 1;
        poolInfo.pPoolSizes = &poolSize;
        VkDescriptorPool pool = VK_NULL_HANDLE;
        MODERN_CHECK(vkCreateDescriptorPool(m_Device, &poolInfo, nullptr, &pool));
        Defer(
            [this, pool]()
            {
                vkDestroyDescriptorPool(m_Device, pool, nullptr);
            });

        VkDescriptorSetAllocateInfo allocate = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        allocate.pNext = &count;
        allocate.descriptorPool = pool;
        allocate.descriptorSetCount = 1;
        allocate.pSetLayouts = &array;
        MODERN_CHECK(vkAllocateDescriptorSets(m_Device, &allocate, &m_Table));
        m_Layout = Layout({array});
    }

    void UploadTiles()
    {

        std::unique_ptr<vk_demo::DVKCommandBuffer> upload(
            vk_demo::DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool));
        for (uint32 i = 0; i < 8; ++i)
        {
            std::vector<uint8> pixels(64 * 64 * 4);
            for (int y = 0; y < 64; ++y)
            {
                for (int x = 0; x < 64; ++x)
                {
                    uint8* pixel = &pixels[(y * 64 + x) * 4];
                    const float band = ((x + y * (1 + i % 3)) / 5) % 2 ? 0.96f : 0.65f;
                    pixel[0] = uint8((35 + i * 31) * band);
                    pixel[1] = uint8((200 - i * 9) * band);
                    pixel[2] = uint8((245 - i * 29) * band);
                    pixel[3] = 255;
                }
            }
            auto* image = Texture::Create2D(pixels.data(), uint32(pixels.size()), VK_FORMAT_R8G8B8A8_UNORM, 64, 64,
                m_VulkanDevice, upload.get());
            Defer(
                [image]()
                {
                    delete image;
                });
            m_Tiles[i] = image;
            WriteImage(m_Table, 0, image, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
                VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, i);
        }
    }

    virtual void Build() override
    {
        CreateMaterialTable();
        UploadTiles();
        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("76_BindlessMaterials/Swatches.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo colorTarget = {VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        colorTarget.imageView = m_Canvas->imageView;
        colorTarget.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorTarget.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorTarget.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorTarget.clearValue.color = {{0.013f, 0.024f, 0.053f, 1.0f}};

        VkRenderingInfo rendering = {VK_STRUCTURE_TYPE_RENDERING_INFO};
        rendering.renderArea.extent = m_Extent;
        rendering.layerCount = 1;
        rendering.colorAttachmentCount = 1;
        rendering.pColorAttachments = &colorTarget;
        vkCmdBeginRendering(cmd, &rendering);
        Viewport(cmd);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
        // The draw is recorded but not submitted. Only slots [0,7] can be reached.
        const uint32 slot = uint32(m_Value * 7);
        VkDescriptorImageInfo texture = m_Tiles[slot]->descriptorInfo;
        texture.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        VkWriteDescriptorSet write = {VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        write.dstSet = m_Table;
        write.dstBinding = 0;
        write.dstArrayElement = 0;
        write.descriptorCount = 1;
        write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        write.pImageInfo = &texture;
        vkUpdateDescriptorSets(m_Device, 1, &write, 0, nullptr);
        m_Stats = "32 declared / 12 allocated / 8 used";
    }

private:
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    Texture*                        m_Tiles[8] = {};
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<BindlessMaterialsDemo>(cmdLine);
}
