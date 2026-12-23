#pragma once

#include "Vulkan/VulkanCommon.h"
#include <memory>
#include <vector>

namespace vk_demo { class DVKTexture; }

// The examples render in window coordinates. This pass transforms only the final image,
// including UI and debug viewports, to the Android surface's native orientation.
class AndroidPresentation
{
public:
    AndroidPresentation(std::shared_ptr<VulkanDevice> device, const VkSwapchainCreateInfoKHR& info,
                        VkExtent2D logical, std::vector<VkImage>& images);
    ~AndroidPresentation();
    void Append(VkSubmitInfo& submit, uint32 index);
    AndroidPresentation(const AndroidPresentation&) = delete;
    AndroidPresentation& operator=(const AndroidPresentation&) = delete;

private:
    struct Frame
    {
        std::unique_ptr<vk_demo::DVKTexture> color;
        VkImageView view = VK_NULL_HANDLE;
        VkFramebuffer framebuffer = VK_NULL_HANDLE;
        VkCommandBuffer command = VK_NULL_HANDLE;
    };

    void CreatePipeline(const VkSwapchainCreateInfoKHR& info);
    void Record(const Frame& frame, VkDescriptorSet set, const VkSwapchainCreateInfoKHR& info);

    VkDevice device;
    VkCommandPool pool = VK_NULL_HANDLE;
    VkDescriptorPool descriptors = VK_NULL_HANDLE;
    VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
    VkRenderPass pass = VK_NULL_HANDLE;
    VkPipelineLayout layout = VK_NULL_HANDLE;
    VkPipeline pipeline = VK_NULL_HANDLE;
    std::vector<Frame> frames;
    std::vector<VkCommandBuffer> submission;
};
