#include "../common/modern/Lab.h"
#include "../common/modern/Video.h"
#include <cstring>
#include <cmath>

using namespace modern;

class VideoRoundTrip final : public Video
{
public:
    explicit VideoRoundTrip(const std::vector<std::string>& args)
        : Video(args, "146  /  Video Round Trip", "Vulkan Video / H.264 encode and decode",
              "Source\0Decoded\0Absolute error\0", 3)
    {
        profile.extraQueues=VK_QUEUE_VIDEO_ENCODE_BIT_KHR | VK_QUEUE_VIDEO_DECODE_BIT_KHR;
        profile.Need(profile.v12.hostQueryReset, "hostQueryReset");
        Extension("VK_KHR_video_queue");
        Extension("VK_KHR_video_encode_queue");
        Extension("VK_KHR_video_encode_h264");
        Extension("VK_KHR_video_decode_queue");
        Extension("VK_KHR_video_decode_h264");
        Extension("VK_KHR_video_maintenance1");
        profile.Attach(queries);
        profile.Need(queries.videoMaintenance1, "videoMaintenance1");
        Extension("VK_KHR_video_maintenance2");
        profile.Attach(inlining);
        profile.Need(inlining.videoMaintenance2, "videoMaintenance2");
    }

    VkPhysicalDeviceVideoMaintenance1FeaturesKHR queries{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_MAINTENANCE_1_FEATURES_KHR};
    VkPhysicalDeviceVideoMaintenance2FeaturesKHR inlining{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_MAINTENANCE_2_FEATURES_KHR};

    static constexpr uint32 w=256,h=144,samples=w*h,capacity=1024*1024;
    static constexpr VkExtent2D size{w,h};
    static constexpr VkFormat nv12=VK_FORMAT_G8_B8R8_2PLANE_420_UNORM;
    struct Stream { VkBuffer buffer; uint8* cpu; };
    struct Picture
    {
        VkImage image;
        VkVideoPictureResourceInfoKHR resource{VK_STRUCTURE_TYPE_VIDEO_PICTURE_RESOURCE_INFO_KHR};
    };
    StdVideoH264SequenceParameterSet sps{};
    StdVideoH264PictureParameterSet pps{};
    VkDescriptorSet table;
    uint32 length=0;
    float mae=0.f;

