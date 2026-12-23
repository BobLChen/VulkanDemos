#if defined(_WIN32) && !defined(VK_ENABLE_BETA_EXTENSIONS)
#define VK_ENABLE_BETA_EXTENSIONS
#endif
#include "../common/modern/Lab.h"
#include <cstdlib>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

namespace
{
    struct Entry
    {
        const char *name, *group, *scope, *platform, *commands, *bits, *examples, *dependencies;
        int coreMinor;
    };

    constexpr Entry catalogue[] = {
#include "Registry.inc"
    };
    constexpr int total = int(sizeof(catalogue) / sizeof(Entry));
    constexpr int columns = 17, rows = (total + columns - 1) / columns;

    struct State
    {
        uint32 listed = 0, core = 0, tested = 0, enabled = 0;
        uint64_t mask = 0;
    };
}

using namespace modern;

// 同一个条目分别记录扩展枚举、核心版本及功能位。
// 沿 Probe 和 Read 查看每项数据来自哪次查询。
class FeatureAtlasDemo final : public Lab
{
public:
    explicit FeatureAtlasDemo(const std::vector<std::string>& cmdLine)
        : Lab(cmdLine, "105  /  Feature Atlas", "Vulkan 1.2.176 to 1.4.372",
              "All entries\0Core promotions\0Reported by driver\0Not listed\0", 4)
    {
        apiVersion = VK_API_VERSION_1_3;
        bool use13 = false;
        for (const auto& arg : cmdLine)
        {
            if (arg == "--api13")
            {
                use13 = true;
            }
            if (arg.compare(0, 9, "--vendor=") == 0)
            {
                char* end = nullptr;
                const auto vendor = std::strtoull(arg.c_str() + 9, &end, 0);
                if (!vendor || vendor > UINT32_MAX || *end)
                {
                    m_BadVendor = true;
                }
                else
                {
                    m_PreferredVendor = uint32(vendor);
                }
            }
            if (arg.compare(0, 8, "--entry=") == 0)
            {
                const auto key = arg.substr(8);
                m_Selected = 0;
                for (int i = 0; i < total; ++i)
                {
                    if (key == catalogue[i].name || key == std::to_string(i + 1))
                    {
                        m_Selected = i + 1;
                    }
                }
            }
            m_Report |= arg.find("--frames=") == 0 || arg == "--exercise" || arg == "--verify";
        }
#if !PLATFORM_ANDROID
        if (!use13)
        {
            apiVersion = VK_API_VERSION_1_4;
        }
#else
        (void)use13;
#endif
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
        supported.pNext = &supportedVulkan13;
        vkGetPhysicalDeviceFeatures2(physicalDevice, &supported);

        if (!supportedVulkan13.dynamicRendering)
        {
            return "dynamicRendering";
        }

        m_Vulkan13.dynamicRendering = VK_TRUE;
        return nullptr;
    }

    template<typename T>
    void Read(State& state, VkStructureType type, std::initializer_list<VkBool32 T::*> fields)
    {
        T flags{type};
        VkPhysicalDeviceFeatures2 info{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &flags};
        MODERN_INSTANCE(vkGetPhysicalDeviceFeatures2)(m_Gpu, &info);
        for (auto field : fields)
        {
            if (flags.*field)
            {
                state.mask |= uint64_t(1) << state.tested;
                ++state.enabled;
            }
            ++state.tested;
        }
    }

