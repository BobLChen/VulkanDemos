#include "../common/modern/Lab.h"
#include "../common/modern/Images.h"

using namespace modern;

// 一个三维图像派生出固定切面视图和切片范围视图。比较采样坐标与整数坐标如何指向相同深度。
class VolumeViewsDemo final : public Images
{
public:
    explicit VolumeViewsDemo(const std::vector<std::string>& cmdLine)
        : Images(cmdLine, "124  /  Volume Views", "3D sliced views / unified layouts / extended flags",
              "Plane 6\0Volume window\0Combine\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_EXT_image_2d_view_of_3d");
        deviceExtensions.push_back("VK_EXT_image_sliced_view_of_3d");
        deviceExtensions.push_back("VK_KHR_extended_flags");
        deviceExtensions.push_back("VK_KHR_unified_image_layouts");
        deviceExtensions.push_back("VK_KHR_maintenance11");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceImage2DViewOf3DFeaturesEXT supportedPlane = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_2D_VIEW_OF_3D_FEATURES_EXT};
        VkPhysicalDeviceImageSlicedViewOf3DFeaturesEXT supportedVolume = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_SLICED_VIEW_OF_3D_FEATURES_EXT};
        VkPhysicalDeviceExtendedFlagsFeaturesKHR supportedExtended = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_FLAGS_FEATURES_KHR};
        VkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR supportedUnify = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_UNIFIED_IMAGE_LAYOUTS_FEATURES_KHR};
        VkPhysicalDeviceMaintenance11FeaturesKHR supportedM11 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_11_FEATURES_KHR};
        supported.pNext = &supportedPlane;
        supportedPlane.pNext = &supportedVolume;
        supportedVolume.pNext = &supportedExtended;
        supportedExtended.pNext = &supportedUnify;
        supportedUnify.pNext = &supportedM11;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedPlane.image2DViewOf3D)
        {
            return "image2DViewOf3D";
        }
        if (!supportedPlane.sampler2DViewOf3D)
        {
            return "sampler2DViewOf3D";
        }
        if (!supportedVolume.imageSlicedViewOf3D)
        {
            return "imageSlicedViewOf3D";
        }
        if (!supportedExtended.extendedFlags)
        {
            return "extendedFlags";
        }
        if (!supportedUnify.unifiedImageLayouts)
        {
            return "unifiedImageLayouts";
        }
        if (!supportedM11.maintenance11)
        {
            return "maintenance11";
        }

        m_Plane.image2DViewOf3D = VK_TRUE;
        m_Plane.sampler2DViewOf3D = VK_TRUE;
        m_Volume.imageSlicedViewOf3D = VK_TRUE;
        m_Extended.extendedFlags = VK_TRUE;
        m_Unify.unifiedImageLayouts = VK_TRUE;
        m_M11.maintenance11 = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Plane;
        m_Plane.pNext = &m_Volume;
        m_Volume.pNext = &m_Extended;
        m_Extended.pNext = &m_Unify;
        m_Unify.pNext = &m_M11;
        m_M11.pNext = &m_Vulkan13;
        return nullptr;
    }

    static constexpr uint32 side = 128, slices = 16;

    virtual void Build() override
    {
        auto query = MODERN_INSTANCE(vkGetPhysicalDeviceQueueFamilyProperties2);
        uint32 count = 0;
        query(m_Gpu, &count, nullptr);
        std::vector<VkQueueFamilyProperties2> families(count, {VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2});
        VkQueueFamilyOptimalImageTransferGranularityPropertiesKHR optimal{
            VK_STRUCTURE_TYPE_QUEUE_FAMILY_OPTIMAL_IMAGE_TRANSFER_GRANULARITY_PROPERTIES_KHR};
        families.at(m_VulkanDevice->GetGraphicsQueue()->GetFamilyIndex()).pNext = &optimal;
        query(m_Gpu, &count, families.data());
        auto dim = optimal.optimalImageTransferGranularity;
        m_Stats = "Optimal transfer " + std::to_string(dim.width) + " x " + std::to_string(dim.height) + " x " +
                  std::to_string(dim.depth);

        VkImageCreateFlags2CreateInfoKHR flags{VK_STRUCTURE_TYPE_IMAGE_CREATE_FLAGS_2_CREATE_INFO_KHR};
        flags.flags = VK_IMAGE_CREATE_2_2D_VIEW_COMPATIBLE_BIT_EXT;
        VkImageUsageFlags2CreateInfoKHR usage{VK_STRUCTURE_TYPE_IMAGE_USAGE_FLAGS_2_CREATE_INFO_KHR, &flags};
        usage.usage = VK_IMAGE_USAGE_2_TRANSFER_DST_BIT_KHR | VK_IMAGE_USAGE_2_SAMPLED_BIT_KHR |
                      VK_IMAGE_USAGE_2_STORAGE_BIT_KHR;
        VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO, &usage};
        info.imageType = VK_IMAGE_TYPE_3D;
        info.format = VK_FORMAT_R8G8B8A8_UNORM;
        info.extent = {side, side, slices};
        info.mipLevels = info.arrayLayers = 1;
        info.samples = VK_SAMPLE_COUNT_1_BIT;
        m_Image = CreateImage(info);
        std::vector<uint8> texels(side * side * slices * 4);
        for (int z = 0; z < 16; ++z)
        {
            for (int y = 0; y < 128; ++y)
            {
                for (int x = 0; x < 128; ++x)
                {
                    auto* p = &texels[4 * (z * side * side + y * side + x)];
                    p[0] = uint8((x ^ y) + z * 8);
                    p[1] = uint8(x * 2);
                    p[2] = uint8((y * 2 + z * 24) % 256);
                    p[3] = 255;
                }
            }
        }
        m_Data = NewBuffer(texels.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT, texels.data());
        auto planeView = View(m_Image, info.format, VK_IMAGE_VIEW_TYPE_2D, nullptr, 1, 1, 6);
        VkImageViewSlicedCreateInfoEXT section{VK_STRUCTURE_TYPE_IMAGE_VIEW_SLICED_CREATE_INFO_EXT};
        section.sliceOffset = 4;
        section.sliceCount = 8;
        auto window = View(m_Image, info.format, VK_IMAGE_VIEW_TYPE_3D, &section);
        VkSamplerCreateInfo nearest{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        auto sampler = Sampler(nearest);
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
            {1, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
            {2, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}});
        m_Table =
            Allocate(set, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 2}, {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1}});
        WriteImage(m_Table, 0, m_Canvas);
        WriteView(m_Table, 1, planeView, sampler, VK_IMAGE_LAYOUT_GENERAL);
        WriteView(m_Table, 2, window, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_GENERAL, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE);
        m_Layout = Layout({set});

        VkComputePipelineCreateInfo computeInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        computeInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        computeInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        computeInfo.stage.module = Module("124_VolumeViews/Volume.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        computeInfo.stage.pName = "main";
        computeInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &computeInfo, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        if (!m_Frame)
        {
            Transition(cmd, m_Image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL);
            VkBufferImageCopy copy{};
            copy.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
            copy.imageExtent = {side, side, slices};
            vkCmdCopyBufferToImage(cmd, m_Data->buffer, m_Image, VK_IMAGE_LAYOUT_GENERAL, 1, &copy);
            Barrier(cmd, VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_READ_BIT);
        }
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
    }

private:
    VkPhysicalDeviceImage2DViewOf3DFeaturesEXT m_Plane{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_2D_VIEW_OF_3D_FEATURES_EXT};
    VkPhysicalDeviceImageSlicedViewOf3DFeaturesEXT m_Volume{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_IMAGE_SLICED_VIEW_OF_3D_FEATURES_EXT};
    VkPhysicalDeviceExtendedFlagsFeaturesKHR m_Extended{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_FLAGS_FEATURES_KHR};
    VkPhysicalDeviceUnifiedImageLayoutsFeaturesKHR m_Unify{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_UNIFIED_IMAGE_LAYOUTS_FEATURES_KHR};
    VkPhysicalDeviceMaintenance11FeaturesKHR m_M11{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MAINTENANCE_11_FEATURES_KHR};
    VkImage                         m_Image = VK_NULL_HANDLE;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    Buffer*                         m_Data = nullptr;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<VolumeViewsDemo>(cmdLine);
}
