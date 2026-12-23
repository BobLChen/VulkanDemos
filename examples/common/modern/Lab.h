#pragma once

#include "Demo/DVKCommon.h"
#include "Profile.h"
#include <array>
#include <stdexcept>

namespace modern
{
    using Texture = vk_demo::DVKTexture;
    using Buffer = vk_demo::DVKBuffer;
    using Shader = vk_demo::DVKShaderModule;

    // Defaults for the single color attachment drawn in lesson 73. No pipeline is created here.
    // Keep all state alive until the lesson calls vkCreateGraphicsPipelines.
    struct GraphicsPipelineState
    {
        GraphicsPipelineState();
        GraphicsPipelineState(const GraphicsPipelineState&) = delete;
        GraphicsPipelineState& operator=(const GraphicsPipelineState&) = delete;

        VkPipelineShaderStageCreateInfo stages[2] = {};
        VkPipelineVertexInputStateCreateInfo vertexInput = {
            VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        VkPipelineInputAssemblyStateCreateInfo assembly = {
            VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
        VkPipelineViewportStateCreateInfo viewport = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        VkPipelineRasterizationStateCreateInfo rasterization = {
            VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        VkPipelineMultisampleStateCreateInfo multisample = {
            VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        VkPipelineDepthStencilStateCreateInfo depthStencil = {
            VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        VkPipelineColorBlendAttachmentState colorBlend = {};
        VkPipelineColorBlendStateCreateInfo blend = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        VkDynamicState viewportStates[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo dynamic = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
        VkFormat colorFormat = VK_FORMAT_R8G8B8A8_UNORM;
        VkPipelineRenderingCreateInfo rendering = {VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
        VkGraphicsPipelineCreateInfo pipeline = {VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    };

    struct Push
    {
        float time, aspect;
        int mode;
        float value;
        float data[4] = {};
    };

    // This code is shared by the numbered projects. It borrows the old engine's
    // window, queue, ImGui and presentation, without changing its render passes.
    class Lab : public DemoBase, protected Profile
    {
        ImageGUIContext m_Ui;
        vk_demo::DVKShader* m_BlitShader = nullptr;
        vk_demo::DVKMaterial* m_Display = nullptr;
        std::vector<std::function<void()>> m_Cleanup;
        const char* m_Feature;
        const char* m_Choices;
        int m_ChoiceCount;
        bool m_Verify = false;
        bool m_Running = true;
        Buffer* m_Pixels = nullptr;
        void Composite(VkCommandBuffer cmd, int index);
        void Controls(float delta);
        bool Inspect();

    protected:
        VkImageLayout m_CanvasLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        VkPhysicalDevice m_Gpu = VK_NULL_HANDLE;
        VkExtent2D m_Extent = {};
        Texture* m_Canvas = nullptr;
        int m_Mode = 0;
        float m_Seconds = 0.0f;
        float m_Value = 0.65f;
        uint32 m_Frame = 0;
        uint32 m_ChangedPixels = 0;
        std::string m_Stats;

        Lab(const std::vector<std::string>& args, const char* title, const char* featureName, const char* modes,
            int count);
        virtual void Build() = 0;
        virtual void Record(VkCommandBuffer cmd) = 0;

        virtual void Options()
        {
        }

        virtual bool CheckResult()
        {
            return true;
        }

        virtual void AfterPresent()
        {
        }

        virtual void BeforeRelease()
        {
        }

        template<typename F>
        F DeviceProc(const char* name) const
        {
            F fn = reinterpret_cast<F>(vkGetDeviceProcAddr(m_Device, name));
            if (!fn)
            {
                throw std::runtime_error(name);
            }
            return fn;
        }

        template<typename F>
        F InstanceProc(const char* name) const
        {
            F fn = reinterpret_cast<F>(vkGetInstanceProcAddr(GetVulkanRHI()->GetInstance(), name));
            if (!fn)
            {
                throw std::runtime_error(name);
            }
            return fn;
        }

        void Defer(std::function<void()> action)
        {
            m_Cleanup.push_back(std::move(action));
        }

        Buffer* NewBuffer(VkDeviceSize size, VkBufferUsageFlags usage, void* initial = nullptr,
            VkMemoryPropertyFlags memory = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                           VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        Texture* NewImage(VkFormat format, VkImageUsageFlags usage, VkExtent2D size = {},
            VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT,
            VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT);
        std::vector<uint32> Code(const char* path);
        VkDeviceAddress Address(Buffer* buffer);

        template<typename T>
        T Properties(VkStructureType type)
        {
            T result{type};
            VkPhysicalDeviceProperties2 info{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &result};
            InstanceProc<PFN_vkGetPhysicalDeviceProperties2>("vkGetPhysicalDeviceProperties2")(m_Gpu, &info);
            return result;
        }

        VkShaderModule Module(const char* path, VkShaderStageFlagBits stage);
        VkPipelineLayout Layout(std::vector<VkDescriptorSetLayout> sets = {}, uint32 bytes = sizeof(Push),
            VkShaderStageFlags stages = VK_SHADER_STAGE_ALL, VkPipelineLayoutCreateFlags flags = 0);
        VkDescriptorSetLayout SetLayout(std::vector<VkDescriptorSetLayoutBinding> bindings,
            VkDescriptorSetLayoutCreateFlags flags = 0, const void* next = nullptr);
        VkDescriptorSet Allocate(VkDescriptorSetLayout layout, std::vector<VkDescriptorPoolSize> sizes,
            VkDescriptorPoolCreateFlags flags = 0, const void* next = nullptr);
        void WriteImage(VkDescriptorSet set, uint32 binding, Texture* image,
            VkDescriptorType type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
            VkImageLayout layout = VK_IMAGE_LAYOUT_GENERAL, uint32 element = 0);
        void WriteBuffer(VkDescriptorSet set, uint32 binding, Buffer* buffer,
            VkDescriptorType type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
        VkPipeline Own(VkPipeline pipeline);

        Push Params() const
        {
            return {m_Seconds, float(m_Extent.width) / m_Extent.height, m_Mode, m_Value};
        }

        void Barrier(VkCommandBuffer cmd, VkPipelineStageFlags2 src, VkAccessFlags2 writes,
            VkPipelineStageFlags2 dst, VkAccessFlags2 reads);
        void Transition(VkCommandBuffer cmd, VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout,
            VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT);
        void TransitionCanvas(VkCommandBuffer cmd, VkImageLayout layout);
        void Viewport(VkCommandBuffer cmd, uint32 x = 0, uint32 y = 0, uint32 w = 0, uint32 h = 0);
        PFN_vkCmdBeginRendering vkCmdBeginRendering = nullptr;
        PFN_vkCmdEndRendering vkCmdEndRendering = nullptr;
        PFN_vkCmdPipelineBarrier2 vkCmdPipelineBarrier2 = nullptr;
        PFN_vkCmdCopyImageToBuffer2 vkCmdCopyImageToBuffer2 = nullptr;

    public:
        bool Init() final;
        void Loop(float time, float delta) final;
        void Exist() final;
    };

    inline void Check(VkResult result, const char* call)
    {
        if (result != VK_SUCCESS)
        {
            throw std::runtime_error(std::string(call) + " returned " + std::to_string(result));
        }
    }
}

#define MODERN_CHECK(call) ::modern::Check((call), #call)
#define MODERN_DEVICE(fn) DeviceProc<PFN_##fn>(#fn)
#define MODERN_INSTANCE(fn) InstanceProc<PFN_##fn>(#fn)
