#include "../common/modern/Lab.h"

using namespace modern;

class TensorDecode final : public Lab
{
public:
    explicit TensorDecode(const std::vector<std::string>& args)
        : Lab(args, "139  /  Tensor Decode", "NV_cooperative_matrix2 / decode vector",
              "Decode pairs\0Row reduction\0Boost diagonal\0", 3)
    {
        profile.Need(profile.v11.storageBuffer16BitAccess, "storageBuffer16BitAccess");
        profile.Need(profile.v12.shaderFloat16, "shaderFloat16");
        profile.Need(profile.v12.vulkanMemoryModel, "vulkanMemoryModel");
        profile.Need(profile.v12.bufferDeviceAddress, "bufferDeviceAddress");
        profile.Need(profile.v13.subgroupSizeControl, "subgroupSizeControl");
        Extension("VK_KHR_cooperative_matrix");
        profile.Attach(matrix);
        profile.Need(matrix.cooperativeMatrix, "cooperativeMatrix");
        Extension("VK_EXT_cooperative_matrix_maintenance1");
        profile.Attach(maint);
        profile.Need(maint.cooperativeMatrixProperties2, "cooperativeMatrixProperties2");
        Extension("VK_NV_cooperative_matrix2");
        profile.Attach(second);
        profile.Need(second.cooperativeMatrixFlexibleDimensions, "cooperativeMatrixFlexibleDimensions");
        profile.Need(second.cooperativeMatrixTensorAddressing, "cooperativeMatrixTensorAddressing");
        profile.Need(second.cooperativeMatrixBlockLoads, "cooperativeMatrixBlockLoads");
        profile.Need(second.cooperativeMatrixReductions, "cooperativeMatrixReductions");
        profile.Need(second.cooperativeMatrixPerElementOperations, "cooperativeMatrixPerElementOperations");
        Extension("VK_NV_cooperative_matrix_decode_vector");
        profile.Attach(vector);
        profile.Need(vector.cooperativeMatrixDecodeVector, "cooperativeMatrixDecodeVector");
    }

    VkPhysicalDeviceCooperativeMatrixFeaturesKHR matrix{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_FEATURES_KHR};
    VkPhysicalDeviceCooperativeMatrixMaintenance1FeaturesEXT maint{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_MAINTENANCE_1_FEATURES_EXT};
    VkPhysicalDeviceCooperativeMatrix2FeaturesNV second{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_2_FEATURES_NV};
    VkPhysicalDeviceCooperativeMatrixDecodeVectorFeaturesNV vector{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_DECODE_VECTOR_FEATURES_NV};

    struct Matrices { uint16 a[256],b[256]; float result[256]; };
    Matrices* data;
    VkDescriptorSet table;
    VkPipelineLayout layout;
    VkPipeline multiply, heat;
    uint32 matches = 0;
    void Build() override
    {
        VkPhysicalDeviceCooperativeMatrixInfo2EXT request{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_MATRIX_INFO_2_EXT};
        request.scope = VK_SCOPE_SUBGROUP_KHR;
        request.subgroupSize = 32;
        auto shapes = MODERN_INSTANCE(vkGetPhysicalDeviceCooperativeMatrixProperties2EXT);
        uint32 count = 0;
        MODERN_CHECK(shapes(gpu, &request, &count, nullptr));
        std::vector<VkCooperativeMatrixProperties2EXT> caps(count, {VK_STRUCTURE_TYPE_COOPERATIVE_MATRIX_PROPERTIES_2_EXT});
        MODERN_CHECK(shapes(gpu, &request, &count, caps.data()));
        bool found = false;
        for (const auto& shape : caps) {
            if (shape.AType == VK_COMPONENT_TYPE_FLOAT16_KHR && shape.BType == VK_COMPONENT_TYPE_FLOAT16_KHR &&
                shape.CType == VK_COMPONENT_TYPE_FLOAT32_KHR && shape.ResultType == VK_COMPONENT_TYPE_FLOAT32_KHR &&
                16 % shape.MGranularity == 0 && 16 % shape.NGranularity == 0 && 16 % shape.KGranularity == 0) found = true;
        }
        if (!found) throw std::runtime_error("16x16x16 FP16/FP32 matrix operation unavailable");
        auto* buf=NewBuffer(sizeof(Matrices),VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        MODERN_CHECK(buf->Map());
        data=static_cast<Matrices*>(buf->mapped);
        auto set=SetLayout({{0,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr},
                            {1,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr}});
        table=Allocate(set,{{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1},{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1}});
        WriteBuffer(table,1,buf);
        WriteImage(table,0,canvas);
        layout=Layout({set});
        VkPipelineShaderStageRequiredSubgroupSizeCreateInfo group{
            VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_REQUIRED_SUBGROUP_SIZE_CREATE_INFO};
        group.requiredSubgroupSize=32;
        multiply=Compute(layout,"139_TensorDecode/Multiply.comp",nullptr,0,&group);
        heat=Compute(layout,"139_TensorDecode/Heat.comp");
    }

    void Record(VkCommandBuffer cmd) override
    {
        // Binary16 encodings of zero and one are exact, as are sums up to 16.
        for (int i=0; i<16; ++i) for (int j=0; j<16; ++j) {
            bool active = i==j;
            data->a[i*16+j]=active ? 0x3c00 : 0;
            int x=j-7, y=i-7;
            const int d=x*x+y*y;
            data->b[i*16+j]=(d<45 && d>22) || (j>=6 && j<=8 && i>=5 && i<=9) ? 0x3c00 : 0;
        }
        Canvas(cmd,VK_IMAGE_LAYOUT_GENERAL);
        Dispatch(cmd,multiply,layout,table,1,1);
        Barrier(cmd,VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,VK_ACCESS_2_SHADER_WRITE_BIT,
            VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
            VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_HOST_READ_BIT);
        Dispatch(cmd,heat,layout,table);
    }

    void AfterPresent() override
    {
        matches=0;
        for (int i=0; i<16; ++i) for (int j=0; j<16; ++j) {
            int sum=0;
            if (mode==1) {
                for (int k=0;k<16;++k) sum+=(data->b[i*16+k]!=0);
            } else {
                sum=(data->b[i*16+j]!=0) ? (mode==2 && i==j ? 2 : 1) : 0;
            }
            if (float(sum)==data->result[i*16+j]) ++matches;
        }
        stats=std::to_string(matches)+" / 256 entries match CPU";
    }
    bool CheckResult() override { return matches==256; }
};

MODERN_DEMO(TensorDecode)
