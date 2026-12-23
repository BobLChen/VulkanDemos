#include "../common/modern/Lab.h"

using namespace modern;

// 跟踪压缩块如何按张量布局解码成矩阵，再对照存储前的逐元素运算和 CPU 复算。
class TensorDecodeDemo final : public Lab
{
public:
    explicit TensorDecodeDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "139  /  Tensor Decode", "NV_cooperative_matrix2 / decode vector",
              "Decode pairs\0Row reduction\0Boost diagonal\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_KHR_cooperative_matrix");
        deviceExtensions.push_back("VK_EXT_cooperative_matrix_maintenance1");
        deviceExtensions.push_back("VK_NV_cooperative_matrix2");
        deviceExtensions.push_back("VK_NV_cooperative_matrix_decode_vector");
        physicalDeviceFeatures = &m_DeviceFeatures;
        vulkanProfile = this;
    }

private:
    virtual const char* EnableDeviceFeatures(VkPhysicalDevice physicalDevice,
        PFN_vkGetPhysicalDeviceFeatures2 vkGetPhysicalDeviceFeatures2) override
    {
        VkPhysicalDeviceFeatures2 supported = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2};
        VkPhysicalDeviceVulkan11Features supportedVulkan11 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES};
        VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceVulkan13Features supportedVulkan13 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES};
        VkPhysicalDeviceCooperativeMatrixFeaturesKHR supportedMatrix = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR};
        VkPhysicalDeviceCooperativeMatrixMaintenance1FeaturesEXT supportedMaint = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_MAINTENANCE_1_FEATURES_EXT};
        VkPhysicalDeviceCooperativeMatrix2FeaturesNV supportedSecond = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_2_FEATURES_NV};
        VkPhysicalDeviceCooperativeMatrixDecodeVectorFeaturesNV supportedVector = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_DECODE_VECTOR_FEATURES_NV};
        supported.pNext = &supportedVulkan11;
        supportedVulkan11.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedMatrix;
        supportedMatrix.pNext = &supportedMaint;
        supportedMaint.pNext = &supportedSecond;
        supportedSecond.pNext = &supportedVector;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan11.storageBuffer16BitAccess)
        {
            return "storageBuffer16BitAccess";
        }
        if (!supportedVulkan12.shaderFloat16)
        {
            return "shaderFloat16";
        }
        if (!supportedVulkan12.vulkanMemoryModel)
        {
            return "vulkanMemoryModel";
        }
        if (!supportedVulkan12.bufferDeviceAddress)
        {
            return "bufferDeviceAddress";
        }
        if (!supportedVulkan13.subgroupSizeControl)
        {
            return "subgroupSizeControl";
        }
        if (!supportedMatrix.cooperativeMatrix)
        {
            return "cooperativeMatrix";
        }
        if (!supportedMaint.cooperativeMatrixProperties2)
        {
            return "cooperativeMatrixProperties2";
        }
        if (!supportedSecond.cooperativeMatrixFlexibleDimensions)
        {
            return "cooperativeMatrixFlexibleDimensions";
        }
        if (!supportedSecond.cooperativeMatrixTensorAddressing)
        {
            return "cooperativeMatrixTensorAddressing";
        }
        if (!supportedSecond.cooperativeMatrixBlockLoads)
        {
            return "cooperativeMatrixBlockLoads";
        }
        if (!supportedSecond.cooperativeMatrixReductions)
        {
            return "cooperativeMatrixReductions";
        }
        if (!supportedSecond.cooperativeMatrixPerElementOperations)
        {
            return "cooperativeMatrixPerElementOperations";
        }
        if (!supportedVector.cooperativeMatrixDecodeVector)
        {
            return "cooperativeMatrixDecodeVector";
        }

        m_Vulkan11.storageBuffer16BitAccess = VK_TRUE;
        m_Vulkan12.shaderFloat16 = VK_TRUE;
        m_Vulkan12.vulkanMemoryModel = VK_TRUE;
        m_Vulkan12.bufferDeviceAddress = VK_TRUE;
        m_Vulkan13.subgroupSizeControl = VK_TRUE;
        m_Matrix.cooperativeMatrix = VK_TRUE;
        m_Maint.cooperativeMatrixProperties2 = VK_TRUE;
        m_Second.cooperativeMatrixFlexibleDimensions = VK_TRUE;
        m_Second.cooperativeMatrixTensorAddressing = VK_TRUE;
        m_Second.cooperativeMatrixBlockLoads = VK_TRUE;
        m_Second.cooperativeMatrixReductions = VK_TRUE;
        m_Second.cooperativeMatrixPerElementOperations = VK_TRUE;
        m_Vector.cooperativeMatrixDecodeVector = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Matrix;
        m_Matrix.pNext = &m_Maint;
        m_Maint.pNext = &m_Second;
        m_Second.pNext = &m_Vector;
        m_Vector.pNext = &m_Vulkan13;
        return nullptr;
    }

    struct Matrices
    {
        uint16 a[256], b[256];
        float result[256];
    };

    virtual void Build() override
    {
        VkPhysicalDeviceCooperativeMatrixInfo2EXT request{
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_INFO_2_EXT};
        request.scope = VK_SCOPE_SUBGROUP_KHR;
        request.subgroupSize = 32;
        auto shapes = MODERN_INSTANCE(vkGetPhysicalDeviceCooperativeMatrixProperties2EXT);
        uint32 count = 0;
        MODERN_CHECK(shapes(m_Gpu, &request, &count, nullptr));
        std::vector<VkCooperativeMatrixProperties2EXT> caps(count,
            {VK_STRUCTURE_TYPE_COOPERATIVE_MATRIX_PROPERTIES_2_EXT});
        MODERN_CHECK(shapes(m_Gpu, &request, &count, caps.data()));
        bool found = false;
        for (const auto& shape : caps)
        {
            if (shape.AType == VK_COMPONENT_TYPE_FLOAT16_KHR && shape.BType == VK_COMPONENT_TYPE_FLOAT16_KHR &&
                shape.CType == VK_COMPONENT_TYPE_FLOAT32_KHR && shape.ResultType == VK_COMPONENT_TYPE_FLOAT32_KHR &&
                16 % shape.MGranularity == 0 && 16 % shape.NGranularity == 0 && 16 % shape.KGranularity == 0)
            {
                found = true;
            }
        }
        if (!found)
        {
            throw std::runtime_error("16x16x16 FP16/FP32 matrix operation unavailable");
        }
        auto* buf = NewBuffer(sizeof(Matrices), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        MODERN_CHECK(buf->Map());
        m_Data = static_cast<Matrices*>(buf->mapped);
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr},
            {1, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_COMPUTE_BIT, nullptr}});
        m_Table = Allocate(set, {{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE, 1}, {VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
        WriteBuffer(m_Table, 1, buf);
        WriteImage(m_Table, 0, m_Canvas);
        m_Layout = Layout({set});
        VkPipelineShaderStageRequiredSubgroupSizeCreateInfo group{
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_REQUIRED_SUBGROUP_SIZE_CREATE_INFO};
        group.requiredSubgroupSize = 32;

        VkComputePipelineCreateInfo multiplyInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        multiplyInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        multiplyInfo.stage.pNext = &group;
        multiplyInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        multiplyInfo.stage.module = Module("139_TensorDecode/Multiply.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        multiplyInfo.stage.pName = "main";
        multiplyInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &multiplyInfo, nullptr, &m_Multiply));
        Own(m_Multiply);

        VkComputePipelineCreateInfo heatInfo = {VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO};
        heatInfo.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        heatInfo.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
        heatInfo.stage.module = Module("139_TensorDecode/Heat.comp", VK_SHADER_STAGE_COMPUTE_BIT);
        heatInfo.stage.pName = "main";
        heatInfo.layout = m_Layout;
        MODERN_CHECK(vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &heatInfo, nullptr, &m_Heat));
        Own(m_Heat);
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        // Binary16 encodings of zero and one are exact, as are sums up to 16.
        for (int i = 0; i < 16; ++i)
        {
            for (int j = 0; j < 16; ++j)
            {
                bool active = i == j;
                m_Data->a[i * 16 + j] = active ? 0x3c00 : 0;
                int x = j - 7, y = i - 7;
                const int d = x * x + y * y;
                m_Data->b[i * 16 + j] = (d < 45 && d > 22) || (j >= 6 && j <= 8 && i >= 5 && i <= 9) ? 0x3c00 : 0;
            }
        }
        TransitionCanvas(cmd, VK_IMAGE_LAYOUT_GENERAL);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Multiply);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push multiplyParams = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(multiplyParams), &multiplyParams);
        vkCmdDispatch(cmd, 1, 1, 1);

        Barrier(cmd, VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT, VK_ACCESS_2_SHADER_WRITE_BIT,
            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
            VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_HOST_READ_BIT);

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Heat);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push heatParams = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(heatParams), &heatParams);
        vkCmdDispatch(cmd, (m_Extent.width + 7) / 8, (m_Extent.height + 7) / 8, 1);
    }

    virtual void AfterPresent() override
    {
        m_Matches = 0;
        for (int i = 0; i < 16; ++i)
        {
            for (int j = 0; j < 16; ++j)
            {
                int sum = 0;
                if (m_Mode == 1)
                {
                    for (int k = 0; k < 16; ++k)
                    {
                        sum += (m_Data->b[i * 16 + k] != 0);
                    }
                }
                else
                {
                    sum = (m_Data->b[i * 16 + j] != 0) ? (m_Mode == 2 && i == j ? 2 : 1) : 0;
                }
                if (float(sum) == m_Data->result[i * 16 + j])
                {
                    ++m_Matches;
                }
            }
        }
        m_Stats = std::to_string(m_Matches) + " / 256 entries match CPU";
    }

    virtual bool CheckResult() override
    {
        return m_Matches == 256;
    }

private:
    VkPhysicalDeviceCooperativeMatrixFeaturesKHR m_Matrix{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR};
    VkPhysicalDeviceCooperativeMatrixMaintenance1FeaturesEXT m_Maint{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_MAINTENANCE_1_FEATURES_EXT};
    VkPhysicalDeviceCooperativeMatrix2FeaturesNV m_Second{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_2_FEATURES_NV};
    VkPhysicalDeviceCooperativeMatrixDecodeVectorFeaturesNV m_Vector{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_DECODE_VECTOR_FEATURES_NV};
    Matrices*                       m_Data = nullptr;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Multiply = VK_NULL_HANDLE;
    VkPipeline                      m_Heat = VK_NULL_HANDLE;
    uint32                          m_Matches = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<TensorDecodeDemo>(cmdLine);
}
