#include "RayFeatures.h"
#include "RayScene.h"
#include "../../../../../examples/common/ClassicPanel.h"

namespace android_demo
{
    using namespace vk_demo;

    class RayQueryDemo final : public DemoBase
    {
        struct Parameters
        {
            Matrix4x4 viewToWorld;
            Vector4 lens;
            int sample, samples = 1, bounces = 3, seed = 1;
            int history = 0;
        } params;
        static_assert(offsetof(Parameters, history) == 96 && sizeof(Parameters) <= 128, "Match query.comp");

        RayFeatures features;
        RayScene scene;
        DVKCamera camera;
        ImageGUIContext gui;
        RayScene::Texture target;
        std::unique_ptr<DVKShader> shader;
        std::unique_ptr<DVKMaterial> display;
        VkDescriptorSetLayout setLayout = VK_NULL_HANDLE;
        VkDescriptorPool pool = VK_NULL_HANDLE;
        VkDescriptorSet descriptors = VK_NULL_HANDLE;
        VkPipelineLayout layout = VK_NULL_HANDLE;
        VkPipeline pipeline = VK_NULL_HANDLE;

    public:
        RayQueryDemo(int number, const std::vector<std::string>& args)
            : DemoBase(1400, 720, "KHR Ray Query", args)
        {
            params.sample = number;
            // These three scenes have no temporal accumulation. Average four paths per pixel.
            if (number >= 64 && number <= 66) params.samples = 4;
            deviceExtensions.assign(std::begin(RayExtensions), std::end(RayExtensions));
            physicalDeviceFeatures = &features.core;
        }

        bool Init() override
        {
            Setup();
            Prepare();
            gui.Init("assets/fonts/Ubuntu-Regular.ttf");
            classic::Theme();
            std::unique_ptr<DVKCommandBuffer> upload(DVKCommandBuffer::Create(m_VulkanDevice, m_CommandPool));
            if (!scene.Load(*upload, params.sample)) {
                MLOGE("Failed to build the ray query scene");
                upload.reset();
                Exist();
                return false;
            }
            int width = params.sample <= 63 ? 800 : 512;
            int height = std::max(1, (width * m_FrameHeight + m_FrameWidth / 2) / m_FrameWidth);
            target.reset(DVKTexture::Create2D(m_VulkanDevice, upload.get(), VK_FORMAT_R32G32B32A32_SFLOAT,
                VK_IMAGE_ASPECT_COLOR_BIT, width, height, VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
                VK_SAMPLE_COUNT_1_BIT, ImageLayoutBarrier::ComputeGeneralRW));
            upload.reset();
            if (!CreatePipeline()) {
                MLOGE("Failed to create the ray query pipeline");
                Exist();
                return false;
            }
            shader.reset(DVKShader::Create(m_VulkanDevice, true,
                "assets/shaders/44_ComputeRaytracing/Texture.vert.spv",
                "assets/shaders/44_ComputeRaytracing/Texture.frag.spv"));
            display.reset(DVKMaterial::Create(m_VulkanDevice, m_RenderPass, m_PipelineCache, shader.get()));
            display->pipelineInfo.rasterizationState.cullMode = VK_CULL_MODE_NONE;
            display->PreparePipeline();
            display->SetTexture("diffuseMap", target.get());

            if (params.sample == 62) {
                camera.SetPosition(0, 0, -5);
            } else if (params.sample == 67) {
                camera.SetPosition(-0.4f, 0.11f, 0.0f);
                camera.LookAt(0.2f, 0.095f, 0.0f);
                camera.speed = 0.01f;
            } else {
                camera.SetPosition(2.978302f, 42.55526f, 53.142414f);
                camera.SetRotation(-146.0f, -1.5f, 180.0f);
            }
            camera.Perspective(PI / 4, float(width), float(height), 0.001f, 1000.0f);
            const float halfFov = MMath::Tan(camera.GetFov() / 2);
            params.lens = Vector4(halfFov * width / height, halfFov, params.sample == 67 ? 0.0001f : 0.002f, 1000);
            params.viewToWorld = camera.GetView().Inverse();
            return true;
        }

