#include "../common/modern/Lab.h"

using namespace modern;

// 区分创建反馈与对象标记。前者说明驱动报告了什么，后者能证明当前选中了哪一条管线。
class PipelineFeedbackDemo final : public Lab
{
public:
    explicit PipelineFeedbackDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "94  /  Pipeline Feedback", "pipelineCreationFeedback / privateData / toolingInfo",
              "Original\0Cache probe\0Tagged pipelines\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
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
        supported.pNext = &supportedVulkan13;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.pipelineCreationCacheControl)
        {
            return "pipelineCreationCacheControl";
        }
        if (!supportedVulkan13.privateData)
        {
            return "privateData";
        }

        m_Vulkan13.pipelineCreationCacheControl = VK_TRUE;
        m_Vulkan13.privateData = VK_TRUE;
        return nullptr;
    }

    virtual void Build() override
    {
        // The storage image at binding 0 is the image written by the compute shader.
        const VkDescriptorSetLayoutBinding output = {0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1,
            VK_SHADER_STAGE_COMPUTE_BIT, nullptr};
        VkDescriptorSetLayout binding = SetLayout({output});
        m_Table = Allocate(binding, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}});
        WriteImage(m_Table, 0, m_Canvas, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, VK_IMAGE_LAYOUT_GENERAL);
        m_Layout = Layout({binding});

        auto tools = MODERN_INSTANCE(vkGetPhysicalDeviceToolProperties);
        uint32 count = 0;
        MODERN_CHECK(tools(m_Gpu, &count, nullptr));
        std::vector<VkPhysicalDeviceToolProperties> list(count,
            {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_TOOL_PROPERTIES});
        if (count)
        {
            MODERN_CHECK(tools(m_Gpu, &count, list.data()));
        }
        m_ToolsText = count ? list.front().name : "No tools attached";
        VkPrivateDataSlotCreateInfo slotInfo{VK_STRUCTURE_TYPE_PRIVATE_DATA_SLOT_CREATE_INFO};
        MODERN_CHECK(MODERN_DEVICE(vkCreatePrivateDataSlot)(m_Device, &slotInfo, nullptr, &m_Slot));
        Defer(
            [this]()
            {
                MODERN_DEVICE(vkDestroyPrivateDataSlot)(m_Device, m_Slot, nullptr);
            });

        VkPipelineCreationFeedbackCreateInfo timing{VK_STRUCTURE_TYPE_PIPELINE_CREATION_FEEDBACK_CREATE_INFO};
        VkComputePipelineCreateInfo info{VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, &timing};
        info.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        info.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        info.stage.module = Module("94_PipelineFeedback/Main.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        info.stage.pName = "main";
        info.layout = m_Layout;
        for (int i = 0; i < 2; ++i)
        {
            timing.pPipelineCreationFeedback = &m_Feedback[i];
            info.flags = i ? VK_PIPELINE_CREATE_FAIL_ON_PIPELINE_COMPILE_REQUIRED_BIT : 0;
            VkResult r = vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &info, nullptr, &m_Passes[i]);
            if (r == VK_PIPELINE_COMPILE_REQUIRED)
            {
                m_Retry = true;
                info.flags = 0;
                r = vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &info, nullptr, &m_Passes[i]);
            }
            MODERN_CHECK(r);
            Own(m_Passes[i]);
            MODERN_CHECK(MODERN_DEVICE(vkSetPrivateData)(m_Device, VK_OBJECT_TYPE_PIPELINE, uint64_t(m_Passes[i]),
                m_Slot, uint64_t(i + 1)));
        }
    }

    virtual void Options() override
    {
        ImGui::Text("Tool %.34s", m_ToolsText.c_str());
        for (int i = 0; i < 2; ++i)
        {
            if (m_Feedback[i].flags & VK_PIPELINE_CREATION_FEEDBACK_VALID_BIT)
            {
                ImGui::Text("Build %d   %.2f us", i + 1, m_Feedback[i].duration / 1000.);
            }
            else
            {
                ImGui::Text("Build %d   time unavailable", i + 1);
            }
        }
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        const int i = m_Mode < 2 ? m_Mode : int(m_Seconds * 2) % 2;
        m_Pipeline = m_Passes[i];
        MODERN_DEVICE(vkGetPrivateData)(m_Device, VK_OBJECT_TYPE_PIPELINE, uint64_t(m_Pipeline), m_Slot, &m_Tag);
        m_Stats = "Tag " + std::to_string(m_Tag) + (m_Retry ? " / recompiled" : " / compile not required");
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        auto p = Params();
        p.data[0] = float(m_Tag);
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
    }

    virtual bool CheckResult() override
    {
        return m_Tag == (m_Pipeline == m_Passes[0] ? 1u : 2u);
    }

private:
    VkPipeline                      m_Passes[2] = {};
    VkPipelineCreationFeedback      m_Feedback[2] = {};
    VkPrivateDataSlot               m_Slot = VK_NULL_HANDLE;
    bool                            m_Retry = false;
    uint64_t                        m_Tag = 0;
    std::string                     m_ToolsText;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<PipelineFeedbackDemo>(cmdLine);
}
