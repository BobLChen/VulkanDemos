#include "../common/modern/Lab.h"
#include "../common/modern/Video.h"

using namespace modern;

class VideoEncode final : public Video
{
public:
    explicit VideoEncode(const std::vector<std::string>& args)
        : Video(args, "145  /  Video Encode", "KHR_video_encode_queue / quality levels",
              "H264\0H265\0AV1\0", 3)
    {
        Extension("VK_KHR_video_queue");
        Extension("VK_KHR_video_encode_queue");
        Extension("VK_KHR_video_maintenance1");
        profile.Attach(first);
        profile.Need(first.videoMaintenance1, "videoMaintenance1");
        Extension("VK_KHR_video_encode_feedback2");
        profile.Attach(optionFeedback2);
        profile.Need(optionFeedback2.videoEncodeFeedback2, "videoEncodeFeedback2");
        Extension("VK_KHR_video_encode_intra_refresh");
        profile.Attach(optionIntraRefresh);
        profile.Need(optionIntraRefresh.videoEncodeIntraRefresh, "videoEncodeIntraRefresh");
        Extension("VK_KHR_video_encode_quantization_map");
        profile.Attach(optionQuantizationMap);
        profile.Need(optionQuantizationMap.videoEncodeQuantizationMap, "videoEncodeQuantizationMap");
        Extension("VK_KHR_video_encode_h264");
        Extension("VK_KHR_video_encode_h265");
        Extension("VK_KHR_video_encode_av1");
        profile.Attach(featureAV1);
        profile.Need(featureAV1.videoEncodeAV1, "videoEncodeAV1");
    }

    VkPhysicalDeviceVideoMaintenance1FeaturesKHR first{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_MAINTENANCE_1_FEATURES_KHR};
    VkPhysicalDeviceVideoEncodeFeedback2FeaturesKHR optionFeedback2{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_FEEDBACK_2_FEATURES_KHR};
    VkPhysicalDeviceVideoEncodeIntraRefreshFeaturesKHR optionIntraRefresh{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_INTRA_REFRESH_FEATURES_KHR};
    VkPhysicalDeviceVideoEncodeQuantizationMapFeaturesKHR optionQuantizationMap{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_QUANTIZATION_MAP_FEATURES_KHR};
    VkPhysicalDeviceVideoEncodeAV1FeaturesKHR featureAV1{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_AV1_FEATURES_KHR};

    void Build() override
    {
        {
            VkVideoEncodeH264ProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H264_PROFILE_INFO_KHR};
            codec.stdProfileIdc=STD_VIDEO_H264_PROFILE_IDC_MAIN;
            VkVideoEncodeH264CapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H264_CAPABILITIES_KHR};
            VkVideoEncodeH264QualityLevelPropertiesKHR quality{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H264_QUALITY_LEVEL_PROPERTIES_KHR};
            Open(VK_VIDEO_CODEC_OPERATION_ENCODE_H264_BIT_KHR,&codec,&caps,&quality);
        }
        {
            VkVideoEncodeH265ProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H265_PROFILE_INFO_KHR};
            codec.stdProfileIdc=STD_VIDEO_H265_PROFILE_IDC_MAIN;
            VkVideoEncodeH265CapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H265_CAPABILITIES_KHR};
            VkVideoEncodeH265QualityLevelPropertiesKHR quality{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H265_QUALITY_LEVEL_PROPERTIES_KHR};
            Open(VK_VIDEO_CODEC_OPERATION_ENCODE_H265_BIT_KHR,&codec,&caps,&quality);
        }
        {
            VkVideoEncodeAV1ProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_ENCODE_AV1_PROFILE_INFO_KHR};
            codec.stdProfile=STD_VIDEO_AV1_PROFILE_MAIN;
            VkVideoEncodeAV1CapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_ENCODE_AV1_CAPABILITIES_KHR};
            VkVideoEncodeAV1QualityLevelPropertiesKHR quality{VK_STRUCTURE_TYPE_VIDEO_ENCODE_AV1_QUALITY_LEVEL_PROPERTIES_KHR};
            Open(VK_VIDEO_CODEC_OPERATION_ENCODE_AV1_BIT_KHR,&codec,&caps,&quality);
        }
        Show("145_VideoEncode/Profiles.frag");
    }
};

MODERN_DEMO(VideoEncode)
