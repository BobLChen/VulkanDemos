#include "../common/modern/Lab.h"

using namespace modern;

// 区分调度占用率参数与写给着色器的常量。查看 Main.comp 如何让多个调用归约到两个半精度通道。
class AtomicVectorsDemo final : public Lab
{
public:
    explicit AtomicVectorsDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "136  /  Atomic Vectors", "NV FP16 atomics / occupancy / push constant bank",
              "Add\0Min\0Max\0", 3)
    {
        apiVersion = VK_API_VERSION_1_4;
        deviceExtensions.push_back("VK_NV_shader_atomic_float16_vector");
        deviceExtensions.push_back("VK_NV_compute_occupancy_priority");
        deviceExtensions.push_back("VK_NV_push_constant_bank");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan14Features supportedVulkan14 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_4_FEATURES};
        VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceShaderAtomicFloat16VectorFeaturesNV supportedAtom = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT16_VECTOR_FEATURES_NV};
        VkPhysicalDeviceComputeOccupancyPriorityFeaturesNV supportedOccupancy = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMPUTE_OCCUPANCY_PRIORITY_FEATURES_NV};
        VkPhysicalDevicePushConstantBankFeaturesNV supportedBanks = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PUSH_CONSTANT_BANK_FEATURES_NV};
        supported.pNext = &supportedVulkan14;
        supportedVulkan14.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedAtom;
        supportedAtom.pNext = &supportedOccupancy;
        supportedOccupancy.pNext = &supportedBanks;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan14.maintenance6)
        {
            return "maintenance6";
        }
        if (!supportedVulkan12.shaderFloat16)
        {
            return "shaderFloat16";
        }
        if (!supportedAtom.shaderFloat16VectorAtomics)
        {
            return "shaderFloat16VectorAtomics";
        }
        if (!supportedOccupancy.computeOccupancyPriority)
        {
            return "computeOccupancyPriority";
        }
        if (!supportedBanks.pushConstantBank)
        {
            return "pushConstantBank";
        }

        m_Vulkan14.maintenance6 = VK_TRUE;
        m_Vulkan12.shaderFloat16 = VK_TRUE;
        m_Atom.shaderFloat16VectorAtomics = VK_TRUE;
        m_Occupancy.computeOccupancyPriority = VK_TRUE;
        m_Banks.pushConstantBank = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Atom;
        m_Atom.pNext = &m_Occupancy;
        m_Occupancy.pNext = &m_Banks;
        m_Banks.pNext = &m_Vulkan13;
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

        auto limits = Properties<VkPhysicalDevicePushConstantBankPropertiesNV>(
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PUSH_CONSTANT_BANK_PROPERTIES_NV);
        m_Count = limits.maxComputePushConstantBanks;
        if (!m_Count)
        {
            throw std::runtime_error("No compute constant bank");
        }
        m_Layout = Layout({binding}, sizeof(Push), VK_SHADER_STAGE_COMPUTE_BIT);

        VkComputePipelineCreateInfo computeInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        computeInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        computeInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        computeInfo.stage.module = Module("136_AtomicVectors/Main.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        computeInfo.stage.pName = "main";
        computeInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &computeInfo, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);
        VkComputeOccupancyPriorityParametersNV priority{VK_STRUCTURE_TYPE_COMPUTE_OCCUPANCY_PRIORITY_PARAMETERS_NV};
        priority.occupancyPriority = m_Value;
        priority.occupancyThrottling = 1.f - m_Value;
        MODERN_DEVICE(vkCmdSetComputeOccupancyPriorityNV)(cmd, &priority);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        auto params = Params();
        VkPushConstantBankInfoNV bank{VK_STRUCTURE_TYPE_PUSH_CONSTANT_BANK_INFO_NV};
        bank.bank = 0;
        VkPushConstantsInfo push{VK_STRUCTURE_TYPE_PUSH_CONSTANTS_INFO, &bank};
        push.layout = m_Layout;
        push.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
        push.size = sizeof(params);
        push.pValues = &params;
        MODERN_DEVICE(vkCmdPushConstants2)(cmd, &push);
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
        m_Stats =
            "Bank 0 of " + std::to_string(m_Count) + " / priority " + std::to_string(int(100 * m_Value)) + "%";
    }

private:
    VkPhysicalDeviceShaderAtomicFloat16VectorFeaturesNV m_Atom{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_ATOMIC_FLOAT16_VECTOR_FEATURES_NV};
    VkPhysicalDeviceComputeOccupancyPriorityFeaturesNV m_Occupancy{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COMPUTE_OCCUPANCY_PRIORITY_FEATURES_NV};
    VkPhysicalDevicePushConstantBankFeaturesNV m_Banks{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PUSH_CONSTANT_BANK_FEATURES_NV};
    uint32                          m_Count = 0;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<AtomicVectorsDemo>(cmdLine);
}
