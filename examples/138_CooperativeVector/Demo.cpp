#include "../common/modern/Lab.h"

using namespace modern;

class CooperativeVector final : public Lab
{
public:
    explicit CooperativeVector(const std::vector<std::string>& args)
        : Lab(args, "138  /  Cooperative Vector", "NV_cooperative_vector / FP16",
              "Identity\0Reverse\0Box filter\0", 3)
    {
        profile.Need(profile.v11.storageBuffer16BitAccess, "storageBuffer16BitAccess");
        profile.Need(profile.v12.shaderFloat16, "shaderFloat16");
        profile.Need(profile.v12.vulkanMemoryModel, "vulkanMemoryModel");
        Extension("VK_NV_cooperative_vector");
        profile.Attach(vectorFeature);
        profile.Need(vectorFeature.cooperativeVector, "cooperativeVector");
    }

    VkPhysicalDeviceCooperativeVectorFeaturesNV vectorFeature{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_COOPERATIVE_VECTOR_FEATURES_NV};

    struct Data { uint16 weights[256]; float bins[16]; };
    Data* data;
    VkPipelineLayout layout;
    VkPipeline calculate,display;
    VkDescriptorSet table;
    Buffer* storage;

    void Build() override
    {
        auto query=MODERN_INSTANCE(vkGetPhysicalDeviceCooperativeVectorPropertiesNV);
        uint32 count=0;
        MODERN_CHECK(query(gpu,&count,nullptr));
        std::vector<VkCooperativeVectorPropertiesNV> types(count,{VK_STRUCTURE_TYPE_COOPERATIVE_VECTOR_PROPERTIES_NV});
        MODERN_CHECK(query(gpu,&count,types.data()));
        bool supported=false;
        for (const auto& type : types) {
            if (type.inputType==VK_COMPONENT_TYPE_FLOAT16_KHR &&
                type.inputInterpretation==VK_COMPONENT_TYPE_FLOAT16_KHR &&
                type.matrixInterpretation==VK_COMPONENT_TYPE_FLOAT16_KHR &&
                type.resultType==VK_COMPONENT_TYPE_FLOAT16_KHR) supported=true;
        }
        if (!supported) throw std::runtime_error("FP16 cooperative vector path unavailable");
        storage=NewBuffer(sizeof(Data),VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        MODERN_CHECK(storage->Map());
        data=static_cast<Data*>(storage->mapped);
        auto set=SetLayout({{0,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1,VK_SHADER_STAGE_COMPUTE_BIT},
                            {1,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_COMPUTE_BIT}});
        table=Allocate(set,{{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1},{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1}});
        WriteImage(table,0,canvas);
        WriteBuffer(table,1,storage);
        layout=Layout({set});
        calculate=Compute(layout,"138_CooperativeVector/Weights.comp");
        display=Compute(layout,"138_CooperativeVector/Main.comp");
    }

    void Record(VkCommandBuffer cmd) override
    {
        for (int i=0;i<16;++i) for (int j=0;j<16;++j) {
            bool active=mode==0 ? i==j : mode==1 ? i+j==15 : std::abs(i-j)<=1;
            data->weights[i*16+j]=active ? 0x3c00 : 0;
        }
        Canvas(cmd,VK_IMAGE_LAYOUT_GENERAL);
        Dispatch(cmd,calculate,layout,table,1,1);
        Barrier(cmd,VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT,VK_ACCESS_2_SHADER_WRITE_BIT,
                VK_PIPELINE_STAGE_2_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_2_HOST_BIT,
                VK_ACCESS_2_SHADER_READ_BIT | VK_ACCESS_2_HOST_READ_BIT);
        Dispatch(cmd,display,layout,table);
    }

    void AfterPresent() override
    {
        int matches=0;
        for (int i=0;i<16;++i) {
            int expected=0;
            for (int j=0;j<16;++j)
                if (data->weights[16*i+j]) expected+=1+(7*j)%16;
            matches+=(data->bins[i]==float(expected));
        }
        if (matches!=16) throw std::runtime_error("Cooperative vector reference mismatch");
        stats="FP16 matrix x vector / 16 of 16 match";
    }
};

MODERN_DEMO(CooperativeVector)
