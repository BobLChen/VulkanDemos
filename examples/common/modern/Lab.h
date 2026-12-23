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

    struct Raster
    {
        VkPrimitiveTopology topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        VkPolygonMode polygon = VK_POLYGON_MODE_FILL;
        VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT;
        bool libraries = false;
        bool restart = false;
        bool depth = false;
        bool noVertexInput = false;
        float width = 1.0f;
        std::vector<VkDynamicState> dynamic = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        std::vector<VkVertexInputBindingDescription> bindings;
        std::vector<VkVertexInputAttributeDescription> attributes;
        std::vector<VkFormat> formats = {VK_FORMAT_R8G8B8A8_UNORM};
        bool clampDepth = false;
        bool biasDepth = false;
        const void* viewportNext = nullptr;
        const void* rasterNext = nullptr;
        const void* vertexNext = nullptr;
        const void* pipelineNext = nullptr;
        VkPipelineCreateFlags flags = 0;
        VkRenderPass renderPass = VK_NULL_HANDLE;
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
    class Lab : public DemoBase
    {
        ImageGUIContext ui;
        vk_demo::DVKShader* blitShader = nullptr;
        vk_demo::DVKMaterial* display = nullptr;
        std::vector<std::function<void()>> cleanup;
        const char* feature;
        const char* choices;
        int choiceCount;
        bool verify = false;
        bool running = true;
        Buffer* pixels = nullptr;
        VkImageLayout canvasLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        void Composite(VkCommandBuffer cmd, int index);
        void Controls(float delta);
        bool Inspect();

    protected:
        Profile profile;
        VkPhysicalDevice gpu = VK_NULL_HANDLE;
        VkExtent2D extent = {};
        Texture* canvas = nullptr;
        int mode = 0;
        float seconds = 0.0f;
        float value = 0.65f;
        uint32 frame = 0;
        uint32 changedPixels = 0;
        std::string stats;

        Lab(const std::vector<std::string>& args, const char* title, const char* featureName,
            const char* modes, int count);
        virtual void Build() = 0;
        virtual void Record(VkCommandBuffer cmd) = 0;
        virtual void Options() {}
        virtual bool CheckResult() { return true; }
        virtual void AfterPresent() {}
        virtual void BeforeRelease() {}

        template<typename F> F DeviceProc(const char* name) const
        {
            F fn = reinterpret_cast<F>(vkGetDeviceProcAddr(m_Device, name));
            if (!fn) throw std::runtime_error(name);
            return fn;
        }
        template<typename F> F InstanceProc(const char* name) const
        {
            F fn = reinterpret_cast<F>(vkGetInstanceProcAddr(GetVulkanRHI()->GetInstance(), name));
            if (!fn) throw std::runtime_error(name);
            return fn;
        }

        void Defer(std::function<void()> action) { cleanup.push_back(std::move(action)); }
        void Extension(const char* name) { deviceExtensions.push_back(name); }
        Buffer* NewBuffer(VkDeviceSize size, VkBufferUsageFlags usage, void* initial = nullptr,
            VkMemoryPropertyFlags memory = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
        Texture* NewImage(VkFormat format, VkImageUsageFlags usage, VkExtent2D size = {},
            VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT, VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT);
        std::vector<uint32> Code(const char* path);
        VkDeviceAddress Address(Buffer* buffer);
        template<typename T> T Properties(VkStructureType type)
        {
            T result{type};
            VkPhysicalDeviceProperties2 info{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2, &result};
            InstanceProc<PFN_vkGetPhysicalDeviceProperties2>("vkGetPhysicalDeviceProperties2")(gpu, &info);
            return result;
        }
        VkShaderModule Module(const char* path, VkShaderStageFlagBits stage);
        VkPipelineLayout Layout(std::vector<VkDescriptorSetLayout> sets = {}, uint32 bytes = sizeof(Push),
                                VkShaderStageFlags stages = VK_SHADER_STAGE_ALL, VkPipelineLayoutCreateFlags flags = 0);
        VkDescriptorSetLayout SetLayout(std::vector<VkDescriptorSetLayoutBinding> bindings,
                                        VkDescriptorSetLayoutCreateFlags flags = 0, const void* next = nullptr);
        VkDescriptorSet Allocate(VkDescriptorSetLayout layout, std::vector<VkDescriptorPoolSize> sizes,
                                 VkDescriptorPoolCreateFlags flags = 0, const void* next = nullptr);
        void WriteImage(VkDescriptorSet set, uint32 binding, Texture* image, VkDescriptorType type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
                        VkImageLayout layout = VK_IMAGE_LAYOUT_GENERAL, uint32 element = 0);
        void WriteBuffer(VkDescriptorSet set, uint32 binding, Buffer* buffer, VkDescriptorType type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
        VkPipeline Own(VkPipeline pipeline);
        VkPipeline Graphics(VkPipelineLayout layout, const char* vertex, const char* fragment,
                            const Raster& raster = {}, const char* task = nullptr);
        VkPipeline Compute(VkPipelineLayout layout, const char* path, const void* next = nullptr,
                           VkPipelineCreateFlags flags = 0, const void* shaderNext = nullptr);
        Push Params() const { return {seconds, float(extent.width) / extent.height, mode, value}; }
        void Draw(VkCommandBuffer cmd, VkPipeline pipeline, VkPipelineLayout layout,
                  uint32 vertices = 3, uint32 instances = 1, VkDescriptorSet set = VK_NULL_HANDLE);
        void Dispatch(VkCommandBuffer cmd, VkPipeline pipeline, VkPipelineLayout layout, VkDescriptorSet set,
                      uint32 x = 0, uint32 y = 0);
        void Barrier(VkCommandBuffer cmd, VkPipelineStageFlags2 src, VkAccessFlags2 writes,
                     VkPipelineStageFlags2 dst, VkAccessFlags2 reads);
        void Transition(VkCommandBuffer cmd, VkImage image, VkImageLayout oldLayout, VkImageLayout newLayout,
                        VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT);
        void Canvas(VkCommandBuffer cmd, VkImageLayout layout);
        void Viewport(VkCommandBuffer cmd, uint32 x = 0, uint32 y = 0, uint32 w = 0, uint32 h = 0);
        void Begin(VkCommandBuffer cmd, VkClearColorValue clear = {{0.013f, 0.024f, 0.053f, 1.0f}},
                   VkAttachmentLoadOp load = VK_ATTACHMENT_LOAD_OP_CLEAR);
        void End(VkCommandBuffer cmd);

        PFN_vkCmdBeginRendering beginRendering = nullptr;
        PFN_vkCmdEndRendering endRendering = nullptr;
        PFN_vkCmdPipelineBarrier2 pipelineBarrier2 = nullptr;
        PFN_vkCmdCopyImageToBuffer2 copyImageToBuffer2 = nullptr;

    public:
        bool Init() final;
        void Loop(float time, float delta) final;
        void Exist() final;
    };

    inline void Check(VkResult result, const char* call)
    {
        if (result != VK_SUCCESS) throw std::runtime_error(std::string(call) + " returned " + std::to_string(result));
    }
}

#define MODERN_CHECK(call) ::modern::Check((call), #call)
#define MODERN_DEVICE(fn) DeviceProc<PFN_##fn>(#fn)
#define MODERN_INSTANCE(fn) InstanceProc<PFN_##fn>(#fn)
#define MODERN_DEMO(type) \
    std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& args) \
    { \
        return std::make_shared<type>(args); \
    }
