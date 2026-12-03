#include "widgets.h"

namespace ui {

bool cloud_toggle(const char* label, bool* v) {
    ImGui::PushID(label);
    ImVec2 p = ImGui::GetCursorScreenPos();
    float h = ImGui::GetFrameHeight();
    float w = h * 2.0f;

    ImGui::InvisibleButton("##t", ImVec2(w, h));
    bool hov = ImGui::IsItemHovered();
    bool clicked = ImGui::IsItemClicked();
    if (clicked) *v = !*v;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (*v) {
        dl->AddRectFilledMultiColor(p, ImVec2(p.x+w, p.y+h),
            IM_COL32(120, 180, 245, 255),
            IM_COL32(170, 210, 250, 255),
            IM_COL32(170, 210, 250, 255),
            IM_COL32(120, 180, 245, 255));
    } else {
        dl->AddRectFilled(p, ImVec2(p.x+w, p.y+h),
            IM_COL32(210, 224, 242, 255), h * 0.5f);
    }
    float kr = h * 0.42f;
    float kx = *v ? (p.x + w - kr - 3.f) : (p.x + kr + 3.f);
    ImVec2 kc(kx, p.y + h * 0.5f);
    dl->AddCircleFilled(ImVec2(kc.x + 0.5f, kc.y + 1.5f), kr, IM_COL32(60, 90, 140, 70), 28);
    dl->AddCircleFilled(kc, kr, IM_COL32(255, 255, 255, 255), 28);
    if (hov)
        dl->AddCircle(kc, kr + 1.5f, IM_COL32(90, 160, 240, 200), 28, 1.4f);

    ImGui::SameLine();
    ImGui::TextUnformatted(label);
    ImGui::PopID();
    return clicked;
}

bool cloud_slider(const char* label, float* v, float lo, float hi, const char* fmt) {
    ImGui::PushStyleColor(ImGuiCol_FrameBg,          IM_COL32(222, 234, 250, 240));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,   IM_COL32(206, 224, 245, 250));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab,       IM_COL32(120, 180, 245, 255));
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, IM_COL32( 80, 140, 230, 255));
    bool r = ImGui::SliderFloat(label, v, lo, hi, fmt);
    ImGui::PopStyleColor(4);
    return r;
}

bool cloud_slider_int(const char* label, int* v, int lo, int hi) {
    ImGui::PushStyleColor(ImGuiCol_FrameBg,          IM_COL32(222, 234, 250, 240));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab,       IM_COL32(120, 180, 245, 255));
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, IM_COL32( 80, 140, 230, 255));
    bool r = ImGui::SliderInt(label, v, lo, hi);
    ImGui::PopStyleColor(3);
    return r;
}

bool tab_button(const char* label, bool active) {
    ImGui::PushStyleColor(ImGuiCol_Text,
        active ? IM_COL32(20, 40, 80, 255) : IM_COL32(60, 85, 125, 255));
    ImGui::PushStyleColor(ImGuiCol_Button,
        active ? IM_COL32(195, 220, 250, 255) : IM_COL32(232, 240, 250, 210));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
        active ? IM_COL32(210, 230, 252, 255) : IM_COL32(215, 230, 248, 230));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, IM_COL32(170, 200, 240, 255));

    ImVec2 pos = ImGui::GetCursorScreenPos();
    bool c = ImGui::Button(label, ImVec2(148, 40));
    if (active) {
        ImDrawList* dl = ImGui::GetWindowDrawList();
        dl->AddRectFilledMultiColor(
            ImVec2(pos.x - 2, pos.y + 4),
            ImVec2(pos.x + 3, pos.y + 36),
            IM_COL32( 80, 140, 230, 255),
            IM_COL32( 80, 140, 230, 255),
            IM_COL32(170, 210, 250,   0),
            IM_COL32(170, 210, 250,   0));
    }
    ImGui::PopStyleColor(4);
    return c;
}

void section_header(const char* t) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    float w = ImGui::GetContentRegionAvail().x;
    dl->AddText(p, IM_COL32(40, 60, 110, 255), t);
    ImGui::Dummy(ImVec2(0, ImGui::GetTextLineHeight() + 2));
    ImVec2 lp = ImGui::GetCursorScreenPos();
    dl->AddRectFilledMultiColor(
        lp, ImVec2(lp.x + w, lp.y + 2),
        IM_COL32(120, 180, 245, 220),
        IM_COL32(170, 210, 250, 180),
        IM_COL32(220, 235, 250,   0),
        IM_COL32(220, 235, 250,   0));
    ImGui::Dummy(ImVec2(0, 10));
}

void help_text(const char* t) {
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(118, 138, 170, 255));
    ImGui::TextWrapped("%s", t);
    ImGui::PopStyleColor();
}

} // namespace ui