        void Exist() override
        {
            vkDestroyPipeline(m_Device, pipeline, nullptr);
            vkDestroyPipelineLayout(m_Device, layout, nullptr);
            vkDestroyDescriptorPool(m_Device, pool, nullptr);
            vkDestroyDescriptorSetLayout(m_Device, setLayout, nullptr);
            display.reset();
            shader.reset();
            target.reset();
            scene.Release();
            gui.Destroy();
            Release();
        }

        void Loop(float time, float delta) override
        {
            int32 index;
            if (!AcquireBackbufferIndex(index)) return;
            Update(time, delta);
            Record(index);
            Present(index);
            if (params.sample >= 67 && params.history < 4096) ++params.history;
        }

    private:
        bool CreatePipeline()
        {
            constexpr uint32 maps = RayScene::MaxTextures;
            const VkDescriptorType types[] = {
                VK_DESCRIPTOR_TYPE_ACCELERATION_STRUCTURE_KHR, VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,
                VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,
                VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER
            };
            VkDescriptorSetLayoutBinding bindings[6] = {};
            VkWriteDescriptorSet writes[6] = {};
            for (uint32 i = 0; i < 6; ++i) {
                bindings[i] = { i, types[i], i == 5 ? maps : 1u, VK_SHADER_STAGE_COMPUTE_BIT, nullptr };
                writes[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
                writes[i].dstBinding = i;
                writes[i].descriptorType = types[i];
                writes[i].descriptorCount = bindings[i].descriptorCount;
            }
            VkDescriptorSetLayoutCreateInfo setInfo = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
            setInfo.bindingCount = 6;
            setInfo.pBindings = bindings;
            if (vkCreateDescriptorSetLayout(m_Device, &setInfo, nullptr, &setLayout) != VK_SUCCESS) return false;
            VkDescriptorPoolSize sizes[] = { {types[0], 1}, {types[1], 1}, {types[2], 3}, {types[5], maps} };
            VkDescriptorPoolCreateInfo poolInfo = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
            poolInfo.maxSets = 1;
            poolInfo.poolSizeCount = 4;
            poolInfo.pPoolSizes = sizes;
            if (vkCreateDescriptorPool(m_Device, &poolInfo, nullptr, &pool) != VK_SUCCESS) return false;
            VkDescriptorSetAllocateInfo allocate = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
            allocate.descriptorPool = pool;
            allocate.descriptorSetCount = 1;
            allocate.pSetLayouts = &setLayout;
            if (vkAllocateDescriptorSets(m_Device, &allocate, &descriptors) != VK_SUCCESS) return false;

            VkWriteDescriptorSetAccelerationStructureKHR as = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET_ACCELERATION_STRUCTURE_KHR };
            as.accelerationStructureCount = 1;
            as.pAccelerationStructures = &scene.top.handle;
            VkDescriptorImageInfo images[maps];
            for (uint32 i = 0; i < maps; ++i) {
                images[i] = i < scene.textures.size() ? scene.textures[i]->descriptorInfo : DVKDefaultRes::texture2D->descriptorInfo;
            }
            for (auto& write : writes) write.dstSet = descriptors;
            writes[0].pNext = &as;
            writes[1].pImageInfo = &target->descriptorInfo;
            writes[2].pBufferInfo = &scene.vertices->descriptor;
            writes[3].pBufferInfo = &scene.indices->descriptor;
            writes[4].pBufferInfo = &scene.materials->descriptor;
            writes[5].pImageInfo = images;
            vkUpdateDescriptorSets(m_Device, 6, writes, 0, nullptr);

            VkPushConstantRange range = {VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(Parameters)};
            VkPipelineLayoutCreateInfo pipelineLayout = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
            pipelineLayout.setLayoutCount = 1;
            pipelineLayout.pSetLayouts = &setLayout;
            pipelineLayout.pushConstantRangeCount = 1;
            pipelineLayout.pPushConstantRanges = &range;
            if (vkCreatePipelineLayout(m_Device, &pipelineLayout, nullptr, &layout) != VK_SUCCESS) return false;
            std::unique_ptr<DVKShaderModule> module(DVKShaderModule::Create(
                m_VulkanDevice, "shaders/rayquery/query.comp.spv", VK_SHADER_STAGE_COMPUTE_BIT));
            if (!module) return false;
            VkComputePipelineCreateInfo compute = { VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO };
            compute.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
            compute.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
            compute.stage.module = module->handle;
            compute.stage.pName = "main";
            compute.layout = layout;
            return vkCreateComputePipelines(m_Device, m_PipelineCache, 1, &compute, nullptr, &pipeline) == VK_SUCCESS;
        }

