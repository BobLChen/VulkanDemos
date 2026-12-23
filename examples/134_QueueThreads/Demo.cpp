#include "../common/modern/Lab.h"
#include <future>

using namespace modern;

class QueueThreads final : public Lab
{
public:
    explicit QueueThreads(const std::vector<std::string>& args)
        : Lab(args, "134  /  Queue Threads", "VK_KHR_internally_synchronized_queues",
              "One producer\0Two producers\0Four producers\0", 3)
    {
        Extension("VK_KHR_internally_synchronized_queues");
        profile.Attach(internal);
        profile.Need(internal.internallySynchronizedQueues, "internallySynchronizedQueues");
    }

    VkPhysicalDeviceInternallySynchronizedQueuesFeaturesKHR internal{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INTERNALLY_SYNCHRONIZED_QUEUES_FEATURES_KHR};

    VkDevice worker{};
    VkQueue queue{};
    VkCommandBuffer jobs[4]{};
    VkEvent signals[4]{};
    VkFence done[4]{};
    VkPipelineLayout layout;
    VkPipeline pipeline;
    uint32 completed=0;

    void Build() override
    {
        // Use a second device so the engine's own presentation queue stays unchanged.
        const uint32 family=m_VulkanDevice->GetGraphicsQueue()->GetFamilyIndex();
        float priority=0.5f;
        VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        q.flags=VK_DEVICE_QUEUE_CREATE_INTERNALLY_SYNCHRONIZED_BIT_KHR;
        q.queueFamilyIndex=family;
        q.queueCount=1;
        q.pQueuePriorities=&priority;
        const char* name="VK_KHR_internally_synchronized_queues";
        auto option=internal;
        option.pNext=nullptr;
        VkDeviceCreateInfo create{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,&option};
        create.queueCreateInfoCount=1;
        create.pQueueCreateInfos=&q;
        create.enabledExtensionCount=1;
        create.ppEnabledExtensionNames=&name;
        MODERN_CHECK(vkCreateDevice(gpu,&create,nullptr,&worker));
        Defer([this]() { vkDestroyDevice(worker,nullptr); });
        VkDeviceQueueInfo2 info{VK_STRUCTURE_TYPE_DEVICE_QUEUE_INFO_2};
        info.flags=q.flags;
        info.queueFamilyIndex=family;
        auto get=reinterpret_cast<PFN_vkGetDeviceQueue2>(vkGetDeviceProcAddr(worker,"vkGetDeviceQueue2"));
        if (!get) throw std::runtime_error("vkGetDeviceQueue2");
        get(worker,&info,&queue);
        VkCommandPool pool;
        VkCommandPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        poolInfo.queueFamilyIndex=family;
        MODERN_CHECK(vkCreateCommandPool(worker,&poolInfo,nullptr,&pool));
        Defer([this,pool]() { vkDestroyCommandPool(worker,pool,nullptr); });
        VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        alloc.commandPool=pool;
        alloc.commandBufferCount=4;
        MODERN_CHECK(vkAllocateCommandBuffers(worker,&alloc,jobs));
        for (int i=0;i<4;++i) {
            VkEventCreateInfo event{VK_STRUCTURE_TYPE_EVENT_CREATE_INFO};
            MODERN_CHECK(vkCreateEvent(worker,&event,nullptr,&signals[i]));
            Defer([this,i]() { vkDestroyEvent(worker,signals[i],nullptr); });
            VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
            MODERN_CHECK(vkCreateFence(worker,&fence,nullptr,&done[i]));
            Defer([this,i]() { vkDestroyFence(worker,done[i],nullptr); });
            VkCommandBufferBeginInfo start{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
            MODERN_CHECK(vkBeginCommandBuffer(jobs[i],&start));
            vkCmdSetEvent(jobs[i],signals[i],VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);
            MODERN_CHECK(vkEndCommandBuffer(jobs[i]));
        }
        Defer([this]() { vkDeviceWaitIdle(worker); });
        layout=Layout();
        pipeline=Graphics(layout,"73_DynamicRendering/Screen.vert","134_QueueThreads/Lanes.frag");
    }

    void Record(VkCommandBuffer cmd) override
    {
        uint32 count=1u<<mode;
        MODERN_CHECK(vkResetFences(worker,count,done));
        std::future<VkResult> pending[4];
        for (uint32 i=0;i<count;++i) {
            MODERN_CHECK(vkResetEvent(worker,signals[i]));
            pending[i]=std::async(std::launch::async,[this,i]() {
                VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
                submit.commandBufferCount=1;
                submit.pCommandBuffers=&jobs[i];
                return vkQueueSubmit(queue,1,&submit,done[i]);
            });
        }
        for (uint32 i=0;i<count;++i) MODERN_CHECK(pending[i].get());
        MODERN_CHECK(vkWaitForFences(worker,count,done,VK_TRUE,2000000000ull));
        completed=0;
        for (uint32 i=0;i<count;++i) completed+=vkGetEventStatus(worker,signals[i])==VK_EVENT_SET;
        stats="GPU events "+std::to_string(completed)+" / "+std::to_string(count);
        Begin(cmd);
        auto pc=Params();
        pc.data[0]=float(completed);
        vkCmdBindPipeline(cmd,VK_PIPELINE_BIND_POINT_GRAPHICS,pipeline);
        vkCmdPushConstants(cmd,layout,VK_SHADER_STAGE_ALL,0,sizeof(pc),&pc);
        vkCmdDraw(cmd,3,1,0,0);
        End(cmd);
    }
    bool CheckResult() override { return completed==(1u<<mode); }
};

MODERN_DEMO(QueueThreads)
