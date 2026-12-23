#pragma once

#include "Images.h"

namespace modern
{
    // Query exactly one codec profile at a time. Never assume that encode and
    // decode share a queue, a reference format, or memory requirements.
    class Video : public Images
    {
    protected:
        using Images::Images;
        struct Session
        {
            VkVideoSessionKHR session{};
            VkDeviceSize bytes = 0;
            VkExtent2D maximum{};
            VkFormat picture{}, reference{};
            VkDeviceSize alignment = 1;
            bool distinct = false;
            uint32 family = 0, formats = 0, dpb = 0;
            uint32 quality = 0, feedback = 0, refresh = 0, mapWidth = 0;
        };
        std::vector<Session> sessions;
        VkPipelineLayout layout;
        VkPipeline pipeline;

        uint32 QueueFamily(VkVideoCodecOperationFlagBitsKHR op)
        {
            auto query = MODERN_INSTANCE(vkGetPhysicalDeviceQueueFamilyProperties2);
            uint32 count = 0;
            query(gpu, &count, nullptr);
            std::vector<VkQueueFamilyVideoPropertiesKHR> codecs(count, {VK_STRUCTURE_TYPE_QUEUE_FAMILY_VIDEO_PROPERTIES_KHR});
            std::vector<VkQueueFamilyProperties2> families(count, {VK_STRUCTURE_TYPE_QUEUE_FAMILY_PROPERTIES_2});
            for (uint32 i=0; i<count; ++i) families[i].pNext = &codecs[i];
            query(gpu, &count, families.data());
            for (uint32 i=0; i<count; ++i) if (codecs[i].videoCodecOperations & op) return i;
            throw std::runtime_error("Missing video queue family");
        }

        VkFormat Format(const VkVideoProfileInfoKHR& codec, VkImageUsageFlags usage, uint32& count)
        {
            VkVideoProfileListInfoKHR list{VK_STRUCTURE_TYPE_VIDEO_PROFILE_LIST_INFO_KHR};
            list.profileCount = 1;
            list.pProfiles = &codec;
            VkPhysicalDeviceVideoFormatInfoKHR request{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_FORMAT_INFO_KHR,&list};
            request.imageUsage = usage;
            auto formats = MODERN_INSTANCE(vkGetPhysicalDeviceVideoFormatPropertiesKHR);
            count = 0;
            MODERN_CHECK(formats(gpu, &request, &count, nullptr));
            if (!count) throw std::runtime_error("No picture format for this profile");
            std::vector<VkVideoFormatPropertiesKHR> supported(count, {VK_STRUCTURE_TYPE_VIDEO_FORMAT_PROPERTIES_KHR});
            MODERN_CHECK(formats(gpu, &request, &count, supported.data()));
            for (const auto& item : supported)
                if (item.format == VK_FORMAT_G8_B8R8_2PLANE_420_UNORM) return item.format;
            return supported.front().format;
        }

        void Bind(Session& item)
        {
            auto query = MODERN_DEVICE(vkGetVideoSessionMemoryRequirementsKHR);
            uint32 count = 0;
            MODERN_CHECK(query(m_Device,item.session,&count,nullptr));
            if (!count) return;
            std::vector<VkVideoSessionMemoryRequirementsKHR> memory(count,
                {VK_STRUCTURE_TYPE_VIDEO_SESSION_MEMORY_REQUIREMENTS_KHR});
            MODERN_CHECK(query(m_Device,item.session,&count,memory.data()));
            std::vector<VkBindVideoSessionMemoryInfoKHR> bind(count,
                {VK_STRUCTURE_TYPE_BIND_VIDEO_SESSION_MEMORY_INFO_KHR});
            for (uint32 i=0; i<count; ++i) {
                auto& req = memory[i].memoryRequirements;
                VkMemoryAllocateInfo allocation{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};
                allocation.allocationSize = req.size;
                MODERN_CHECK(m_VulkanDevice->GetMemoryManager().GetMemoryTypeFromProperties(
                    req.memoryTypeBits,0,&allocation.memoryTypeIndex));
                VkDeviceMemory handle;
                MODERN_CHECK(vkAllocateMemory(m_Device,&allocation,nullptr,&handle));
                Defer([this,handle]() { vkFreeMemory(m_Device,handle,nullptr); });
                bind[i].memoryBindIndex = memory[i].memoryBindIndex;
                bind[i].memory = handle;
                bind[i].memorySize = req.size;
                item.bytes += req.size;
            }
            MODERN_CHECK(MODERN_DEVICE(vkBindVideoSessionMemoryKHR)(m_Device,item.session,count,bind.data()));
        }