        void Update(float time, float delta)
        {
            const Parameters old = params;
            gui.StartFrame(delta);
            classic::Begin("KHR   /   Ray query");
            ImGui::Text("Example %d", params.sample);
            if (params.sample >= 64 && params.sample <= 67) {
                ImGui::SliderInt("NumberOfSamples", &params.samples, 1, 4);
                ExerciseOption("NumberOfSamples", params.samples, 3, 1);
            }
            if (params.sample >= 64) {
                const char* label = params.sample == 68 ? "MaxBounces" : "NumberOfBounces";
                ImGui::SliderInt(label, &params.bounces, 1, 8);
                ExerciseOption(label, params.bounces, 3, 1);
            }
            if (params.sample >= 64 && params.sample <= 66) ImGui::SliderInt("Seed", &params.seed, 1, 65535);
            if (params.sample >= 67) ImGui::Text("Accumulated frames: %d", params.history);
            classic::Stats();
            ImGui::End();
            const bool hovered = ImGui::IsAnyWindowHovered() || ImGui::IsAnyItemActive();
            gui.EndFrame();
            gui.Update();
            if (!hovered) camera.Update(time, delta);
            params.viewToWorld = camera.GetView().Inverse();
            if (old.bounces != params.bounces || old.samples != params.samples || old.seed != params.seed ||
                std::memcmp(&old.viewToWorld, &params.viewToWorld, sizeof(Matrix4x4)) != 0) {
                params.history = 0;
            }
        }

        void Record(int32 index)
        {
            VkCommandBuffer cmd = m_CommandBuffers[index];
            VkCommandBufferBeginInfo begin = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
            VERIFYVULKANRESULT(vkBeginCommandBuffer(cmd, &begin));
            // The history image is shared across frames on the same queue, always in GENERAL.
            VkMemoryBarrier barrier = { VK_STRUCTURE_TYPE_MEMORY_BARRIER };
            barrier.srcAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
            barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;
            vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 1, &barrier, 0, nullptr, 0, nullptr);
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, pipeline);
            vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, layout, 0, 1, &descriptors, 0, nullptr);
            vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(params), &params);
            vkCmdDispatch(cmd, (target->width + 7) / 8, (target->height + 7) / 8, 1);
            barrier.srcAccessMask = VK_ACCESS_SHADER_WRITE_BIT;
            barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
            vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                0, 1, &barrier, 0, nullptr, 0, nullptr);

            VkClearValue clear[2] = {};
            clear[1].depthStencil = {1.0f, 0};
            VkRenderPassBeginInfo pass = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO };
            pass.renderPass = m_RenderPass;
            pass.framebuffer = m_FrameBuffers[index];
            pass.renderArea.extent = { uint32(m_FrameWidth), uint32(m_FrameHeight) };
            pass.clearValueCount = 2;
            pass.pClearValues = clear;
            vkCmdBeginRenderPass(cmd, &pass, VK_SUBPASS_CONTENTS_INLINE);
            VkViewport viewport = {0, float(m_FrameHeight), float(m_FrameWidth), -float(m_FrameHeight), 0, 1};
            vkCmdSetViewport(cmd, 0, 1, &viewport);
            vkCmdSetScissor(cmd, 0, 1, &pass.renderArea);
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, display->GetPipeline());
            display->BeginFrame();
            display->BindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, 0);
            DVKDefaultRes::fullQuad->meshes[0]->BindDrawCmd(cmd);
            display->EndFrame();
            gui.BindDrawCmd(cmd, m_RenderPass);
            vkCmdEndRenderPass(cmd);
            VERIFYVULKANRESULT(vkEndCommandBuffer(cmd));
        }
    };
}

#define QUERY_DEMO(id) \
    std::shared_ptr<AppModuleBase> CreateDemo##id(const std::vector<std::string>& args) \
    { \
        return std::make_shared<android_demo::RayQueryDemo>(id, args); \
    }

QUERY_DEMO(62)
QUERY_DEMO(63)
QUERY_DEMO(64)
QUERY_DEMO(65)
QUERY_DEMO(66)
QUERY_DEMO(67)
QUERY_DEMO(68)
#undef QUERY_DEMO
