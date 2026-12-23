#include "../common/modern/Lab.h"
#include "../common/modern/Video.h"

using namespace modern;

// 每种解码标准分别查询队列、能力和格式，再创建会话并绑定内存。
// 画面展示能力数据，实际解码见 146 号。
class VideoDecodeDemo final : public Video
{
public:
    explicit VideoDecodeDemo(const std::vector<std::string>& cmdLine)
        : Video(cmdLine, "144  /  Video Decode", "KHR_video_decode_queue / inline parameters",
              "H264\0H265\0AV1\0VP9\0", 4)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_video_queue");
        deviceExtensions.push_back("VK_KHR_video_decode_queue");
        deviceExtensions.push_back("VK_KHR_video_maintenance1");
        deviceExtensions.push_back("VK_KHR_video_maintenance2");
        deviceExtensions.push_back("VK_KHR_video_decode_h264");
        deviceExtensions.push_back("VK_KHR_video_decode_h265");
        deviceExtensions.push_back("VK_KHR_video_decode_av1");
        deviceExtensions.push_back("VK_KHR_video_decode_vp9");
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
        VkPhysicalDeviceVideoMaintenance1FeaturesKHR supportedFirst = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_MAINTENANCE_1_FEATURES_KHR};
        VkPhysicalDeviceVideoMaintenance2FeaturesKHR supportedSecond = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_MAINTENANCE_2_FEATURES_KHR};
        VkPhysicalDeviceVideoDecodeVP9FeaturesKHR supportedFeatureVP9 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_DECODE_VP9_FEATURES_KHR};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedFirst;
        supportedFirst.pNext = &supportedSecond;
        supportedSecond.pNext = &supportedFeatureVP9;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedFirst.videoMaintenance1)
        {
            return "videoMaintenance1";
        }
        if (!supportedSecond.videoMaintenance2)
        {
            return "videoMaintenance2";
        }
        if (!supportedFeatureVP9.videoDecodeVP9)
        {
            return "videoDecodeVP9";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_First.videoMaintenance1 = VK_TRUE;
        m_Second.videoMaintenance2 = VK_TRUE;
        m_FeatureVP9.videoDecodeVP9 = VK_TRUE;

        m_DeviceFeatures.pNext = &m_First;
        m_First.pNext = &m_Second;
        m_Second.pNext = &m_FeatureVP9;
        m_FeatureVP9.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        {
            VkVideoDecodeH264ProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_PROFILE_INFO_KHR};
            codec.stdProfileIdc = STD_VIDEO_H264_PROFILE_IDC_MAIN;
            codec.pictureLayout = VK_VIDEO_DECODE_H264_PICTURE_LAYOUT_PROGRESSIVE_KHR;
            VkVideoDecodeH264CapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_CAPABILITIES_KHR};
            CreateDecodeSession(VK_VIDEO_CODEC_OPERATION_DECODE_H264_BIT_KHR, &codec, &caps);
        }
        {
            VkVideoDecodeH265ProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_DECODE_H265_PROFILE_INFO_KHR};
            codec.stdProfileIdc = STD_VIDEO_H265_PROFILE_IDC_MAIN;
            VkVideoDecodeH265CapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_DECODE_H265_CAPABILITIES_KHR};
            CreateDecodeSession(VK_VIDEO_CODEC_OPERATION_DECODE_H265_BIT_KHR, &codec, &caps);
        }
        {
            VkVideoDecodeAV1ProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_DECODE_AV1_PROFILE_INFO_KHR};
            codec.stdProfile = STD_VIDEO_AV1_PROFILE_MAIN;
            VkVideoDecodeAV1CapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_DECODE_AV1_CAPABILITIES_KHR};
            CreateDecodeSession(VK_VIDEO_CODEC_OPERATION_DECODE_AV1_BIT_KHR, &codec, &caps);
        }
        {
            VkVideoDecodeVP9ProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_DECODE_VP9_PROFILE_INFO_KHR};
            codec.stdProfile = STD_VIDEO_VP9_PROFILE_0;
            VkVideoDecodeVP9CapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_DECODE_VP9_CAPABILITIES_KHR};
            CreateDecodeSession(VK_VIDEO_CODEC_OPERATION_DECODE_VP9_BIT_KHR, &codec, &caps);
        }
        m_Layout = Layout();

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("144_VideoDecode/Profiles.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    void CreateDecodeSession(VkVideoCodecOperationFlagBitsKHR op, const void* profileInfo, void* codecCaps)
    {
        Session item;
        item.family = QueueFamily(op);
        VkVideoProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_PROFILE_INFO_KHR, profileInfo};
        codec.videoCodecOperation = op;
        codec.chromaSubsampling = VK_VIDEO_CHROMA_SUBSAMPLING_420_BIT_KHR;
        codec.lumaBitDepth = codec.chromaBitDepth = VK_VIDEO_COMPONENT_BIT_DEPTH_8_BIT_KHR;
        VkVideoDecodeCapabilitiesKHR dec{VK_STRUCTURE_TYPE_VIDEO_DECODE_CAPABILITIES_KHR, codecCaps};
        VkVideoCapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_CAPABILITIES_KHR};
        caps.pNext = &dec;
        MODERN_CHECK(MODERN_INSTANCE(vkGetPhysicalDeviceVideoCapabilitiesKHR)(m_Gpu, &codec, &caps));
        item.maximum = caps.maxCodedExtent;
        item.dpb = caps.maxDpbSlots;
        VkVideoSessionCreateInfoKHR create{VK_STRUCTURE_TYPE_VIDEO_SESSION_CREATE_INFO_KHR};
        create.queueFamilyIndex = item.family;
        create.pVideoProfile = &codec;
        create.pStdHeaderVersion = &caps.stdHeaderVersion;
        create.flags = VK_VIDEO_SESSION_CREATE_INLINE_QUERIES_BIT_KHR;
        create.maxCodedExtent = {1280, 720};
        uint32 referenceCount = 0;
        create.pictureFormat = Format(codec, VK_IMAGE_USAGE_VIDEO_DECODE_DST_BIT_KHR, item.formats);
        create.referencePictureFormat = Format(codec, VK_IMAGE_USAGE_VIDEO_DECODE_DPB_BIT_KHR, referenceCount);
        item.picture = create.pictureFormat;
        item.reference = create.referencePictureFormat;
        item.alignment = caps.minBitstreamBufferSizeAlignment;
        item.distinct = (dec.flags & VK_VIDEO_DECODE_CAPABILITY_DPB_AND_OUTPUT_DISTINCT_BIT_KHR) != 0;
        if (caps.maxDpbSlots && caps.maxActiveReferencePictures)
        {
            create.maxDpbSlots = create.maxActiveReferencePictures = 1;
        }
        if (op != VK_VIDEO_CODEC_OPERATION_DECODE_VP9_BIT_KHR)
        {
            create.flags |= VK_VIDEO_SESSION_CREATE_INLINE_SESSION_PARAMETERS_BIT_KHR;
        }
        MODERN_CHECK(MODERN_DEVICE(vkCreateVideoSessionKHR)(m_Device, &create, nullptr, &item.session));
        auto close = [this, handle = item.session]()
        {
            MODERN_DEVICE(vkDestroyVideoSessionKHR)(m_Device, handle, nullptr);
        };
        try
        {
            // 每块会话内存有自己的索引，由驱动返回。顺序号不能代替 memoryBindIndex。
            Bind(item);
        }
        catch (...)
        {
            close();
            throw;
        }
        Defer(close);
        m_Sessions.push_back(item);
    }

    virtual void Options() override
    {
        const Session& item = m_Sessions[m_Mode];
        ImGui::Text("Max %u x %u   DPB %u", item.maximum.width, item.maximum.height, item.dpb);
        ImGui::Text("Queue %u   Formats %u", item.family, item.formats);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        const Session& item = m_Sessions[m_Mode];
        m_Stats = "1280x720 / " + std::to_string(item.bytes / 1024) + " KB bound";
        Push p = Params();
        p.data[0] = float(item.maximum.width);
        p.data[1] = float(item.maximum.height);
        p.data[2] = float(item.dpb);
        p.data[3] = float(item.quality ? item.quality : item.formats);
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
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDraw(cmd, 3, 1, 0, 0);
        vkCmdEndRendering(cmd);
    }

    virtual bool CheckResult() override
    {
        return m_Sessions[m_Mode].session && m_Sessions[m_Mode].formats;
    }

private:
    VkPhysicalDeviceVideoMaintenance1FeaturesKHR m_First{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_MAINTENANCE_1_FEATURES_KHR};
    VkPhysicalDeviceVideoMaintenance2FeaturesKHR m_Second{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_MAINTENANCE_2_FEATURES_KHR};
    VkPhysicalDeviceVideoDecodeVP9FeaturesKHR m_FeatureVP9{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_DECODE_VP9_FEATURES_KHR};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<VideoDecodeDemo>(cmdLine);
}
