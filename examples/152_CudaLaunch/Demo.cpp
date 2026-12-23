#define VK_ENABLE_BETA_EXTENSIONS
#include "../common/modern/Lab.h"
#include <cstring>

using namespace modern;

// 跟踪从 PTX 模块到内核入口的过程。不同启动路径使用相同参数，回读每个线程写入的整数。
class CudaLaunchDemo final : public Lab
{
public:
    explicit CudaLaunchDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "152  /  Cuda Launch", "NV_cuda_kernel_launch / NVX_binary_import",
              "Ramp\0Permutation\0Cache import\0", 3)
    {
        apiVersion = VK_API_VERSION_1_3;
        deviceExtensions.push_back("VK_NVX_binary_import");
        deviceExtensions.push_back("VK_NV_cuda_kernel_launch");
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
        VkPhysicalDeviceVulkan12Features supportedVulkan12 = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES};
        VkPhysicalDeviceCudaKernelLaunchFeaturesNV supportedLaunch = {
            VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUDA_KERNEL_LAUNCH_FEATURES_NV};
        supported.pNext = &supportedVulkan13;
        supportedVulkan13.pNext = &supportedVulkan12;
        supportedVulkan12.pNext = &supportedLaunch;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }
        if (!supportedVulkan12.bufferDeviceAddress)
        {
            return "bufferDeviceAddress";
        }
        if (!supportedLaunch.cudaKernelLaunchFeatures)
        {
            return "cudaKernelLaunchFeatures";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        m_Vulkan12.bufferDeviceAddress = VK_TRUE;
        m_Launch.cudaKernelLaunchFeatures = VK_TRUE;

        m_DeviceFeatures.pNext = &m_Launch;
        m_Launch.pNext = &m_Vulkan13;
        return nullptr;
    }

    virtual void Build() override
    {
        // Exactly one workgroup of 256 threads writes 256 uint32 values.
        static constexpr char ptx[] = R"ptx(
.version 6.0
.target sm_70
.address_size 64
.visible .entry paint(.param .u64 dst, .param .u32 multiplier)
{
    .reg .b32 %r<5>;
    .reg .b64 %p<4>;
    ld.param.u64 %p1, [dst];
    ld.param.u32 %r1, [multiplier];
    mov.u32 %r2, %tid.x;
    mad.lo.u32 %r3, %r2, %r1, 7;
    and.b32 %r4, %r3, 255;
    mul.wide.u32 %p2, %r2, 4;
    add.u64 %p3, %p1, %p2;
    st.global.u32 [%p3], %r4;
    ret;
}
)ptx";
        VkCudaModuleCreateInfoNV create{VK_STRUCTURE_TYPE_CUDA_MODULE_CREATE_INFO_NV};
        create.dataSize = sizeof(ptx);
        create.pData = ptx;
        VkCudaModuleNV module;
        MODERN_CHECK(MODERN_DEVICE(vkCreateCudaModuleNV)(m_Device, &create, nullptr, &module));
        Defer(
            [this, module]()
            {
                MODERN_DEVICE(vkDestroyCudaModuleNV)(m_Device, module, nullptr);
            });
        VkCudaFunctionCreateInfoNV entry{VK_STRUCTURE_TYPE_CUDA_FUNCTION_CREATE_INFO_NV};
        entry.module = module;
        entry.pName = "paint";
        MODERN_CHECK(MODERN_DEVICE(vkCreateCudaFunctionNV)(m_Device, &entry, nullptr, &m_Function));
        Defer(
            [this]()
            {
                MODERN_DEVICE(vkDestroyCudaFunctionNV)(m_Device, m_Function, nullptr);
            });
        auto query = MODERN_DEVICE(vkGetCudaModuleCacheNV);
        MODERN_CHECK(query(m_Device, module, &m_Bytes, nullptr));
        std::vector<uint8> cache(m_Bytes);
        if (m_Bytes)
        {
            MODERN_CHECK(query(m_Device, module, &m_Bytes, cache.data()));
        }
        // Only try NVX binary import for a driver-produced CUDA ELF module.
        if (m_Bytes >= 64 && cache[0] == 127 && cache[1] == 'E' && cache[2] == 'L' && cache[3] == 'F' &&
            cache[18] == 190 && cache[19] == 0)
        {
            VkCuModuleNVX binary;
            VkCuModuleCreateInfoNVX in{VK_STRUCTURE_TYPE_CU_MODULE_CREATE_INFO_NVX};
            in.dataSize = m_Bytes;
            in.pData = cache.data();
            MODERN_CHECK(MODERN_DEVICE(vkCreateCuModuleNVX)(m_Device, &in, nullptr, &binary));
            Defer(
                [this, binary]()
                {
                    MODERN_DEVICE(vkDestroyCuModuleNVX)(m_Device, binary, nullptr);
                });
            VkCuFunctionCreateInfoNVX fn{VK_STRUCTURE_TYPE_CU_FUNCTION_CREATE_INFO_NVX};
            fn.module = binary;
            fn.pName = entry.pName;
            MODERN_CHECK(MODERN_DEVICE(vkCreateCuFunctionNVX)(m_Device, &fn, nullptr, &m_Imported));
            Defer(
                [this]()
                {
                    MODERN_DEVICE(vkDestroyCuFunctionNVX)(m_Device, m_Imported, nullptr);
                });
        }
        m_Output =
            NewBuffer(256 * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT);
        MODERN_CHECK(m_Output->Map());
        auto set = SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT}});
        m_Table = Allocate(set, {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
        WriteBuffer(m_Table, 0, m_Output);
        m_Layout = Layout({set});

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("152_CudaLaunch/Values.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
    }

    uint32 Multiplier() const
    {
        return m_Mode == 0 ? 1 : m_Mode == 1 ? 73 : 19;
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        std::memset(m_Output->mapped, 0xff, 1024);
        VkDeviceAddress dst = Address(m_Output);
        uint32 factor = Multiplier();
        const void* inputs[] = {&dst, &factor};
        if (m_Mode == 2 && m_Imported)
        {
            VkCuLaunchInfoNVX launchInfo{VK_STRUCTURE_TYPE_CU_LAUNCH_INFO_NVX};
            launchInfo.function = m_Imported;
            launchInfo.gridDimX = launchInfo.gridDimY = launchInfo.gridDimZ = 1;
            launchInfo.blockDimX = 256;
            launchInfo.blockDimY = launchInfo.blockDimZ = 1;
            launchInfo.paramCount = 2;
            launchInfo.pParams = inputs;
            MODERN_DEVICE(vkCmdCuLaunchKernelNVX)(cmd, &launchInfo);
        }
        else
        {
            VkCudaLaunchInfoNV info{VK_STRUCTURE_TYPE_CUDA_LAUNCH_INFO_NV};
            info.function = m_Function;
            info.gridDimX = info.gridDimY = info.gridDimZ = 1;
            info.blockDimX = 256;
            info.blockDimY = info.blockDimZ = 1;
            info.paramCount = 2;
            info.pParams = inputs;
            MODERN_DEVICE(vkCmdCudaLaunchKernelNV)(cmd, &info);
        }
        Barrier(cmd, VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT, VK_ACCESS_2_MEMORY_WRITE_BIT,
            VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
            VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_HOST_READ_BIT);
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

        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_Layout, 0, 1, &m_Table, 0, nullptr);
        const Push params = Params();
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(params), &params);
        vkCmdDraw(cmd, 3, 1, 0, 0);

        vkCmdEndRendering(cmd);
    }

    virtual void AfterPresent() override
    {
        for (uint32 i = 0; i < 256; ++i)
        {
            if (static_cast<uint32*>(m_Output->mapped)[i] != ((i * Multiplier() + 7) & 255))
            {
                throw std::runtime_error("PTX output mismatch");
            }
        }
        m_Stats = (m_Mode == 2 ? (m_Imported ? "NVX" : "PTX fallback") : "PTX") + std::string(" / 256 match / ") +
                  std::to_string(m_Bytes) + " B";
    }

private:
    VkPhysicalDeviceCudaKernelLaunchFeaturesNV m_Launch{
        VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_CUDA_KERNEL_LAUNCH_FEATURES_NV};
    VkCudaFunctionNV                m_Function = VK_NULL_HANDLE;
    VkCuFunctionNVX                 m_Imported{};
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    Buffer*                         m_Output = nullptr;
    size_t                          m_Bytes = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<CudaLaunchDemo>(cmdLine);
}
