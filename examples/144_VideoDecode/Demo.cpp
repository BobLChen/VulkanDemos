#include "../common/modern/Lab.h"
#include "../common/modern/Video.h"

using namespace modern;

class VideoDecode final : public Video
{
public:
    explicit VideoDecode(const std::vector<std::string>& args)
        : Video(args, "144  /  Video Decode", "KHR_video_decode_queue / inline parameters",
              "H264\0H265\0AV1\0VP9\0", 4)
    {
        Extension("VK_KHR_video_queue");
        Extension("VK_KHR_video_decode_queue");
        Extension("VK_KHR_video_maintenance1");
        profile.Attach(first);
        profile.Need(first.videoMaintenance1, "videoMaintenance1");
        Extension("VK_KHR_video_maintenance2");
        profile.Attach(second);
        profile.Need(second.videoMaintenance2, "videoMaintenance2");
        Extension("VK_KHR_video_decode_h264");
        Extension("VK_KHR_video_decode_h265");
        Extension("VK_KHR_video_decode_av1");
        Extension("VK_KHR_video_decode_vp9");
        profile.Attach(featureVP9);
        profile.Need(featureVP9.videoDecodeVP9, "videoDecodeVP9");
    }

    VkPhysicalDeviceVideoMaintenance1FeaturesKHR first{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_MAINTENANCE_1_FEATURES_KHR};
    VkPhysicalDeviceVideoMaintenance2FeaturesKHR second{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_MAINTENANCE_2_FEATURES_KHR};
    VkPhysicalDeviceVideoDecodeVP9FeaturesKHR featureVP9{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_DECODE_VP9_FEATURES_KHR};

    void Build() override
    {
        {
            VkVideoDecodeH264ProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_PROFILE_INFO_KHR};
            codec.stdProfileIdc=STD_VIDEO_H264_PROFILE_IDC_MAIN;
            codec.pictureLayout=VK_VIDEO_DECODE_H264_PICTURE_LAYOUT_PROGRESSIVE_KHR;
            VkVideoDecodeH264CapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_CAPABILITIES_KHR};
            Open(VK_VIDEO_CODEC_OPERATION_DECODE_H264_BIT_KHR,&codec,&caps);
        }
        {
            VkVideoDecodeH265ProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_DECODE_H265_PROFILE_INFO_KHR};
            codec.stdProfileIdc=STD_VIDEO_H265_PROFILE_IDC_MAIN;
            VkVideoDecodeH265CapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_DECODE_H265_CAPABILITIES_KHR};
            Open(VK_VIDEO_CODEC_OPERATION_DECODE_H265_BIT_KHR,&codec,&caps);
        }
        {
            VkVideoDecodeAV1ProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_DECODE_AV1_PROFILE_INFO_KHR};
            codec.stdProfile=STD_VIDEO_AV1_PROFILE_MAIN;
            VkVideoDecodeAV1CapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_DECODE_AV1_CAPABILITIES_KHR};
            Open(VK_VIDEO_CODEC_OPERATION_DECODE_AV1_BIT_KHR,&codec,&caps);
        }
        {
            VkVideoDecodeVP9ProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_DECODE_VP9_PROFILE_INFO_KHR};
            codec.stdProfile=STD_VIDEO_VP9_PROFILE_0;
            VkVideoDecodeVP9CapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_DECODE_VP9_CAPABILITIES_KHR};
            Open(VK_VIDEO_CODEC_OPERATION_DECODE_VP9_BIT_KHR,&codec,&caps);
        }
        Show("144_VideoDecode/Profiles.frag");
    }
};

MODERN_DEMO(VideoDecode)