        void Open(VkVideoCodecOperationFlagBitsKHR op, const void* profileInfo, void* codecCaps,
                  void* qualityCaps = nullptr, VkExtent2D size = {1280,720}, bool inspectOptions = true)
        {
            const bool encode = qualityCaps != nullptr;
            Session item;
            item.family = QueueFamily(op);
            VkVideoProfileInfoKHR codec{VK_STRUCTURE_TYPE_VIDEO_PROFILE_INFO_KHR,profileInfo};
            codec.videoCodecOperation = op;
            codec.chromaSubsampling = VK_VIDEO_CHROMA_SUBSAMPLING_420_BIT_KHR;
            codec.lumaBitDepth = codec.chromaBitDepth = VK_VIDEO_COMPONENT_BIT_DEPTH_8_BIT_KHR;
            VkVideoDecodeCapabilitiesKHR dec{VK_STRUCTURE_TYPE_VIDEO_DECODE_CAPABILITIES_KHR,codecCaps};
            VkVideoEncodeFeedback2CapabilitiesKHR feedback{VK_STRUCTURE_TYPE_VIDEO_ENCODE_FEEDBACK_2_CAPABILITIES_KHR,codecCaps};
            VkVideoEncodeIntraRefreshCapabilitiesKHR refresh{VK_STRUCTURE_TYPE_VIDEO_ENCODE_INTRA_REFRESH_CAPABILITIES_KHR,&feedback};
            VkVideoEncodeQuantizationMapCapabilitiesKHR maps{VK_STRUCTURE_TYPE_VIDEO_ENCODE_QUANTIZATION_MAP_CAPABILITIES_KHR,&refresh};
            VkVideoEncodeCapabilitiesKHR enc{VK_STRUCTURE_TYPE_VIDEO_ENCODE_CAPABILITIES_KHR,&maps};
            if (!inspectOptions) enc.pNext = codecCaps;
            VkVideoCapabilitiesKHR caps{VK_STRUCTURE_TYPE_VIDEO_CAPABILITIES_KHR};
            caps.pNext = encode ? static_cast<void*>(&enc) : static_cast<void*>(&dec);
            MODERN_CHECK(MODERN_INSTANCE(vkGetPhysicalDeviceVideoCapabilitiesKHR)(gpu,&codec,&caps));
            item.maximum = caps.maxCodedExtent;
            item.dpb = caps.maxDpbSlots;
            VkVideoSessionCreateInfoKHR create{VK_STRUCTURE_TYPE_VIDEO_SESSION_CREATE_INFO_KHR};
            create.queueFamilyIndex = item.family;
            create.pVideoProfile = &codec;
            create.pStdHeaderVersion = &caps.stdHeaderVersion;
            create.flags = VK_VIDEO_SESSION_CREATE_INLINE_QUERIES_BIT_KHR;
            create.maxCodedExtent = size;
            uint32 referenceCount = 0;
            create.pictureFormat = Format(codec,encode ? VK_IMAGE_USAGE_VIDEO_ENCODE_SRC_BIT_KHR :
                                                      VK_IMAGE_USAGE_VIDEO_DECODE_DST_BIT_KHR,item.formats);
            create.referencePictureFormat = Format(codec,encode ? VK_IMAGE_USAGE_VIDEO_ENCODE_DPB_BIT_KHR :
                                                               VK_IMAGE_USAGE_VIDEO_DECODE_DPB_BIT_KHR,referenceCount);
            item.picture = create.pictureFormat;
            item.reference = create.referencePictureFormat;
            item.alignment = caps.minBitstreamBufferSizeAlignment;
            item.distinct = (dec.flags & VK_VIDEO_DECODE_CAPABILITY_DPB_AND_OUTPUT_DISTINCT_BIT_KHR) != 0;
            if (caps.maxDpbSlots && caps.maxActiveReferencePictures)
                create.maxDpbSlots = create.maxActiveReferencePictures = 1;
            VkVideoEncodeSessionIntraRefreshCreateInfoKHR region{VK_STRUCTURE_TYPE_VIDEO_ENCODE_SESSION_INTRA_REFRESH_CREATE_INFO_KHR};
            if (encode && inspectOptions) {
                item.quality = enc.maxQualityLevels;
                item.feedback = feedback.maxPerPartitionFeedbackEntries;
                item.refresh = refresh.intraRefreshModes;
                item.mapWidth = maps.maxQuantizationMapExtent.width;
                if (enc.flags & VK_VIDEO_ENCODE_CAPABILITY_QUANTIZATION_DELTA_MAP_BIT_KHR)
                    create.flags |= VK_VIDEO_SESSION_CREATE_ALLOW_ENCODE_QUANTIZATION_DELTA_MAP_BIT_KHR;
                if (item.refresh) {
                    region.intraRefreshMode = VkVideoEncodeIntraRefreshModeFlagBitsKHR(item.refresh & (~item.refresh+1u));
                    create.pNext = &region;
                }
                VkPhysicalDeviceVideoEncodeQualityLevelInfoKHR level{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VIDEO_ENCODE_QUALITY_LEVEL_INFO_KHR};
                level.pVideoProfile = &codec;
                VkVideoEncodeQualityLevelPropertiesKHR props{VK_STRUCTURE_TYPE_VIDEO_ENCODE_QUALITY_LEVEL_PROPERTIES_KHR,qualityCaps};
                MODERN_CHECK(MODERN_INSTANCE(vkGetPhysicalDeviceVideoEncodeQualityLevelPropertiesKHR)(gpu,&level,&props));
            } else if (!encode && op!=VK_VIDEO_CODEC_OPERATION_DECODE_VP9_BIT_KHR) {
                create.flags |= VK_VIDEO_SESSION_CREATE_INLINE_SESSION_PARAMETERS_BIT_KHR;
            }
            MODERN_CHECK(MODERN_DEVICE(vkCreateVideoSessionKHR)(m_Device,&create,nullptr,&item.session));
            auto close = [this,handle=item.session]() { MODERN_DEVICE(vkDestroyVideoSessionKHR)(m_Device,handle,nullptr); };
            try { Bind(item); } catch (...) { close(); throw; }
            Defer(close);
            sessions.push_back(item);
        }

