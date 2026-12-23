#include "../common/modern/Lab.h"
#include "../common/modern/Video.h"

using namespace modern;

// 沿编码能力链读出质量等级、刷新模式和量化图限制。
// 这里查询等级 0 的属性，实际编码见 146 号。
class VideoEncodeDemo final : public Video
{
public:
    explicit VideoEncodeDemo(const std::vector<std::string>& cmdLine)
        : Video(cmdLine, "145  /  Video Encode", "KHR_video_encode_queue / quality levels", "H264\0H265\0AV1\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_video_queue");
        deviceExtensions.push_back("VK_KHR_video_encode_queue");
        deviceExtensions.push_back("VK_KHR_video_maintenance1");
        deviceExtensions.push_back("VK_KHR_video_encode_feedback2");
        deviceExtensions.push_back("VK_KHR_video_encode_intra_refresh");
        deviceExtensions.push_back("VK_KHR_video_encode_quantization_map");
        deviceExtensions.push_back("VK_KHR_video_encode_h264");
        deviceExtensions.push_back("VK_KHR_video_encode_h265");
        deviceExtensions.push_back("VK_KHR_video_encode_av1");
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
        VkPhysicalDeviceVideoEncodeFeedback2FeaturesKHR supportedOptionFeedback2 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_FEEDBACK_2_FEATURES_KHR};
        VkPhysicalDeviceVideoEncodeIntraRefreshFeaturesKHR supportedOptionIntraRefresh = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_INTRA_REFRESH_FEATURES_KHR};
        VkPhysicalDeviceVideoEncodeQuantizationMapFeaturesKHR supportedOptionQuantizationMap = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_QUANTIZATION_MAP_FEATURES_KHR};
        VkPhysicalDeviceVideoEncodeAV1FeaturesKHR supportedFeatureAV1 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_AV1_FEATURES_KHR};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedFirst;
        supportedFirst.pNext = &supportedOptionFeedback2;
        supportedOptionFeedback2.pNext = &supportedOptionIntraRefresh;
        supportedOptionIntraRefresh.pNext = &supportedOptionQuantizationMap;
        supportedOptionQuantizationMap.pNext = &supportedFeatureAV1;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedFirst.videoMaintenance1)
        {
            return "videoMaintenance1";
        }
        if (!supportedOptionFeedback2.videoEncodeFeedback2)
        {
            return "videoEncodeFeedback2";
        }
        if (!supportedOptionIntraRefresh.videoEncodeIntraRefresh)
        {
            return "videoEncodeIntraRefresh";
        }
        if (!supportedOptionQuantizationMap.videoEncodeQuantizationMap)
        {
            return "videoEncodeQuantizationMap";
        }
        if (!supportedFeatureAV1.videoEncodeAV1)
        {
            return "videoEncodeAV1";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_First.videoMaintenance1 = VK_TRUE;
        m_OptionFeedback2.videoEncodeFeedback2 = VK_TRUE;
        m_OptionIntraRefresh.videoEncodeIntraRefresh = VK_TRUE;
        m_OptionQuantizationMap.videoEncodeQuantizationMap = VK_TRUE;
        m_FeatureAV1.videoEncodeAV1 = VK_TRUE;

        m_DeviceFeatures.pNext = &m_First;
        m_First.pNext = &m_OptionFeedback2;
        m_OptionFeedback2.pNext = &m_OptionIntraRefresh;
        m_OptionIntraRefresh.pNext = &m_OptionQuantizationMap;
        m_OptionQuantizationMap.pNext = &m_FeatureAV1;
        m_FeatureAV1.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        {
            VkVideoEncodeH264ProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H264_PROFILE_INFO_KHR};
            codec.stdProfileIdc = STD_VIDEO_H264_PROFILE_IDC_MAIN;
            VkVideoEncodeH264CapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H264_CAPABILITIES_KHR};
            VkVideoEncodeH264QualityLevelPropertiesKHR quality{
                VK_STRUCTURE_TYPE_VIDEO_ENCODE_H264_QUALITY_LEVEL_PROPERTIES_KHR};
            CreateEncodeSession(VK_VIDEO_CODEC_OPERATION_ENCODE_H264_BIT_KHR, &codec, &caps, &quality);
        }
        {
            VkVideoEncodeH265ProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H265_PROFILE_INFO_KHR};
            codec.stdProfileIdc = STD_VIDEO_H265_PROFILE_IDC_MAIN;
            VkVideoEncodeH265CapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H265_CAPABILITIES_KHR};
            VkVideoEncodeH265QualityLevelPropertiesKHR quality{
                VK_STRUCTURE_TYPE_VIDEO_ENCODE_H265_QUALITY_LEVEL_PROPERTIES_KHR};
            CreateEncodeSession(VK_VIDEO_CODEC_OPERATION_ENCODE_H265_BIT_KHR, &codec, &caps, &quality);
        }
        {
            VkVideoEncodeAV1ProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_ENCODE_AV1_PROFILE_INFO_KHR};
            codec.stdProfile = STD_VIDEO_AV1_PROFILE_MAIN;
            VkVideoEncodeAV1CapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_ENCODE_AV1_CAPABILITIES_KHR};
            VkVideoEncodeAV1QualityLevelPropertiesKHR quality{
                VK_STRUCTURE_TYPE_VIDEO_ENCODE_AV1_QUALITY_LEVEL_PROPERTIES_KHR};
            CreateEncodeSession(VK_VIDEO_CODEC_OPERATION_ENCODE_AV1_BIT_KHR, &codec, &caps, &quality);
        }
        m_Layout = Layout();

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("145_VideoEncode/Profiles.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    void CreateEncodeSession(VkVideoCodecOperationFlagBitsKHR op, const void* profileInfo, void* codecCaps,
        void* qualityCaps)
    {
        Session item;
        item.family = QueueFamily(op);
        VkVideoProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_PROFILE_INFO_KHR, profileInfo};
        codec.videoCodecOperation = op;
        codec.chromaSubsampling = VK_VIDEO_CHROMA_SUBSAMPLING_420_BIT_KHR;
        codec.lumaBitDepth = codec.chromaBitDepth = VK_VIDEO_COMPONENT_BIT_DEPTH_8_BIT_KHR;
        VkVideoEncodeFeedback2CapabilitiesKHR feedback{VK_STRUCTURE_TYPE_VIDEO_ENCODE_FEEDBACK_2_CAPABILITIES_KHR,
            codecCaps};
        VkVideoEncodeIntraRefreshCapabilitiesKHR refresh{
            VK_STRUCTURE_TYPE_VIDEO_ENCODE_INTRA_REFRESH_CAPABILITIES_KHR, &feedback};
        VkVideoEncodeQuantizationMapCapabilitiesKHR maps{
            VK_STRUCTURE_TYPE_VIDEO_ENCODE_QUANTIZATION_MAP_CAPABILITIES_KHR, &refresh};
        VkVideoEncodeCapabilitiesKHR enc{VK_STRUCTURE_TYPE_VIDEO_ENCODE_CAPABILITIES_KHR, &maps};

        VkVideoCapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_CAPABILITIES_KHR};
        caps.pNext = &enc;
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
        create.pictureFormat = Format(codec, VK_IMAGE_USAGE_VIDEO_ENCODE_SRC_BIT_KHR, item.formats);
        create.referencePictureFormat = Format(codec, VK_IMAGE_USAGE_VIDEO_ENCODE_DPB_BIT_KHR, referenceCount);
        item.picture = create.pictureFormat;
        item.reference = create.referencePictureFormat;
        item.alignment = caps.minBitstreamBufferSizeAlignment;

        if (caps.maxDpbSlots && caps.maxActiveReferencePictures)
        {
            create.maxDpbSlots = create.maxActiveReferencePictures = 1;
        }
        VkVideoEncodeSessionIntraRefreshCreateInfoKHR region{
            VK_STRUCTURE_TYPE_VIDEO_ENCODE_SESSION_INTRA_REFRESH_CREATE_INFO_KHR};

        item.quality = enc.maxQualityLevels;
        item.feedback = feedback.maxPerPartitionFeedbackEntries;
        item.refresh = refresh.intraRefreshModes;
        item.mapWidth = maps.maxQuantizationMapExtent.width;
        if (enc.flags & VK_VIDEO_ENCODE_CAPABILITY_QUANTIZATION_DELTA_MAP_BIT_KHR)
        {
            create.flags |= VK_VIDEO_SESSION_CREATE_ALLOW_ENCODE_QUANTIZATION_DELTA_MAP_BIT_KHR;
        }
        if (item.refresh)
        {
            region.intraRefreshMode = VkVideoEncodeIntraRefreshModeFlagBitsKHR(item.refresh & (~item.refresh + 1u));
            create.pNext = &region;
        }
        VkPhysicalDeviceVideoEncodeQualityLevelInfoKHR level{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_QUALITY_LEVEL_INFO_KHR};
        level.pVideoProfile = &codec;
        VkVideoEncodeQualityLevelPropertiesKHR props{VK_STRUCTURE_TYPE_VIDEO_ENCODE_QUALITY_LEVEL_PROPERTIES_KHR,
            qualityCaps};
        MODERN_CHECK(
            MODERN_INSTANCE(vkGetPhysicalDeviceVideoEncodeQualityLevelPropertiesKHR)(m_Gpu, &level, &props));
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
        if (item.quality)
        {
            ImGui::Text("Quality levels %u   Map width %u", item.quality, item.mapWidth);
            ImGui::Text("Intra mask %u   Feedback %u", item.refresh, item.feedback);
        }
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
    VkPhysicalDeviceVideoEncodeFeedback2FeaturesKHR m_OptionFeedback2{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_FEEDBACK_2_FEATURES_KHR};
    VkPhysicalDeviceVideoEncodeIntraRefreshFeaturesKHR m_OptionIntraRefresh{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_INTRA_REFRESH_FEATURES_KHR};
    VkPhysicalDeviceVideoEncodeQuantizationMapFeaturesKHR m_OptionQuantizationMap{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_QUANTIZATION_MAP_FEATURES_KHR};
    VkPhysicalDeviceVideoEncodeAV1FeaturesKHR m_FeatureAV1{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_AV1_FEATURES_KHR};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<VideoEncodeDemo>(cmdLine);
}
