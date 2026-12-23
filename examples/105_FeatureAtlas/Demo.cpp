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
    constexpr int total = int(sizeof(catalogue)/sizeof(Entry));
    constexpr int columns = 17, rows = (total+columns-1)/columns;
    struct State
    {
        uint32 listed = 0, core = 0, tested = 0, enabled = 0;
        uint64_t mask = 0;
    };
}

using namespace modern;

class FeatureAtlas final : public Lab
{
public:
    explicit FeatureAtlas(const std::vector<std::string>& args)
        : Lab(args, "105  /  Feature Atlas", "Vulkan 1.2.176 to 1.4.372",
              "All entries\0Core promotions\0Reported by driver\0Not listed\0", 4)
    {
        bool use13 = false;
        for (const auto& arg : args) {
            if (arg == "--api13") use13 = true;
            if (arg.compare(0, 9, "--vendor=") == 0) {
                char* end = nullptr;
                const auto vendor = std::strtoull(arg.c_str()+9, &end, 0);
                if (!vendor || vendor > UINT32_MAX || *end) badVendor = true;
                else profile.preferredVendor = uint32(vendor);
            }
            if (arg.compare(0, 8, "--entry=") == 0) {
                const auto key = arg.substr(8);
                selected = 0;
                for (int i = 0; i < total; ++i)
                    if (key == catalogue[i].name || key == std::to_string(i+1)) selected = i+1;
            }
            report |= arg.find("--frames=") == 0 || arg == "--exercise" || arg == "--verify";
        }
#if !PLATFORM_ANDROID
        if (!use13) profile.Core14();
#else
        (void)use13;
#endif
    }
    State states[total] = {};
    VkDescriptorSet table;
    VkPipelineLayout layout;
    VkPipeline pipeline;
    Buffer* cells;
    bool report = false, badVendor = false;
    char search[60] = {};
    int selected = 1, last = 0, command = 1;
    int listed = 0, queried = 0;

