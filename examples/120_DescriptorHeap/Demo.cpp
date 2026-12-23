#include "../common/modern/Lab.h"
#include "../common/modern/DeviceMemory.h"

using namespace modern;

// 依次计算堆记录的步幅、起始地址和索引。调度时绑定堆并推送索引，着色器按类型解释对应的字节。
class DescriptorHeapDemo final : public DeviceMemory
{
public:
    explicit DescriptorHeapDemo(const std::vector<std::string>& cmdLine)
        : DeviceMemory(cmdLine, "120  /  Descriptor Heap", "VK_EXT_descriptor_heap", "Mint\0Ultraviolet\0Amber\0",
              3)
    {
        apiVersion = VK_API_VERSION_1_4;
        deviceExtensions.push_back("VK_KHR_shader_untyped_pointers");
        deviceExtensions.push_back("VK_EXT_descriptor_heap");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceShaderUntypedPointersFeaturesKHR supportedPointers = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_UNTYPED_POINTERS_FEATURES_KHR};
        VkPhysicalDeviceVulkan14Features supportedVulkan14 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES};
        VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceDescriptorHeapFeaturesEXT supportedHeap = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_HEAP_FEATURES_EXT};
        supported.pNext = &supportedPointers;
        supportedPointers.pNext = &supportedVulkan14;
        supportedVulkan14.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedHeap;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedPointers.shaderUntypedPointers)
        {
            return "shaderUntypedPointers";
        }
        if (!supportedVulkan14.maintenance5)
        {
            return "maintenance5";
        }
        if (!supportedVulkan12.bufferDeviceAddress)
        {
            return "bufferDeviceAddress";
        }
        if (!supportedHeap.descriptorHeap)
        {
            return "descriptorHeap";
        }

        m_Pointers.shaderUntypedPointers = VK_TRUE;
        m_Vulkan14.maintenance5 = VK_TRUE;
        m_Vulkan12.bufferDeviceAddress = VK_TRUE;
        m_Heap.descriptorHeap = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Pointers;
        m_Pointers.pNext = &m_Heap;
        m_Heap.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        const auto limits = Properties<VkPhysicalDeviceDescriptorHeapPropertiesEXT>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_HEAP_PROPERTIES_EXT);
        const auto align = limits.resourceHeapAlignment;
        const auto stride = limits.bufferDescriptorSize;
        const auto first = (limits.imageDescriptorSize + stride - 1) / stride;
        const auto used = ((first + 3) * stride + align - 1) & ~(align - 1);
        const auto length = used + limits.minResourceHeapReservedRange;
        const auto allocation = AllocateBuffer(length + align - 1, VK_BUFFER_USAGE_2_DESCRIPTOR_HEAP_BIT_EXT, true);
        const auto start = (allocation.address + align - 1) & ~(align - 1);
        m_Binding.heapRange = {start, length};
        m_Binding.reservedRangeOffset = used;
        m_Binding.reservedRangeSize = limits.minResourceHeapReservedRange;

        auto* cpu = static_cast<uint8*>(allocation.cpu) + (start - allocation.address);
        VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        view.image = m_Canvas->image;
        view.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view.format = m_Canvas->format;
        view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
        VkImageDescriptorInfoEXT image{VK_STRUCTURE_TYPE_IMAGE_DESCRIPTOR_INFO_EXT};
        image.pView = &view;
        image.layout = VK_IMAGE_LAYOUT_GENERAL;
        VkResourceDescriptorInfoEXT resource{VK_STRUCTURE_TYPE_RESOURCE_DESCRIPTOR_INFO_EXT};
        resource.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        resource.data.pImage = &image;
        VkHostAddressRangeEXT target{cpu, size_t(limits.imageDescriptorSize)};
        auto encode = MODERN_DEVICE(vkWriteResourceDescriptorsEXT);
        MODERN_CHECK(encode(m_Device, 1, &resource, &target));
        float palettes[3][4] = {{.15f, .96f, .72f, 3.f}, {.55f, .28f, .98f, 7.f}, {1.f, .57f, .14f, 13.f}};
        for (int i = 0; i < 3; ++i)
        {
            m_Indices[i] = uint32(first) + i;
            auto* param = NewBuffer(16,
                VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT, palettes[i]);
            VkDeviceAddressRangeEXT data{Address(param), 16};
            resource.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            resource.data.pAddressRange = &data;
            target = {cpu + m_Indices[i] * stride, size_t(stride)};
            MODERN_CHECK(encode(m_Device, 1, &resource, &target));
        }

        VkPipelineCreateFlags2CreateInfo flags{VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO};
        flags.flags = VK_PIPELINE_CREATE_2_DESCRIPTOR_HEAP_BIT_EXT;

        VkComputePipelineCreateInfo computeInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        computeInfo.pNext = &flags;
        computeInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        computeInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        computeInfo.stage.module = Module("120_DescriptorHeap/Heap.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        computeInfo.stage.pName = "main";
        computeInfo.layout = VK_NULL_HANDLE;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &computeInfo, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
        MODERN_DEVICE(vkCmdBindResourceHeapEXT)(cmd, &m_Binding);
        Push p = Params();
        p.data[0] = float(m_Indices[m_Mode]);
        VkPushDataInfoEXT data{VK_STRUCTURE_TYPE_PUSH_DATA_INFO_EXT};
        data.data = {&p, sizeof(p)};
        MODERN_DEVICE(vkCmdPushDataEXT)(cmd, &data);
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
        m_Stats = "Raw descriptors / buffer index " + std::to_string(m_Indices[m_Mode]);
    }

private:
    VkPhysicalDeviceDescriptorHeapFeaturesEXT m_Heap{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_HEAP_FEATURES_EXT};
    VkPhysicalDeviceShaderUntypedPointersFeaturesKHR m_Pointers{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_UNTYPED_POINTERS_FEATURES_KHR};
    VkBindHeapInfoEXT               m_Binding{VK_STRUCTURE_TYPE_BIND_HEAP_INFO_EXT};
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    uint32                          m_Indices[3] = {};
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<DescriptorHeapDemo>(cmdLine);
}
