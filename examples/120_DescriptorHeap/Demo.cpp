#include "../common/modern/Lab.h"
#include "../common/modern/DeviceMemory.h"

using namespace modern;

class DescriptorHeap final : public DeviceMemory
{
public:
    explicit DescriptorHeap(const std::vector<std::string>& args)
        : DeviceMemory(args, "120  /  Descriptor Heap", "VK_EXT_descriptor_heap",
              "Mint\0Ultraviolet\0Amber\0", 3)
    {
        profile.Core14();
        Extension("VK_KHR_shader_untyped_pointers");
        profile.Attach(pointers);
        profile.Need(pointers.shaderUntypedPointers,"shaderUntypedPointers");
        profile.Need(profile.v14.maintenance5, "maintenance5");
        profile.Need(profile.v12.bufferDeviceAddress, "bufferDeviceAddress");
        Extension("VK_EXT_descriptor_heap");
        profile.Attach(heap);
        profile.Need(heap.descriptorHeap, "descriptorHeap");
    }

    VkPhysicalDeviceDescriptorHeapFeaturesEXT heap{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_HEAP_FEATURES_EXT};

    VkPhysicalDeviceShaderUntypedPointersFeaturesKHR pointers{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_UNTYPED_POINTERS_FEATURES_KHR};
    VkBindHeapInfoEXT binding{VK_STRUCTURE_TYPE_BIND_HEAP_INFO_EXT};
    VkPipeline pipeline;
    uint32 indices[3];

    void Build() override
    {
        const auto limits = Properties<VkPhysicalDeviceDescriptorHeapPropertiesEXT>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_HEAP_PROPERTIES_EXT);
        const auto align = limits.resourceHeapAlignment;
        const auto stride = limits.bufferDescriptorSize;
        const auto first = (limits.imageDescriptorSize+stride-1) / stride;
        const auto used = ((first+3)*stride + align-1) & ~(align-1);
        const auto length = used + limits.minResourceHeapReservedRange;
        const auto allocation = AllocateBuffer(length+align-1, VK_BUFFER_USAGE_2_DESCRIPTOR_HEAP_BIT_EXT, true);
        const auto start = (allocation.address+align-1) & ~(align-1);
        binding.heapRange = {start,length};
        binding.reservedRangeOffset = used;
        binding.reservedRangeSize = limits.minResourceHeapReservedRange;

        auto* cpu = static_cast<uint8*>(allocation.cpu) + (start-allocation.address);
        VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
        view.image = canvas->image;
        view.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view.format = canvas->format;
        view.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT,0,1,0,1};
        VkImageDescriptorInfoEXT image{VK_STRUCTURE_TYPE_IMAGE_DESCRIPTOR_INFO_EXT};
        image.pView = &view;
        image.layout = VK_IMAGE_LAYOUT_GENERAL;
        VkResourceDescriptorInfoEXT resource{VK_STRUCTURE_TYPE_RESOURCE_DESCRIPTOR_INFO_EXT};
        resource.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        resource.data.pImage = &image;
        VkHostAddressRangeEXT target{cpu, size_t(limits.imageDescriptorSize)};
        auto encode = MODERN_DEVICE(vkWriteResourceDescriptorsEXT);
        MODERN_CHECK(encode(m_Device,1,&resource,&target));
        float palettes[3][4] = {{.15f,.96f,.72f,3.f},{.55f,.28f,.98f,7.f},{1.f,.57f,.14f,13.f}};
        for (int i = 0; i < 3; ++i) {
            indices[i] = uint32(first)+i;
            auto* param = NewBuffer(16,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT,
                                    palettes[i]);
            VkDeviceAddressRangeEXT data{Address(param),16};
            resource.type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            resource.data.pAddressRange = &data;
            target = {cpu + indices[i]*stride,size_t(stride)};
            MODERN_CHECK(encode(m_Device,1,&resource,&target));
        }

        VkPipelineCreateFlags2CreateInfo flags{VK_STRUCTURE_TYPE_PIPELINE_CREATE_FLAGS_2_CREATE_INFO};
        flags.flags = VK_PIPELINE_CREATE_2_DESCRIPTOR_HEAP_BIT_EXT;
        pipeline = Compute(VK_NULL_HANDLE,"120_DescriptorHeap/Heap.comp",&flags);
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd,VK_IMAGE_LAYOUT_GENERAL);
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_COMPUTE,pipeline);
        MODERN_DEVICE(vkCmdBindResourceHeapEXT)(cmd,&binding);
        Push p = Params();
        p.data[0] = float(indices[mode]);
        VkPushDataInfoEXT data{VK_STRUCTURE_TYPE_PUSH_DATA_INFO_EXT};
        data.data = {&p,sizeof(p)};
        MODERN_DEVICE(vkCmdPushDataEXT)(cmd,&data);
        vkCmdDispatch(cmd,(extent.width+7)/8,(extent.height+7)/8,1);
        stats = "Raw descriptors / buffer index " + std::to_string(indices[mode]);
    }
};

MODERN_DEMO(DescriptorHeap)
