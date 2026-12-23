#include "../common/modern/Lab.h"

using namespace modern;

class TimelineSubmission final : public Lab
{
public:
    explicit TimelineSubmission(const std::vector<std::string>& args)
        : Lab(args, "74  /  Timeline Submission", "vkQueueSubmit2 / vkCmdCopyBuffer2",
              "Radial analyser\0Equalizer\0Stereo waveform\0", 3)
    {
        profile.Need(profile.v12.timelineSemaphore, "timelineSemaphore");
    }

    VkSemaphore ready = VK_NULL_HANDLE;
    VkCommandBuffer jobs[2] = {};
    VkDescriptorSet produce, consume;
    VkPipelineLayout layout;
    VkPipeline analyse, draw;
    Buffer *source, *samples;
    uint64_t completed = 0;
    static constexpr uint32 bytes = 128 * 4 * sizeof(float);

    void Build() override
    {
        VkSemaphoreTypeCreateInfo timeline{VK_STRUCTURE_TYPE_SEMAPHORE_TYPE_CREATE_INFO};
        timeline.semaphoreType = VK_SEMAPHORE_TYPE_TIMELINE;
        VkSemaphoreCreateInfo info{VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        info.pNext = &timeline;
        MODERN_CHECK(vkCreateSemaphore(m_Device, &info, nullptr, &ready));
        Defer([this]() { vkDestroySemaphore(m_Device, ready, nullptr); });
        VkCommandBufferAllocateInfo commands{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        commands.commandPool = m_CommandPool;
        commands.commandBufferCount = 2;
        MODERN_CHECK(vkAllocateCommandBuffers(m_Device, &commands, jobs));
        Defer([this]() { vkFreeCommandBuffers(m_Device, m_CommandPool, 2, jobs); });

        source = NewBuffer(bytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
        samples = NewBuffer(bytes, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT);
        auto sets = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1,
                                VK_SHADER_STAGE_COMPUTE_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
        produce = Allocate(sets, {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
        consume = Allocate(sets, {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
        WriteBuffer(produce, 0, source);
        WriteBuffer(consume, 0, samples);
        layout = Layout({sets});
        analyse = Compute(layout, "74_TimelineSubmission/Spectrum.comp");
        draw = Graphics(layout, "73_DynamicRendering/Screen.vert", "74_TimelineSubmission/Scope.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        MODERN_CHECK(vkBeginCommandBuffer(jobs[0], &begin));
        Dispatch(jobs[0], analyse, layout, produce, 2, 1);
        MODERN_CHECK(vkEndCommandBuffer(jobs[0]));

        MODERN_CHECK(vkBeginCommandBuffer(jobs[1], &begin));
        VkBufferCopy2 region{VK_STRUCTURE_TYPE_BUFFER_COPY_2};
        region.size = bytes;
        VkCopyBufferInfo2 copy{VK_STRUCTURE_TYPE_COPY_BUFFER_INFO_2};
        copy.srcBuffer = source->buffer;
        copy.dstBuffer = samples->buffer;
        copy.regionCount = 1;
        copy.pRegions = &region;
        MODERN_DEVICE(vkCmdCopyBuffer2)(jobs[1], &copy);
        Barrier(jobs[1], VK_PIPELINE_STAGE_2_COPY_BIT, VK_ACCESS_2_TRANSFER_WRITE_BIT,
                VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT, VK_ACCESS_2_SHADER_STORAGE_READ_BIT);
        MODERN_CHECK(vkEndCommandBuffer(jobs[1]));

        // Signal an odd value after compute. Copy waits only at its first dependent stage.
        VkSubmitInfo2 submit[2] = {};
        VkCommandBufferSubmitInfo buffers[2] = {};
        VkSemaphoreSubmitInfo signals[2] = {};
        for (uint32 i = 0; i < 2; ++i) {
            buffers[i].sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO;
            buffers[i].commandBuffer = jobs[i];
            signals[i].sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO;
            signals[i].semaphore = ready;
            signals[i].value = uint64_t(frame) * 2 + i + 1;
            signals[i].stageMask = i == 0 ? VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT : VK_PIPELINE_STAGE_2_COPY_BIT;
            submit[i].sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2;
            submit[i].commandBufferInfoCount = 1;
            submit[i].pCommandBufferInfos = &buffers[i];
            submit[i].signalSemaphoreInfoCount = 1;
            submit[i].pSignalSemaphoreInfos = &signals[i];
        }
        auto wait = signals[0];
        wait.stageMask = VK_PIPELINE_STAGE_2_COPY_BIT;
        submit[1].waitSemaphoreInfoCount = 1;
        submit[1].pWaitSemaphoreInfos = &wait;
        MODERN_CHECK(MODERN_DEVICE(vkQueueSubmit2)(m_GfxQueue, 2, submit, VK_NULL_HANDLE));
        Begin(cmd);
        Draw(cmd, draw, layout, 3, 1, consume);
        End(cmd);
    }

    void AfterPresent() override
    {
        MODERN_CHECK(MODERN_DEVICE(vkGetSemaphoreCounterValue)(m_Device, ready, &completed));
        stats = "Timeline  " + std::to_string(completed - 1) + "  ->  " + std::to_string(completed);
    }

    bool CheckResult() override { return completed == 2 * uint64_t(frame + 1); }
};

MODERN_DEMO(TimelineSubmission)
