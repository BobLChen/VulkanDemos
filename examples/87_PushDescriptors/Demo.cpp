#include "../common/modern/Lab.h"

using namespace modern;

// 布局声明推送描述符。每次调度在命令缓冲中写入输出图像和本档颜色，无需从描述符池分配集合。
class PushDescriptorsDemo final : public Lab
{
public:
    explicit PushDescriptorsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "87  /  Push Descriptors", "Push descriptors / maintenance6", "Cyan\0Vermilion\0Lime\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
#if PLATFORM_ANDROID
        deviceExtensions.push_back(VK_KHR_PUSH_DESCRIPTOR_EXTENSION_NAME);
#else
        apiVersion = VK_API_VERSION_1_4;
#endif
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
#if PLATFORM_ANDROID
        // 这条 KHR 路径只需要推送描述符扩展，不要求 1.4 的两个功能位。
        return nullptr;
#else
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan14Features supportedVulkan14 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES};
        supported.pNext = &supportedVulkan14;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan14.maintenance6)
        {
            return "maintenance6";
        }
        if (!supportedVulkan14.pushDescriptor)
        {
            return "pushDescriptor";
        }

        m_Vulkan14.maintenance6 = VK_TRUE;
        m_Vulkan14.pushDescriptor = VK_TRUE;
        return nullptr;
#endif
    }

    virtual void Build() override
    {
        const VkDescriptorSetLayoutBinding descriptorBindings[] = {
            {0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
            {1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
        VkDescriptorSetLayoutCreateInfo layoutInfo = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        layoutInfo.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR;
        layoutInfo.bindingCount = 2;
        layoutInfo.pBindings = descriptorBindings;
        VkDescriptorSetLayout set = VK_NULL_HANDLE;
        MODERN_CHECK(vkCreateDescriptorSetLayout(m_Device, &layoutInfo, nullptr, &set));
        Defer(
            [this, set]()
            {
                vkDestroyDescriptorSetLayout(m_Device, set, nullptr);
            });

        m_Layout = Layout({set});
        float colors[3][4] = {{.12f, .87f, .97f, 4.f}, {1.f, .26f, .14f, 7.f}, {.72f, .95f, .09f, 11.f}};
        for (int i = 0; i < 3; ++i)
        {
            m_Themes[i] = NewBuffer(16, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, colors[i]);
        }

        VkComputePipelineCreateInfo computeInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        computeInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        computeInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        computeInfo.stage.module = Module("87_PushDescriptors/Portal.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        computeInfo.stage.pName = "main";
        computeInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &computeInfo, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
        VkDescriptorImageInfo image{VK_NULL_HANDLE, m_Canvas->descriptorInfo.imageView, VK_IMAGE_LAYOUT_GENERAL};
        VkDescriptorBufferInfo data{m_Themes[m_Mode]->buffer, 0, 16};
        VkWriteDescriptorSet writes[2] = {};
        writes[0].sType = writes[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        writes[0].descriptorCount = writes[1].descriptorCount = 1;
        writes[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        writes[0].pImageInfo = &image;
        writes[1].dstBinding = 1;
        writes[1].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        writes[1].pBufferInfo = &data;
        const auto p = Params();
#if PLATFORM_ANDROID
        MODERN_DEVICE(vkCmdPushDescriptorSetKHR)(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 2, writes);
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        m_Stats = "Push via KHR / no pool";
#else
        VkPushDescriptorSetInfo set{VK_STRUCTURE_TYPE_PUSH_DESCRIPTOR_SET_INFO};
        set.layout = m_Layout;
        set.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
        set.descriptorWriteCount = 2;
        set.pDescriptorWrites = writes;
        MODERN_DEVICE(vkCmdPushDescriptorSet2)(cmd, &set);
        VkPushConstantsInfo constants{VK_STRUCTURE_TYPE_PUSH_CONSTANTS_INFO};
        constants.layout = m_Layout;
        constants.stageFlags = VK_SHADER_STAGE_ALL;
        constants.size = sizeof(p);
        constants.pValues = &p;
        MODERN_DEVICE(vkCmdPushConstants2)(cmd, &constants);
        m_Stats = "Push via core 1.4 / no pool";
#endif
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
    }

private:
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    Buffer*                         m_Themes[3] = {};
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<PushDescriptorsDemo>(cmdLine);
}