    template<typename T>
    void Read(State& state, VkStructureType type, std::initializer_list<VkBool32 T::*> fields)
    {
        T flags{type};
        VkPhysicalDeviceFeatures2 info{VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &flags};
        MODERN_INSTANCE(vkGetPhysicalDeviceFeatures2)(gpu, &info);
        for (auto field : fields) {
            if (flags.*field) {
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
        MODERN_CHECK(device(gpu, nullptr, &count, nullptr));
        std::vector<VkExtensionProperties> local(count);
        MODERN_CHECK(device(gpu, nullptr, &count, local.data()));
        VkPhysicalDeviceProperties props;
        vkGetPhysicalDeviceProperties(gpu, &props);
        const auto minor = VK_VERSION_MINOR(std::min(profile.apiVersion, props.apiVersion));
        for (int i = 0; i < total; ++i) {
            auto& state = states[i];
            const auto& e = catalogue[i];
            const auto& list = e.scope[0]=='i' ? global : local;
            for (const auto& ext : list) if (std::strcmp(e.name, ext.extensionName)==0) state.listed = ext.specVersion;
            state.core = e.coreMinor && uint32(e.coreMinor)<=minor;
            if (state.listed) ++listed;
            if (state.core || state.listed) {
                switch (i) {
#define ATLAS_QUERY
#include "Registry.inc"
#undef ATLAS_QUERY
                    default: break;
                }
            }
            if (state.tested) ++queried;
            if (report) {
#if PLATFORM_ANDROID
                android_demo::Log(ANDROID_LOG_INFO, "CAP %d %u %u %u %llu", i+1, state.listed, state.core,
                                  state.tested, static_cast<unsigned long long>(state.mask));
#else
                std::fprintf(stderr, "CAP %d %u %u %u %llu\n", i+1, state.listed, state.core,
                             state.tested, static_cast<unsigned long long>(state.mask));
#endif
            }
        }
    }

    void Build() override
    {
        if (!selected || badVendor) throw std::runtime_error("Invalid --vendor, --entry number or extension");
        Probe();
        cells = NewBuffer(sizeof(uint32)*total*4, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT);
        MODERN_CHECK(cells->Map());
        auto binding = SetLayout({{0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_FRAGMENT_BIT,nullptr}});
        table = Allocate(binding, {{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1}});
        WriteBuffer(table, 0, cells);
        layout = Layout({binding});
        pipeline = Graphics(layout, "73_DynamicRendering/Screen.vert", "105_FeatureAtlas/Atlas.frag");
        stats = std::to_string(listed) + " listed / " + std::to_string(queried) + " feature queries";
    }

    bool Included(int i) const
    {
        const State& state = states[i];
        if ((mode == 1 && !catalogue[i].coreMinor) || (mode == 2 && !state.listed) ||
            (mode == 3 && state.listed)) return false;
        if (!*search) return true;
        const auto name = catalogue[i].name;
        const auto end = name + std::strlen(name);
        return std::search(name,end,search,search+std::strlen(search),
            [](unsigned char a,unsigned char b) { return std::tolower(a)==std::tolower(b); }) != end;
    }

    void Options() override
    {
        auto pos = ImGui::GetMousePos();
        auto size = ImGui::GetIO().DisplaySize;
        if (ImGui::IsMouseClicked(0) && !ImGui::GetIO().WantCaptureMouse && size.x>0 && size.y>0) {
            float x = (pos.x/size.x-.39f)/.58f, y = (pos.y/size.y-.09f)/.82f;
            int cell = int(x*columns) + int(y*rows)*columns;
            if (x>=0 && x<1 && y>=0 && y<1 && cell<total) selected = cell+1;
        }
        ImGui::PushItemWidth(220);
        if (ImGui::InputText("Search", search, sizeof(search))) {
            for (int i = 0; i < total; ++i) if (Included(i)) { selected = i+1; break; }
        }
        ImGui::SliderInt("Entry", &selected, 1, total);
        ImGui::PopItemWidth();
        int delta = ImGui::Button("Previous") ? -1 : 0;
        ImGui::SameLine();
        if (ImGui::Button("Next")) delta = 1;
        if (delta) for (int n = 1; n <= total; ++n) {
            int i = (selected-1+n*delta+total)%total;
            if (Included(i)) { selected=i+1; break; }
        }
        auto& e = catalogue[selected-1];
        auto& state = states[selected-1];
        ImGui::Separator();
        ImGui::TextColored(ImVec4(.94f,.76f,.4f,1), "%s", e.name);
        ImGui::Text("%s   rev %u   %s", e.scope, state.listed, e.platform);
        if (e.coreMinor) ImGui::Text("Promoted to 1.%d   %s", e.coreMinor, state.core ? "within API" : "above API");
        if (*e.examples) ImGui::Text("Example %s", e.examples);
        ImGui::PushTextWrapPos(350);
        if (last != selected) { last = selected; command = 1; }
        if (*e.dependencies && ImGui::TreeNode("Registry dependencies")) {
            ImGui::TextWrapped("%s", e.dependencies);
            ImGui::TreePop();
        }
        if (*e.commands) {
            std::string names(e.commands);
            const int count = 1 + int(std::count(names.begin(), names.end(), ','));
            if (count > 1) ImGui::SliderInt("Command", &command, 1, count);
            for (int j = 1; j < command; ++j) names.erase(0, names.find(',') + 2);
            ImGui::Text("API  %s", names.substr(0, names.find(',')).c_str());
        }
        if (state.tested) {
            ImGui::Text("%u / %u supported bits", state.enabled, state.tested);
            std::string names(e.bits);
            int idx = int(value * (state.tested-1) + .5f);
            for (int j=0; j<idx; ++j) names.erase(0, names.find(',')+2);
            ImGui::Text("%s  %s", state.mask & (uint64_t(1)<<idx) ? "YES" : "NO", names.substr(0,names.find(',')).c_str());
        } else if (*e.bits) ImGui::TextUnformatted("Feature bits not queried");
        ImGui::PopTextWrapPos();
        ImGui::Separator();
        ImGui::TextColored(ImVec4(.25f,.88f,.77f,1), "Teal   listed by driver");
        ImGui::TextColored(ImVec4(.6f,.62f,1.f,1), "Violet   promoted within API");
        ImGui::TextUnformatted("Grey   not listed / bars   feature bits");
    }

    void Record(VkCommandBuffer cmd) override
    {
        auto* data = static_cast<uint32*>(cells->mapped);
        for (int i = 0; i < total; ++i) {
            auto& state = states[i];
            *data++ = state.core ? 2 : state.listed ? 1 : 0;
            *data++ = state.tested;
            *data++ = state.enabled;
            *data++ = uint32(Included(i));
        }
        auto p = Params();
        p.data[0] = float(selected-1);
        p.data[1] = total;
        p.data[2] = columns;
        p.data[3] = rows;
        Begin(cmd);
        vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &table, 0, nullptr);
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_ALL, 0, sizeof(p), &p);
        vkCmdDraw(cmd, 3, 1, 0, 0);
        End(cmd);
    }

    bool CheckResult() override { return listed>0 && queried>0; }
};

MODERN_DEMO(FeatureAtlas)