    void Probe()
    {
        auto instance = vkEnumerateInstanceExtensionProperties;
        auto device = MODERN_INSTANCE(vkEnumerateDeviceExtensionProperties);
        uint32 count = 0;
        MODERN_CHECK(instance(nullptr, &count, nullptr));
        std::vector<VkExtensionProperties> global(count);
        MODERN_CHECK(instance(nullptr, &count, global.data()));
        MODERN_CHECK(device(m_Gpu, nullptr, &count, nullptr));
        std::vector<VkExtensionProperties> local(count);
        MODERN_CHECK(device(m_Gpu, nullptr, &count, local.data()));
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(m_Gpu, &props);
        const auto minor = VK_VERSION_MINOR(std::min(apiVersion, props.apiVersion));
        for (int i = 0; i < total; ++i)
        {
            auto& state = m_States[i];
            const auto& e = catalogue[i];
            const auto& list = e.scope[0] == 'i' ? global : local;
            for (const auto& ext : list)
            {
                if (std::strcmp(e.name, ext.extensionName) == 0)
                {
                    state.listed = ext.specVersion;
                }
            }
            state.core = e.coreMinor && uint32(e.coreMinor) <= minor;
            if (state.listed)
            {
                ++m_Listed;
            }
            if (state.core || state.listed)
            {
                switch (i)
                {
#define ATLAS_QUERY
#include "Registry.inc"
#undef ATLAS_QUERY
                    default:
                        break;
                }
            }
            if (state.tested)
            {
                ++m_Queried;
            }
            if (m_Report)
            {
#if PLATFORM_ANDROID
                android_demo::Log(ANDROID_LOG_INFO, "CAP %d %u %u %u %llu", i + 1, state.listed, state.core,
                    state.tested, static_cast<unsigned long long>(state.mask));
#else
                std::fprintf(stderr, "CAP %d %u %u %u %llu\n", i + 1, state.listed, state.core, state.tested,
                    static_cast<unsigned long long>(state.mask));
#endif
            }
        }
    }

    virtual void Build() override
    {
        if (!m_Selected || m_BadVendor)
        {
            throw std::runtime_error("Invalid --vendor, --entry number or extension");
        }
        Probe();
        m_Cells = NewBuffer(sizeof(uint32) * total * 4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        MODERN_CHECK(m_Cells->Map());
        auto binding =
            SetLayout({{0, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}});
        m_Table = Allocate(binding, {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, 1}});
        WriteBuffer(m_Table, 0, m_Cells);
        m_Layout = Layout({binding});

        GraphicsPipelineState pipelineState;
        pipelineState.stages[0].module = Module("73_DynamicRendering/Screen.vert", VK_SHADER_STAGE_VERTEX_BIT);
        pipelineState.stages[1].module = Module("105_FeatureAtlas/Atlas.frag", VK_SHADER_STAGE_FRAGMENT_BIT);
        pipelineState.pipeline.layout = m_Layout;
        MODERN_CHECK(
            vkCreateGraphicsPipelines(m_Device, m_PipelineCache, 1, &pipelineState.pipeline, nullptr, &m_Pipeline));
        Own(m_Pipeline);
        m_Stats = std::to_string(m_Listed) + " listed / " + std::to_string(m_Queried) + " feature queries";
    }

    bool Included(int i) const
    {
        const State& state = m_States[i];
        if ((m_Mode == 1 && !catalogue[i].coreMinor) || (m_Mode == 2 && !state.listed) ||
            (m_Mode == 3 && state.listed))
        {
            return false;
        }
        if (!*m_Search)
        {
            return true;
        }
        const auto name = catalogue[i].name;
        const auto end = name + std::strlen(name);
        return std::search(name, end, m_Search, m_Search + std::strlen(m_Search),
                   [](unsigned char a, unsigned char b)
                   {
                       return std::tolower(a) == std::tolower(b);
                   }) != end;
    }

