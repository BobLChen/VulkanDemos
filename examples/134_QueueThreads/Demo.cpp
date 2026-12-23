#include "../common/modern/Lab.h"
#include <future>

using namespace modern;

// 工作线程共用一个队列。创建和获取队列时要使用一致的标志，再用围栏和事件分别核对完成状态。
class QueueThreadsDemo final : public Lab
{
public:
    explicit QueueThreadsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "134  /  Queue Threads", "VK_KHR_internally_synchronized_queues",
              "One producer\0Two producers\0Four producers\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_internally_synchronized_queues");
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
        VkPhysicalDeviceInternallySynchronizedQueuesFeaturesKHR supportedInternal = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INTERNALLY_SYNCHRONIZED_QUEUES_FEATURES_KHR};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedInternal;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedInternal.internallySynchronizedQueues)
        {
            return "internallySynchronizedQueues";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Internal.internallySynchronizedQueues = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Internal;
        m_Internal.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        // Use a second device so the engine's own presentation queue stays unchanged.
        const uint32 family = m_VulkanDevice->GetGraphicsQueue()->GetFamilyIndex();
        float priority = 0.5f;
        VkDeviceQueueCreateInfo q{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
        q.flags = VK_DEVICE_QUEUE_CREATE_INTERNALLY_SYNCHRONIZED_BIT_KHR;
        q.queueFamilyIndex = family;
        q.queueCount = 1;
        q.pQueuePriorities = &priority;
        const char* name = "VK_KHR_internally_synchronized_queues";
        auto option = m_Internal;
        option.pNext = nullptr;
        VkDeviceCreateInfo create{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &option};
        create.queueCreateInfoCount = 1;
        create.pQueueCreateInfos = &q;
        create.enabledExtensionCount = 1;
        create.ppEnabledExtensionNames = &name;
        MODERN_CHECK(vkCreateDevice(m_Gpu, &create, nullptr, &m_Worker));
        Defer(
            [this]()
            {
                vkDestroyDevice(m_Worker, nullptr);
            });
        VkDeviceQueueInfo2 info{VK_STRUCTURE_TYPE_DEVICE_QUEUE_INFO_2};
        info.flags = q.flags;
        info.queueFamilyIndex = family;
        auto get = reinterpret_cast<PFN_vkGetDeviceQueue2>(vkGetDeviceProcAddr(m_Worker, "vkGetDeviceQueue2"));
        if (!get)
        {
            throw std::runtime_error("vkGetDeviceQueue2");
        }
        get(m_Worker, &info, &m_Queue);
        VkCommandPool pool;
        VkCommandPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
        poolInfo.queueFamilyIndex = family;
        MODERN_CHECK(vkCreateCommandPool(m_Worker, &poolInfo, nullptr, &pool));
        Defer(
            [this, pool]()
            {
                vkDestroyCommandPool(m_Worker, pool, nullptr);
            });
        VkCommandBufferAllocateInfo alloc{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        alloc.commandPool = pool;
        alloc.commandBufferCount = 4;
        MODERN_CHECK(vkAllocateCommandBuffers(m_Worker, &alloc, m_Jobs));
        for (int i = 0; i < 4; ++i)
        {
            VkEventCreateInfo event{VK_STRUCTURE_TYPE_EVENT_CREATE_INFO};
            MODERN_CHECK(vkCreateEvent(m_Worker, &event, nullptr, &m_Signals[i]));
            Defer(
                [this, i]()
                {
                    vkDestroyEvent(m_Worker, m_Signals[i], nullptr);
                });
            VkFenceCreateInfo fence{VK_STRUCTURE_TYPE_FENCE_CREATE_INFO};
            MODERN_CHECK(vkCreateFence(m_Worker, &fence, nullptr, &m_Done[i]));
            Defer(
                [this, i]()
                {
                    vkDestroyFence(m_Worker, m_Done[i], nullptr);
                });
            VkCommandBufferBeginInfo start{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
            MODERN_CHECK(vkBeginCommandBuffer(m_Jobs[i], &start));
            vkCmdSetEvent(m_Jobs[i], m_Signals[i], VK_PIPELINE_STAGE_ALL_COMMANDS_BIT);
            MODERN_CHECK(vkEndCommandBuffer(m_Jobs[i]));
        }
        Defer(
            [this]()
            {
                vkDeviceWaitIdle(m_Worker);
            });
        m_Layout = Layout();

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("134_QueueThreads/Lanes.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        uint32 count = 1u << m_Mode;
        MODERN_CHECK(vkResetFences(m_Worker, count, m_Done));
        std::future<VkResult> pending[4];
        for (uint32 i = 0; i < count; ++i)
        {
            MODERN_CHECK(vkResetEvent(m_Worker, m_Signals[i]));
            pending[i] = std::async(std::launch::async,
                [this, i]()
                {
                    VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
                    submit.commandBufferCount = 1;
                    submit.pCommandBuffers = &m_Jobs[i];
                    return vkQueueSubmit(m_Queue, 1, &submit, m_Done[i]);
                });
        }
        for (uint32 i = 0; i < count; ++i)
        {
            MODERN_CHECK(pending[i].get());
        }
        MODERN_CHECK(vkWaitForFences(m_Worker, count, m_Done, VK_TRUE, 2000000000ull));
        m_Completed = 0;
        for (uint32 i = 0; i < count; ++i)
        {
            m_Completed += vkGetEventStatus(m_Worker, m_Signals[i]) == VK_EVENT_SET;
        }
        m_Stats = "GPU events " + std::to_string(m_Completed) + " / " + std::to_string(count);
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

        auto pc = Params();
        pc.data[0] = float(m_Completed);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(pc), &pc);
        vkCmdDraw(cmd, 3, 1, 0, 0);
        vkCmdEndRendering(cmd);
    }

    virtual bool CheckResult() override
    {
        return m_Completed == (1u << m_Mode);
    }

private:
    VkPhysicalDeviceInternallySynchronizedQueuesFeaturesKHR m_Internal{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_INTERNALLY_SYNCHRONIZED_QUEUES_FEATURES_KHR};
    VkDevice                        m_Worker{};
    VkQueue                         m_Queue{};
    VkCommandBuffer                 m_Jobs[4]{};
    VkEvent                         m_Signals[4]{};
    VkFence                         m_Done[4]{};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    uint32                          m_Completed = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<QueueThreadsDemo>(cmdLine);
}
