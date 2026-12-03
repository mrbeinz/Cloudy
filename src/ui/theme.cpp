#include "theme.h"
#include <imgui.h>

namespace ui {

void apply_theme() {
    auto& s = ImGui::GetStyle();
    s.WindowRounding    = 16.f;
    s.ChildRounding     = 12.f;
    s.FrameRounding     = 10.f;
    s.PopupRounding     = 12.f;
    s.ScrollbarRounding = 12.f;
    s.GrabRounding      = 10.f;
    s.TabRounding       = 10.f;
    s.WindowPadding     = ImVec2(18, 18);
    s.FramePadding      = ImVec2(12, 7);
    s.ItemSpacing       = ImVec2(12, 10);
    s.ItemInnerSpacing  = ImVec2(10, 7);
    s.IndentSpacing     = 20.f;
    s.ScrollbarSize     = 10.f;
    s.GrabMinSize       = 16.f;
    s.WindowBorderSize  = 0.f;
    s.FrameBorderSize   = 0.f;
    s.PopupBorderSize   = 0.f;
    s.ChildBorderSize   = 0.f;

    ImVec4* c = s.Colors;
    auto rgba = [](int r,int g,int b,int a){
        return ImVec4(r/255.f, g/255.f, b/255.f, a/255.f);
    };

    c[ImGuiCol_WindowBg]         = rgba(238, 244, 252, 240);
    c[ImGuiCol_ChildBg]          = rgba(248, 251, 255, 190);
    c[ImGuiCol_PopupBg]          = rgba(248, 251, 255, 245);
    c[ImGuiCol_Border]           = rgba(140, 180, 230,  80);
    c[ImGuiCol_FrameBg]          = rgba(224, 234, 248, 230);
    c[ImGuiCol_FrameBgHovered]   = rgba(206, 224, 245, 240);
    c[ImGuiCol_FrameBgActive]    = rgba(188, 214, 242, 250);
    c[ImGuiCol_TitleBg]          = rgba(228, 238, 250, 255);
    c[ImGuiCol_TitleBgActive]    = rgba(214, 230, 248, 255);
    c[ImGuiCol_CheckMark]        = rgba( 90, 160, 240, 255);
    c[ImGuiCol_SliderGrab]       = rgba(120, 180, 245, 255);
    c[ImGuiCol_SliderGrabActive] = rgba( 80, 140, 230, 255);
    c[ImGuiCol_Button]           = rgba(228, 238, 250, 240);
    c[ImGuiCol_ButtonHovered]    = rgba(190, 215, 245, 250);
    c[ImGuiCol_ButtonActive]     = rgba(150, 190, 240, 255);
    c[ImGuiCol_Header]           = rgba(224, 236, 250, 220);
    c[ImGuiCol_HeaderHovered]    = rgba(190, 215, 245, 230);
    c[ImGuiCol_HeaderActive]     = rgba(150, 190, 240, 240);
    c[ImGuiCol_Separator]        = rgba(160, 190, 225,  90);
    c[ImGuiCol_Tab]              = rgba(228, 238, 250, 230);
    c[ImGuiCol_TabHovered]       = rgba(190, 215, 245, 245);
    c[ImGuiCol_TabActive]        = rgba(150, 190, 240, 255);
    c[ImGuiCol_Text]             = rgba( 32,  48,  78, 255);
    c[ImGuiCol_TextDisabled]     = rgba(118, 138, 170, 255);
    c[ImGuiCol_ScrollbarBg]      = rgba(238, 244, 252,   0);
    c[ImGuiCol_ScrollbarGrab]    = rgba(150, 185, 230, 180);
}

} // namespace ui