    virtual void Options() override
    {
        auto pos = ImGui::GetMousePos();
        auto size = ImGui::GetIO().DisplaySize;
        if (ImGui::IsMouseClicked(0) && !ImGui::GetIO().WantCaptureMouse && size.x > 0 && size.y > 0)
        {
            float x = (pos.x / size.x - .39f) / .58f, y = (pos.y / size.y - .09f) / .82f;
            int cell = int(x * columns) + int(y * rows) * columns;
            if (x >= 0 && x < 1 && y >= 0 && y < 1 && cell < total)
            {
                m_Selected = cell + 1;
            }
        }
        ImGui::PushItemWidth(220);
        if (ImGui::InputText("Search", m_Search, sizeof(m_Search)))
        {
            for (int i = 0; i < total; ++i)
            {
                if (Included(i))
                {
                    m_Selected = i + 1;
                    break;
                }
            }
        }
        ImGui::SliderInt("Entry", &m_Selected, 1, total);
        ImGui::PopItemWidth();
        int delta = ImGui::Button("Previous") ? -1 : 0;
        ImGui::SameLine();
        if (ImGui::Button("Next"))
        {
            delta = 1;
        }
        if (delta)
        {
            for (int n = 1; n <= total; ++n)
            {
                int i = (m_Selected - 1 + n * delta + total) % total;
                if (Included(i))
                {
                    m_Selected = i + 1;
                    break;
                }
            }
        }
        auto& e = catalogue[m_Selected - 1];
        auto& state = m_States[m_Selected - 1];
        ImGui::Separator();
        ImGui::TextColored(ImVec4(.94f, .76f, .4f, 1), "%s", e.name);
        ImGui::Text("%s   rev %u   %s", e.scope, state.listed, e.platform);
        if (e.coreMinor)
        {
            ImGui::Text("Promoted to 1.%d   %s", e.coreMinor, state.core ? "within API" : "above API");
        }
        if (*e.examples)
        {
            ImGui::Text("Example %s", e.examples);
        }
        ImGui::PushTextWrapPos(350);
        if (m_Last != m_Selected)
        {
            m_Last = m_Selected;
            m_Command = 1;
        }
        if (*e.dependencies && ImGui::TreeNode("Registry dependencies"))
        {
            ImGui::TextWrapped("%s", e.dependencies);
            ImGui::TreePop();
        }
        if (*e.commands)
        {
            std::string names(e.commands);
            const int count = 1 + int(std::count(names.begin(), names.end(), ','));
            if (count > 1)
            {
                ImGui::SliderInt("Command", &m_Command, 1, count);
            }
            for (int j = 1; j < m_Command; ++j)
            {
                names.erase(0, names.find(',') + 2);
            }
            ImGui::Text("API  %s", names.substr(0, names.find(',')).c_str());
        }
        if (state.tested)
        {
            ImGui::Text("%u / %u supported bits", state.enabled, state.tested);
            std::string names(e.bits);
            int idx = int(m_Value * (state.tested - 1) + .5f);
            for (int j = 0; j < idx; ++j)
            {
                names.erase(0, names.find(',') + 2);
            }
            ImGui::Text("%s  %s", state.mask & (uint64_t(1) << idx) ? "YES" : "NO",
                names.substr(0, names.find(',')).c_str());
        }
        else if (*e.bits)
        {
            ImGui::TextUnformatted("Feature bits not queried");
        }
        ImGui::PopTextWrapPos();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(.25f, .88f, .77f, 1), "Teal   listed by driver");
        ImGui::TextColored(ImVec4(.6f, .62f, 1.f, 1), "Violet   promoted within API");
        ImGui::TextUnformatted("Grey   not listed / bars   feature bits");
    }

    virtual void Record(VkCommandBuffer cmd) override
    {
        auto* data = static_cast<uint32*>(m_Cells->mapped);
        for (int i = 0; i < total; ++i)
        {
            auto& state = m_States[i];
            *data++ = state.core ? 2 : state.listed ? 1 : 0;
            *data++ = state.tested;
            *data++ = state.enabled;
            *data++ = uint32(Included(i));
        }
        auto p = Params();
        p.data[0] = float(m_Selected - 1);
        p.data[1] = total;
        p.data[2] = columns;
        p.data[3] = rows;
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
        vkCmdPushConstants(cmd, m_Layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDraw(cmd, 3, 1, 0, 0);
        vkCmdEndRendering(cmd);
    }

    virtual bool CheckResult() override
    {
        return m_Listed > 0 && m_Queried > 0;
    }

private:
    State                           m_States[total] = {};
    VkDescriptorSet                 m_Table = VK_NULL_HANDLE;
    VkPipelineLayout                m_Layout = VK_NULL_HANDLE;
    VkPipeline                      m_Pipeline = VK_NULL_HANDLE;
    Buffer*                         m_Cells = nullptr;
    bool                            m_Report = false;
    bool                            m_BadVendor = false;
    char                            m_Search[60] = {};
    int                             m_Selected = 1;
    int                             m_Last = 0;
    int                             m_Command = 1;
    int                             m_Listed = 0;
    int                             m_Queried = 0;
};

std::shared_ptr<AppModuleBase> CreateAppMode(const std::vector<std::string>& cmdLine)
{
    return std::make_shared<FeatureAtlasDemo>(cmdLine);
}
