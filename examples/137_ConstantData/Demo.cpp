#include "../common/modern/Lab.h"

using namespace modern;

class ConstantData final : public Lab
{
public:
    explicit ConstantData(const std::vector<std::string>& args)
        : Lab(args, "137  /  Constant Data", "ConstantDataKHR / RawAccessChainNV / forward references",
              "Stripes\0Tiles\0Waves\0", 3)
    {
        Extension("VK_KHR_shader_constant_data");
        profile.Attach(constants);
        profile.Need(constants.shaderConstantData, "shaderConstantData");
        Extension("VK_KHR_shader_relaxed_extended_instruction");
        profile.Attach(refs);
        profile.Need(refs.shaderRelaxedExtendedInstruction, "shaderRelaxedExtendedInstruction");
        Extension("VK_NV_raw_access_chains");
        profile.Attach(raw);
        profile.Need(raw.shaderRawAccessChains, "shaderRawAccessChains");
    }

    VkPhysicalDeviceShaderConstantDataFeaturesKHR constants{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_CONSTANT_DATA_FEATURES_KHR};
    VkPhysicalDeviceShaderRelaxedExtendedInstructionFeaturesKHR refs{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_RELAXED_EXTENDED_INSTRUCTION_FEATURES_KHR};
    VkPhysicalDeviceRawAccessChainsFeaturesNV raw{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_RAW_ACCESS_CHAINS_FEATURES_NV};

    struct Data { uint32 colors[8]; };
    Data* data;
    VkPipelineLayout layout;
    VkPipeline calculate,display;
    VkDescriptorSet table;
    Buffer* storage;

    void Build() override
    {

        storage=NewBuffer(sizeof(Data),VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        MODERN_CHECK(storage->Map());
        data=static_cast<Data*>(storage->mapped);
        auto set=SetLayout({{0,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1,VK_SHADER_STAGE_COMPUTE_BIT},
                            {1,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT}});
        table=Allocate(set,{{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1},{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1}});
        WriteImage(table,0,canvas);
        WriteBuffer(table,1,storage);
        layout=Layout({set});
        calculate=Compute(layout,"137_ConstantData/Palette.comp");
        display=Compute(layout,"137_ConstantData/Main.comp");
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd,VK_IMAGE_LAYOUT_GENERAL);
        Dispatch(cmd,calculate,layout,table,1,1);
        Barrier(cmd,VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,VK_ACCESS_2_SHADER_WRITE_BIT,
                VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
                VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_HOST_READ_BIT);
        Dispatch(cmd,display,layout,table);
    }

    bool CheckResult() override
    {
        const uint32 expected[]={0x163252,0x225479,0x1898a7,0x4bd6bc,0xf2df89,0xfc9a54,0xdc4774,0x7347ad};
        for (int i=0;i<8;++i) if (data->colors[i]!=expected[i]) return false;
        return true;
    }
};

MODERN_DEMO(ConstantData)
