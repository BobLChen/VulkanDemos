#pragma once

#include "Demo/ImageGUIContext.h"

// The classic examples share a compact panel. Keep widget IDs and input handling
// in the individual examples, including their automated control sweeps.
namespace classic
{
    inline void Theme()
    {
        ImGui::StyleColorsDark();
        auto& style = ImGui::GetStyle();
        style.WindowRounding = 10.0f;
        style.WindowPadding = ImVec2(15, 12);
        style.ItemSpacing = ImVec2(9, 8);
        style.FrameRounding = 5.0f;
        style.GrabRounding = 4.0f;
        style.PopupRounding = 6.0f;
        style.WindowTitleAlign = ImVec2(0.04f, 0.5f);
#if !PLATFORM_ANDROID
        style.FramePadding = ImVec2(7, 4);
#endif
        auto* c = style.Colors;
        c[ImGuiCol_WindowBg] = ImVec4(0.026f, 0.057f, 0.104f, 0.94f);
        c[ImGuiCol_PopupBg] = ImVec4(0.047f, 0.091f, 0.154f, 0.99f);
        c[ImGuiCol_TitleBg] = c[ImGuiCol_TitleBgActive] = ImVec4(0.074f, 0.171f, 0.254f, 1);
        c[ImGuiCol_Border] = ImVec4(0.43f, 0.77f, 0.90f, 0.29f);
        c[ImGuiCol_Text] = ImVec4(0.88f, 0.94f, 1.0f, 1);
        c[ImGuiCol_FrameBg] = ImVec4(0.098f, 0.167f, 0.25f, 1);
        c[ImGuiCol_FrameBgHovered] = c[ImGuiCol_HeaderHovered] = ImVec4(0.10f, 0.34f, 0.42f, 1);
        c[ImGuiCol_Button] = c[ImGuiCol_Header] = ImVec4(0.10f, 0.26f, 0.36f, 1);
        c[ImGuiCol_ButtonHovered] = ImVec4(0.13f, 0.42f, 0.49f, 1);
        c[ImGuiCol_SliderGrab] = c[ImGuiCol_CheckMark] = ImVec4(0.25f, 0.88f, 0.77f, 1);
        c[ImGuiCol_SliderGrabActive] = c[ImGuiCol_PlotHistogram] = ImVec4(1.0f, 0.68f, 0.29f, 1);
    }

    inline void Begin(const char* title)
    {
        ImGui::SetNextWindowPos(ImVec2(18, 18), ImGuiCond_FirstUseEver);
        ImGui::Begin(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoResize);
    }

    inline void Stats()
    {
        ImGui::Separator();
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.54f, 0.77f, 0.86f, 1));
        ImageGUIContext::ShowFrameStats();
        ImGui::PopStyleColor();
    }
}