        void Show(const char* path)
        {
            layout = Layout();
            pipeline = Graphics(layout,"73_DynamicRendering/Screen.vert",path);
        }

        void Options() override
        {
            const Session& item = sessions[mode];
            ImGui::Text("Max %u x %u   DPB %u",item.maximum.width,item.maximum.height,item.dpb);
            ImGui::Text("Queue %u   Formats %u",item.family,item.formats);
            if (item.quality) {
                ImGui::Text("Quality levels %u   Map width %u",item.quality,item.mapWidth);
                ImGui::Text("Intra mask %u   Feedback %u",item.refresh,item.feedback);
            }
        }

        void Record(VkCommandBuffer cmd) override
        {
            const Session& item = sessions[mode];
            stats = "1280x720 / "+std::to_string(item.bytes/1024)+" KB bound";
            Push p = Params();
            p.data[0] = float(item.maximum.width);
            p.data[1] = float(item.maximum.height);
            p.data[2] = float(item.dpb);
            p.data[3] = float(item.quality ? item.quality : item.formats);
            Begin(cmd);
            vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);
            vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_ALL,0,sizeof(p),&p);
            vkCmdDraw(cmd,3,1,0,0);
            End(cmd);
        }
        bool CheckResult() override { return sessions[mode].session && sessions[mode].formats; }
    };
}
