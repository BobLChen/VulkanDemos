#include "../common/modern/Lab.h"

using namespace modern;

// 在 Main.comp 中按二维邻域组织导数计算。
// 边缘调用也要参与邻域运算，只在写入时限制图像范围。
class ComputeDerivativesDemo final : public Lab
{
public:
    explicit ComputeDerivativesDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "116  /  Compute Derivatives", "VK_KHR_compute_shader_derivatives",
              "Raw\0Gradient\0Antialiased\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_compute_shader_derivatives");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceComputeShaderDerivativesFeaturesKHR supportedDeriv = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMPUTE_SHADER_DERIVATIVES_FEATURES_KHR};
        supported.pNext = &supportedDeriv;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedDeriv.computeDerivativeGroupQuads)
        {
            return "computeDerivativeGroupQuads";
        }

        m_Deriv.computeDerivativeGroupQuads = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Deriv;
        m_Deriv.pNext = &m_Vulkan13;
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

        VkComputePipelineCreateInfo computeInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        computeInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        computeInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        computeInfo.stage.module = Module("116_ComputeDerivatives/Main.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        computeInfo.stage.pName = "main";
        computeInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &computeInfo, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
    }

private:
    VkPhysicalDeviceComputeShaderDerivativesFeaturesKHR m_Deriv{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMPUTE_SHADER_DERIVATIVES_FEATURES_KHR};
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<ComputeDerivativesDemo>(cmdLine);
}
