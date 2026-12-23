#include "../common/modern/Lab.h"

using namespace modern;

class MutableDescriptors final : public Lab
{
public:
    explicit MutableDescriptors(const std::vector<std::string>& args)
        : Lab(args, "122  /  Mutable Descriptors", "Mutable descriptor type / 64-bit indexing",
              "UBO\0SSBO\0Remap\0", 3)
    {
        profile.Need(profile.v12.runtimeDescriptorArray,"runtimeDescriptorArray");
        profile.Need(profile.root.features.shaderInt64, "shaderInt64");
        Extension("VK_EXT_mutable_descriptor_type");
        profile.Attach(mut);
        profile.Need(mut.mutableDescriptorType, "mutableDescriptorType");
        Extension("VK_EXT_shader_64bit_indexing");
        profile.Attach(wide);
        profile.Need(wide.shader64BitIndexing, "shader64BitIndexing");
        Extension("VK_EXT_shader_uniform_buffer_unsized_array");
        profile.Attach(arr);
        profile.Need(arr.shaderUniformBufferUnsizedArray, "shaderUniformBufferUnsizedArray");
        Extension("VK_NV_descriptor_pool_overallocation");
        profile.Attach(over);
        profile.Need(over.descriptorPoolOverallocation, "descriptorPoolOverallocation");
    }

    VkPhysicalDeviceMutableDescriptorTypeFeaturesEXT mut{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_MUTABLE_DESCRIPTOR_TYPE_FEATURES_EXT};
    VkPhysicalDeviceShader64BitIndexingFeaturesEXT wide{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_64_BIT_INDEXING_FEATURES_EXT};
    VkPhysicalDeviceShaderUniformBufferUnsizedArrayFeaturesEXT arr{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SHADER_UNIFORM_BUFFER_UNSIZED_ARRAY_FEATURES_EXT};
    VkPhysicalDeviceDescriptorPoolOverallocationFeaturesNV over{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_DESCRIPTOR_POOL_OVERALLOCATION_FEATURES_NV};

    VkDescriptorSet sets[2];
    VkPipelineLayout layout;
    VkPipeline uniform, storage;
    Buffer* colors[2];
    bool extra = true;

    void Build() override
    {
        const VkDescriptorType types[] = {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER};
        const VkMutableDescriptorTypeListEXT choices[2] = {{0,nullptr},{2,types}};
        VkMutableDescriptorTypeCreateInfoEXT mutableTypes{VK_STRUCTURE_TYPE_MUTABLE_DESCRIPTOR_TYPE_CREATE_INFO_EXT};
        mutableTypes.mutableDescriptorTypeListCount = 2;
        mutableTypes.pMutableDescriptorTypeLists = choices;
        VkDescriptorSetLayout binding = SetLayout({
            {0,VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr},
            {1,VK_DESCRIPTOR_TYPE_MUTABLE_EXT,1,VK_SHADER_STAGE_COMPUTE_BIT,nullptr}},0,&mutableTypes);
        const VkDescriptorPoolSize sizes[]={{VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,2},{VK_DESCRIPTOR_TYPE_MUTABLE_EXT,2}};
        VkDescriptorPoolCreateInfo poolInfo{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,&mutableTypes};
        poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_ALLOW_OVERALLOCATION_SETS_BIT_NV;
        poolInfo.maxSets = 1;
        poolInfo.poolSizeCount = 2;
        poolInfo.pPoolSizes = sizes;
        VkDescriptorPool pool;
        MODERN_CHECK(vkCreateDescriptorPool(m_Device,&poolInfo,nullptr,&pool));
        Defer([this,pool]() { vkDestroyDescriptorPool(m_Device,pool,nullptr); });
        VkDescriptorSetAllocateInfo allocate{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        allocate.descriptorPool = pool;
        allocate.descriptorSetCount = 1;
        allocate.pSetLayouts = &binding;
        for (int j=0;j<2;++j) {
            auto status=vkAllocateDescriptorSets(m_Device,&allocate,&sets[j]);
            if (j && status==VK_ERROR_OUT_OF_POOL_MEMORY) {
                extra=false;
                VkDescriptorPool fallback;
                MODERN_CHECK(vkCreateDescriptorPool(m_Device,&poolInfo,nullptr,&fallback));
                Defer([this,fallback]() { vkDestroyDescriptorPool(m_Device,fallback,nullptr); });
                allocate.descriptorPool=fallback;
                status=vkAllocateDescriptorSets(m_Device,&allocate,&sets[j]);
            }
            MODERN_CHECK(status);
            float values[64][4] = {};
            for (int i=0;i<64;++i) {
                const float t = float(i)/63.f;
                values[i][0] = j ? .11f : .3f+.68f*t;
                values[i][1] = .25f+.65f*t;
                values[i][2] = j ? 1.f-.53f*t : .33f;
                values[i][3] = 1.f;
            }
            colors[j] = NewBuffer(sizeof(values),VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT |
                                  VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,values);
            WriteImage(sets[j],0,canvas);
            WriteBuffer(sets[j],1,colors[j],types[j]);
        }
        layout=Layout({binding});
        uniform=Compute(layout,"122_MutableDescriptors/Uniform.comp");
        storage=Compute(layout,"122_MutableDescriptors/Storage.comp");
    }

    void Record(VkCommandBuffer cmd) override
    {
        Canvas(cmd,VK_IMAGE_LAYOUT_GENERAL);
        if (mode != 1)
            WriteBuffer(sets[0],1,colors[0],mode == 0 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER);
        Dispatch(cmd,mode==0?uniform:storage,layout,sets[mode==1]);
        stats = mode == 0 ? "Set 0 / uniform" : mode == 1 ? "Set 1 / storage" : "Set 0 / storage";
        stats += extra ? " / extra set" : " / second pool";
    }
};

MODERN_DEMO(MutableDescriptors)