    Stream Bitstream(VkBufferUsageFlags usage)
    {
        VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
        info.size=capacity;
        info.usage=usage;
        info.flags=VK_BUFFER_CREATE_VIDEO_PROFILE_INDEPENDENT_BIT_KHR;
        Stream stream{};
        MODERN_CHECK(vkCreateBuffer(m_Device,&info,nullptr,&stream.buffer));
        VkMemoryRequirements req;
        vkGetBufferMemoryRequirements(m_Device,stream.buffer,&req);
        VkMemoryAllocateInfo alloc{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
        alloc.allocationSize=req.size;
        VkDeviceMemory memory{};
        try {
            MODERN_CHECK(m_VulkanDevice->GetMemoryManager().GetMemoryTypeFromProperties(req.memoryTypeBits,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,&alloc.memoryTypeIndex));
            MODERN_CHECK(vkAllocateMemory(m_Device,&alloc,nullptr,&memory));
            MODERN_CHECK(vkBindBufferMemory(m_Device,stream.buffer,memory,0));
        } catch (...) {
            vkDestroyBuffer(m_Device,stream.buffer,nullptr);
            if (memory) vkFreeMemory(m_Device,memory,nullptr);
            throw;
        }
        Defer([this,memory,b=stream.buffer]() {
            vkDestroyBuffer(m_Device,b,nullptr);
            vkFreeMemory(m_Device,memory,nullptr);
        });
        void* map=nullptr;
        MODERN_CHECK(vkMapMemory(m_Device,memory,0,capacity,0,&map));
        Defer([this,memory]() { vkUnmapMemory(m_Device,memory); });
        stream.cpu=static_cast<uint8*>(map);
        std::memset(map,0,capacity);
        return stream;
    }

    Picture Surface(const VkVideoProfileInfoKHR& codec,VkImageUsageFlags usage)
    {
        VkVideoProfileListInfoKHR list{VK_STRUCTURE_TYPE_VIDEO_PROFILE_LIST_INFO_KHR};
        list.profileCount=1;
        list.pProfiles=&codec;
        VkImageCreateInfo create{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,&list};
        create.imageType=VK_IMAGE_TYPE_2D;
        create.format=nv12;
        create.extent={w,h,1};
        create.mipLevels=create.arrayLayers=1;
        create.samples=VK_SAMPLE_COUNT_1_BIT;
        create.usage=usage;
        Picture p{};
        p.image=CreateImage(create);
        p.resource.codedExtent=size;
        p.resource.imageViewBinding=View(p.image,nv12,VK_IMAGE_VIEW_TYPE_2D);
        return p;
    }

    void Process(bool encode, const VkVideoProfileInfoKHR& codec,Stream stream,Buffer* staging)
    {
        auto& session=sessions[encode?0:1];
        if (session.picture!=nv12 || session.reference!=nv12)
            throw std::runtime_error("This example requires 8-bit NV12");
        const bool shared=!encode && !session.distinct;
        const auto dpbLayout=encode?VK_IMAGE_LAYOUT_VIDEO_ENCODE_DPB_KHR:VK_IMAGE_LAYOUT_VIDEO_DECODE_DPB_KHR;
        const auto imageLayout=encode?VK_IMAGE_LAYOUT_VIDEO_ENCODE_SRC_KHR:
            shared?dpbLayout:VK_IMAGE_LAYOUT_VIDEO_DECODE_DST_KHR;
        auto frameImage=Surface(codec,encode?
            (VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_VIDEO_ENCODE_SRC_BIT_KHR):
            (VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_VIDEO_DECODE_DST_BIT_KHR |
             (shared?VK_IMAGE_USAGE_VIDEO_DECODE_DPB_BIT_KHR:0)));
        auto dpb=shared?frameImage:Surface(codec,encode?VK_IMAGE_USAGE_VIDEO_ENCODE_DPB_BIT_KHR:VK_IMAGE_USAGE_VIDEO_DECODE_DPB_BIT_KHR);
        VkVideoSessionParametersKHR params{};
        if (encode) {
            VkVideoEncodeH264SessionParametersAddInfoKHR add{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H264_SESSION_PARAMETERS_ADD_INFO_KHR};
            add.stdSPSCount=add.stdPPSCount=1;
            add.pStdSPSs=&sps;
            add.pStdPPSs=&pps;
            VkVideoEncodeH264SessionParametersCreateInfoKHR h264{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H264_SESSION_PARAMETERS_CREATE_INFO_KHR};
            h264.maxStdSPSCount=h264.maxStdPPSCount=1;
            h264.pParametersAddInfo=&add;
            VkVideoSessionParametersCreateInfoKHR create{VK_STRUCTURE_TYPE_VIDEO_SESSION_PARAMETERS_CREATE_INFO_KHR,&h264};
            create.videoSession=session.session;
            MODERN_CHECK(MODERN_DEVICE(vkCreateVideoSessionParametersKHR)(m_Device,&create,nullptr,&params));
            Defer([this,params]() { MODERN_DEVICE(vkDestroyVideoSessionParametersKHR)(m_Device,params,nullptr); });
        }
        VkQueryPool query{};
        VkQueryPoolVideoEncodeFeedbackCreateInfoKHR feedback{VK_STRUCTURE_TYPE_QUERY_POOL_VIDEO_ENCODE_FEEDBACK_CREATE_INFO_KHR,&codec};
        feedback.encodeFeedbackFlags=VK_VIDEO_ENCODE_FEEDBACK_BITSTREAM_BYTES_WRITTEN_BIT_KHR;
        VkQueryPoolCreateInfo q{VK_STRUCTURE_TYPE_QUERY_POOL_CREATE_INFO};
        q.queryType=encode?VK_QUERY_TYPE_VIDEO_ENCODE_FEEDBACK_KHR:VK_QUERY_TYPE_RESULT_STATUS_ONLY_KHR;
        q.pNext=encode?static_cast<const void*>(&feedback):static_cast<const void*>(&codec);
        q.queryCount=1;
        MODERN_CHECK(vkCreateQueryPool(m_Device,&q,nullptr,&query));
        Defer([this,query]() { vkDestroyQueryPool(m_Device,query,nullptr); });
        MODERN_DEVICE(vkResetQueryPool)(m_Device,query,0,1);
        VkQueue queue;
        vkGetDeviceQueue(m_Device,session.family,0,&queue);
        VkCommandPool pool;
        VkCommandPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        poolInfo.queueFamilyIndex=session.family;
        MODERN_CHECK(vkCreateCommandPool(m_Device,&poolInfo,nullptr,&pool));
        Defer([this,pool]() { vkDestroyCommandPool(m_Device,pool,nullptr); });
        VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        alloc.commandPool=pool;
        alloc.commandBufferCount=1;
        VkCommandBuffer cmd;
        MODERN_CHECK(vkAllocateCommandBuffers(m_Device,&alloc,&cmd));
        VkCommandBufferBeginInfo start{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        MODERN_CHECK(vkBeginCommandBuffer(cmd,&start));
        VkBufferImageCopy planes[2]{};
        planes[0].imageSubresource={VK_IMAGE_ASPECT_PLANE_0_BIT,0,0,1};
        planes[0].imageExtent={w,h,1};
        planes[1].imageSubresource={VK_IMAGE_ASPECT_PLANE_1_BIT,0,0,1};
        planes[1].bufferOffset=samples;
        planes[1].imageExtent={w/2,h/2,1};
        if (encode) {
            Transition(cmd,frameImage.image,VK_IMAGE_LAYOUT_UNDEFINED,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            vkCmdCopyBufferToImage(cmd,staging->buffer,frameImage.image,VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,2,planes);
        }
        Transition(cmd,frameImage.image,encode?VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL:VK_IMAGE_LAYOUT_UNDEFINED,imageLayout);
        if (!shared) Transition(cmd,dpb.image,VK_IMAGE_LAYOUT_UNDEFINED,dpbLayout);
        VkVideoReferenceSlotInfoKHR slot{VK_STRUCTURE_TYPE_VIDEO_REFERENCE_SLOT_INFO_KHR};
        slot.slotIndex=-1;
        slot.pPictureResource=&dpb.resource;
        VkVideoBeginCodingInfoKHR begin{VK_STRUCTURE_TYPE_VIDEO_BEGIN_CODING_INFO_KHR};
        begin.videoSession=session.session;
        begin.videoSessionParameters=params;
        begin.referenceSlotCount=1;
        begin.pReferenceSlots=&slot;
        MODERN_DEVICE(vkCmdBeginVideoCodingKHR)(cmd,&begin);
        VkVideoCodingControlInfoKHR control{VK_STRUCTURE_TYPE_VIDEO_CODING_CONTROL_INFO_KHR};
        control.flags=VK_VIDEO_CODING_CONTROL_RESET_BIT_KHR;
        MODERN_DEVICE(vkCmdControlVideoCodingKHR)(cmd,&control);
        VkVideoInlineQueryInfoKHR inlineQuery{VK_STRUCTURE_TYPE_VIDEO_INLINE_QUERY_INFO_KHR};
        inlineQuery.queryPool=query;
        inlineQuery.queryCount=1;
        slot.slotIndex=0;
        if (encode) {
            StdVideoEncodeH264ReferenceInfo reference{};
            reference.primary_pic_type=STD_VIDEO_H264_PICTURE_TYPE_IDR;
            VkVideoEncodeH264DpbSlotInfoKHR dpbInfo{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H264_DPB_SLOT_INFO_KHR};
            dpbInfo.pStdReferenceInfo=&reference;
            slot.pNext=&dpbInfo;
            StdVideoEncodeH264SliceHeader slice{};
            slice.slice_type=STD_VIDEO_H264_SLICE_TYPE_I;
            VkVideoEncodeH264NaluSliceInfoKHR nalu{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H264_NALU_SLICE_INFO_KHR};
            nalu.pStdSliceHeader=&slice;
            StdVideoEncodeH264PictureInfo picture{};
            picture.flags.IdrPicFlag=picture.flags.is_reference=1;
            picture.primary_pic_type=STD_VIDEO_H264_PICTURE_TYPE_IDR;
            VkVideoEncodeH264PictureInfoKHR block{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H264_PICTURE_INFO_KHR,&inlineQuery};
            block.pStdPictureInfo=&picture;
            block.naluSliceEntryCount=1;
            block.pNaluSliceEntries=&nalu;
            VkVideoEncodeInfoKHR output{VK_STRUCTURE_TYPE_VIDEO_ENCODE_INFO_KHR,&block};
            output.dstBuffer=stream.buffer;
            output.dstBufferRange=capacity;
            output.srcPictureResource=frameImage.resource;
            output.pSetupReferenceSlot=&slot;
            MODERN_DEVICE(vkCmdEncodeVideoKHR)(cmd,&output);
        } else {
            StdVideoDecodeH264ReferenceInfo reference{};
            VkVideoDecodeH264DpbSlotInfoKHR dpbInfo{VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_DPB_SLOT_INFO_KHR};
            dpbInfo.pStdReferenceInfo=&reference;
            slot.pNext=&dpbInfo;
            VkVideoDecodeH264InlineSessionParametersInfoKHR parameters{
                VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_INLINE_SESSION_PARAMETERS_INFO_KHR,&inlineQuery};
            parameters.pStdSPS=&sps;
            parameters.pStdPPS=&pps;
            StdVideoDecodeH264PictureInfo picture{};
            picture.flags.IdrPicFlag=picture.flags.is_reference=picture.flags.is_intra=1;
            VkVideoDecodeH264PictureInfoKHR block{VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_PICTURE_INFO_KHR,&parameters};
            block.pStdPictureInfo=&picture;
            uint32 offset=0;
            block.sliceCount=1;
            block.pSliceOffsets=&offset;
            VkVideoDecodeInfoKHR input{VK_STRUCTURE_TYPE_VIDEO_DECODE_INFO_KHR,&block};
            input.srcBuffer=stream.buffer;
            input.srcBufferRange=(length+session.alignment-1)/session.alignment*session.alignment;
            if (input.srcBufferRange>capacity) throw std::runtime_error("Aligned bitstream too large");
            input.dstPictureResource=frameImage.resource;
            input.pSetupReferenceSlot=&slot;
            MODERN_DEVICE(vkCmdDecodeVideoKHR)(cmd,&input);
        }
        VkVideoEndCodingInfoKHR end{VK_STRUCTURE_TYPE_VIDEO_END_CODING_INFO_KHR};
        MODERN_DEVICE(vkCmdEndVideoCodingKHR)(cmd,&end);
        if (!encode) {
            Transition(cmd,frameImage.image,imageLayout,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            vkCmdCopyImageToBuffer(cmd,frameImage.image,VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,staging->buffer,2,planes);
        }
        Barrier(cmd,VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,VK_ACCESS_2_MEMORY_WRITE_BIT,
                VK_PIPELINE_STAGE_2_HOST_BIT,VK_ACCESS_2_HOST_READ_BIT);
        MODERN_CHECK(vkEndCommandBuffer(cmd));
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount=1;
        submit.pCommandBuffers=&cmd;
        MODERN_CHECK(vkQueueSubmit(queue,1,&submit,VK_NULL_HANDLE));
        MODERN_CHECK(vkQueueWaitIdle(queue));
        uint32 result[2]{};
        MODERN_CHECK(vkGetQueryPoolResults(m_Device,query,0,1,sizeof(result),result,sizeof(result),
                     VK_QUERY_RESULT_WITH_STATUS_BIT_KHR | VK_QUERY_RESULT_WAIT_BIT));
        if (result[encode?1:0]!=VK_QUERY_RESULT_STATUS_COMPLETE_KHR)
            throw std::runtime_error(encode?"H.264 encoding failed":"H.264 decoding failed");
        if (encode) {
            length=result[0];
            if (!length || length>capacity) throw std::runtime_error("Invalid encoded size");
        }
    }

    void Build() override
    {
        sps.flags.frame_mbs_only_flag=1;
        sps.flags.direct_8x8_inference_flag=1;
        sps.profile_idc=STD_VIDEO_H264_PROFILE_IDC_MAIN;
        sps.level_idc=STD_VIDEO_H264_LEVEL_IDC_4_0;
        sps.chroma_format_idc=STD_VIDEO_H264_CHROMA_FORMAT_IDC_420;
        sps.pic_order_cnt_type=STD_VIDEO_H264_POC_TYPE_0;
        sps.max_num_ref_frames=1;
        sps.pic_width_in_mbs_minus1=w/16-1;
        sps.pic_height_in_map_units_minus1=h/16-1;
        pps.flags.deblocking_filter_control_present_flag=1;
        pps.flags.entropy_coding_mode_flag=1;
        VkVideoEncodeH264ProfileInfoKHR enc{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H264_PROFILE_INFO_KHR};
        VkVideoDecodeH264ProfileInfoKHR dec{VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_PROFILE_INFO_KHR};
        enc.stdProfileIdc=dec.stdProfileIdc=sps.profile_idc;
        dec.pictureLayout=VK_VIDEO_DECODE_H264_PICTURE_LAYOUT_PROGRESSIVE_KHR;
        VkVideoEncodeH264CapabilitiesKHR ec{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H264_CAPABILITIES_KHR};
        VkVideoEncodeH264QualityLevelPropertiesKHR qp{VK_STRUCTURE_TYPE_VIDEO_ENCODE_H264_QUALITY_LEVEL_PROPERTIES_KHR};
        VkVideoDecodeH264CapabilitiesKHR dc{VK_STRUCTURE_TYPE_VIDEO_DECODE_H264_CAPABILITIES_KHR};
        Open(VK_VIDEO_CODEC_OPERATION_ENCODE_H264_BIT_KHR,&enc,&ec,&qp,size,false);
        Open(VK_VIDEO_CODEC_OPERATION_DECODE_H264_BIT_KHR,&dec,&dc,nullptr,size,false);
        VkVideoProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_PROFILE_INFO_KHR,&enc};
        codec.videoCodecOperation=VK_VIDEO_CODEC_OPERATION_ENCODE_H264_BIT_KHR;
        codec.chromaSubsampling=VK_VIDEO_CHROMA_SUBSAMPLING_420_BIT_KHR;
        codec.lumaBitDepth=codec.chromaBitDepth=VK_VIDEO_COMPONENT_BIT_DEPTH_8_BIT_KHR;
        const uint32 bytes=samples*3/2;
        auto* source=NewBuffer(bytes,VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        auto* decoded=NewBuffer(bytes,VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        MODERN_CHECK(source->Map());
        MODERN_CHECK(decoded->Map());
        auto* src=static_cast<uint8*>(source->mapped);
        auto* dst=static_cast<uint8*>(decoded->mapped);
        for (uint32 y=0;y<h;++y) for (uint32 x=0;x<w;++x) {
            src[y*w+x]=uint8(128+62*std::cos(.16*x+.037*y)+36*std::sin(y*.11));
            if ((x|y)&1) continue;
            src[samples+y/2*w+x]=uint8(58+140*x/w);
            src[samples+y/2*w+x+1]=uint8(196-140*y/h);
        }
        auto encoded=Bitstream(VK_BUFFER_USAGE_VIDEO_ENCODE_DST_BIT_KHR);
        Process(true,codec,encoded,source);
        auto input=Bitstream(VK_BUFFER_USAGE_VIDEO_DECODE_SRC_BIT_KHR);
        std::memcpy(input.cpu,encoded.cpu,length);
        codec.pNext=&dec;
        codec.videoCodecOperation=VK_VIDEO_CODEC_OPERATION_DECODE_H264_BIT_KHR;
        Process(false,codec,input,decoded);
        uint32 sum=0;
        for (uint32 i=0;i<bytes;++i) sum+=uint32(std::abs(int(src[i])-int(dst[i])));
        mae=float(sum)/bytes;
        stats=std::to_string(length)+" B / mean error "+std::to_string(mae);
        if (mae>12.f) throw std::runtime_error("H.264 error outside tolerance: "+stats);

        auto set=SetLayout({{0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_FRAGMENT_BIT},
                            {1,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_FRAGMENT_BIT}});
        table=Allocate(set,{{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,2}});
        WriteBuffer(table,0,NewBuffer(bytes,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,src));
        WriteBuffer(table,1,NewBuffer(bytes,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,dst));
        layout=Layout({set});
        pipeline=Graphics(layout,"73_DynamicRendering/Screen.vert","146_VideoRoundTrip/Compare.frag");
    }

    void Options() override { ImGui::TextUnformatted("256 x 144  /  NV12  /  IDR"); }
    void Record(VkCommandBuffer cmd) override
    {
        Begin(cmd);
        Draw(cmd,pipeline,layout,3,1,table);
        End(cmd);
    }
    bool CheckResult() override { return length && mae<=12.f; }
};

MODERN_DEMO(VideoRoundTrip)
