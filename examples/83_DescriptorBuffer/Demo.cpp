#include "../common/modern/Lab.h"

using namespace modern;

// 先查询布局大小和两处绑定偏移，再决定记录步幅。着色器使用的描述符字节由驱动编码。
class DescriptorBufferDemo final : public Lab
{
public:
    explicit DescriptorBufferDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "83  /  Descriptor Buffer", "VK_EXT_descriptor_buffer", "Coral\0Abyss\0Alternate\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_descriptor_buffer");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceDescriptorBufferFeaturesEXT supportedDb = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_BUFFER_FEATURES_EXT};
        supported.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedDb;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan12.bufferDeviceAddress)
        {
            return "bufferDeviceAddress";
        }
        if (!supportedDb.descriptorBuffer)
        {
            return "descriptorBuffer";
        }

        m_Vulkan12.bufferDeviceAddress = VK_TRUE;
        m_Db.descriptorBuffer = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Db;
        m_Db.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        auto props = Properties<VkPhysicalDeviceDescriptorBufferPropertiesEXT>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_BUFFER_PROPERTIES_EXT);
        const VkDescriptorSetLayoutBinding descriptorBindings[] = {
            {0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
            {1, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}};
        VkDescriptorSetLayoutCreateInfo layoutInfo = {VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
        layoutInfo.flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_DESCRIPTOR_BUFFER_BIT_EXT;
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
        VkDeviceSize size, imageOffset, paramsOffset;
        MODERN_DEVICE(vkGetDescriptorSetLayoutSizeEXT)(m_Device, set, &size);
        auto offset = MODERN_DEVICE(vkGetDescriptorSetLayoutBindingOffsetEXT);
        offset(m_Device, set, 0, &imageOffset);
        offset(m_Device, set, 1, &paramsOffset);
        const auto alignment = props.descriptorBufferOffsetAlignment;
        m_Stride = (size + alignment - 1) & ~(alignment - 1);
        m_Records = NewBuffer(2 * m_Stride,
            VK_BUFFER_USAGE_RESOURCE_DESCRIPTOR_BUFFER_BIT_EXT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
        MODERN_CHECK(m_Records->Map());
        float colors[2][4] = {{1.0f, .31f, .17f, 5.f}, {.07f, .72f, 1.f, 9.f}};
        for (int i = 0; i < 2; ++i)
        {
            uint8* start = static_cast<uint8*>(m_Records->mapped) + i * m_Stride;
            auto* data = NewBuffer(16,
                VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, colors[i]);
            VkDescriptorImageInfo image{VK_NULL_HANDLE, m_Canvas->descriptorInfo.imageView,
                VK_IMAGE_LAYOUT_GENERAL};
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
            const size_t bytes = m_DeviceFeatures.features.robustBufferAccess
                                     ? props.robustUniformBufferDescriptorSize
                                     : props.uniformBufferDescriptorSize;
            encode(m_Device, &get, bytes, start + paramsOffset);
        }

        VkComputePipelineCreateInfo computeInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        computeInfo.flags = VK_PIPELINE_CREATE_DESCRIPTOR_BUFFER_BIT_EXT;
        computeInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        computeInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        computeInfo.stage.module = Module("83_DescriptorBuffer/Bloom.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        computeInfo.stage.pName = "main";
        computeInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &computeInfo, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
        VkDescriptorBufferBindingInfoEXT binding{VK_STRUCTURE_TYPE_DESCRIPTOR_BUFFER_BINDING_INFO_EXT};
        binding.address = Address(m_Records);
        binding.usage = VK_BUFFER_USAGE_RESOURCE_DESCRIPTOR_BUFFER_BIT_EXT;
        MODERN_DEVICE(vkCmdBindDescriptorBuffersEXT)(cmd, 1, &binding);
        const uint32 index = 0;
        const VkDeviceSize offset = m_Stride * (m_Mode == 2 ? (int(m_Seconds * 2) % 2) : m_Mode);
        MODERN_DEVICE(vkCmdSetDescriptorBufferOffsetsEXT)(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1,
            &index, &offset);
        const auto p = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
        m_Stats = "Record offset " + std::to_string(offset) + " / stride " + std::to_string(m_Stride);
    }

private:
    VkPhysicalDeviceDescriptorBufferFeaturesEXT m_Db{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_BUFFER_FEATURES_EXT};
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    Buffer*                         m_Records = nullptr;
    VkDeviceSize                    m_Stride = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<DescriptorBufferDemo>(cmdLine);
}
