#include "widgets.h"
#include <Windows.h>
#include <cstdio>
#include <cmath>

namespace ui {

std::string vk_name(int vk) {
    switch (vk) {
        case 0x00: return "none";
        case VK_LBUTTON: return "mouse1";
        case VK_RBUTTON: return "mouse2";
        case VK_MBUTTON: return "mouse3";
        case VK_XBUTTON1: return "mouse4";
        case VK_XBUTTON2: return "mouse5";
        case VK_BACK:  return "backspace";
        case VK_TAB:   return "tab";
        case VK_RETURN:return "enter";
        case VK_SHIFT: return "shift";
        case VK_CONTROL:return "ctrl";
        case VK_MENU:  return "alt";
        case VK_PAUSE: return "pause";
        case VK_CAPITAL:return "caps";
        case VK_ESCAPE:return "esc";
        case VK_SPACE: return "space";
        case VK_PRIOR: return "pgup";
        case VK_NEXT:  return "pgdn";
        case VK_END:   return "end";
        case VK_HOME:  return "home";
        case VK_LEFT:  return "left";
        case VK_UP:    return "up";
        case VK_RIGHT: return "right";
        case VK_DOWN:  return "down";
        case VK_INSERT:return "insert";
        case VK_DELETE:return "delete";
    }
    if (vk >= '0' && vk <= '9') { char b[2] = {(char)vk, 0}; return b; }
    if (vk >= 'A' && vk <= 'Z') { char b[2] = {(char)vk, 0}; return b; }
    if (vk >= VK_F1 && vk <= VK_F24) {
        char b[8]; std::snprintf(b, sizeof(b), "F%d", vk - VK_F1 + 1); return b;
    }
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) {
        char b[8]; std::snprintf(b, sizeof(b), "num%d", vk - VK_NUMPAD0); return b;
    }
    char b[8]; std::snprintf(b, sizeof(b), "0x%02X", vk);
    return b;
}

bool keybind_capture(const char* label, int* vk, float btn_w, bool allow_mouse) {
    ImGui::PushID(label);
    static int  listening_id_global = 0;
    static bool mouse_primed        = true; // once all mouse buttons are up after click, we may capture mouse
    const int my_id = (int)(uintptr_t)vk;

    char btn[64];
    if (listening_id_global == my_id)
        std::snprintf(btn, sizeof(btn), "press any key...");
    else
        std::snprintf(btn, sizeof(btn), "%s", vk_name(*vk).c_str());

    ImGui::PushStyleColor(ImGuiCol_Button,
        listening_id_global == my_id ? IM_COL32(255,220,150,255) : IM_COL32(228,238,250,240));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
        listening_id_global == my_id ? IM_COL32(255,230,170,255) : IM_COL32(190,215,245,250));
    bool pressed = ImGui::Button(btn, ImVec2(btn_w, 32));
    ImGui::PopStyleColor(2);
    if (pressed) {
        listening_id_global = my_id;
        mouse_primed        = !allow_mouse; // if mouse bindable, must wait for release
    }

    ImGui::SameLine();
    ImGui::TextUnformatted(label);

    bool changed = false;
    if (listening_id_global == my_id) {
        if (allow_mouse && !mouse_primed) {
            bool any_mouse = (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
                          || (GetAsyncKeyState(VK_RBUTTON) & 0x8000)
                          || (GetAsyncKeyState(VK_MBUTTON) & 0x8000)
                          || (GetAsyncKeyState(VK_XBUTTON1) & 0x8000)
                          || (GetAsyncKeyState(VK_XBUTTON2) & 0x8000);
            if (!any_mouse) mouse_primed = true;
        } else {
            int start = allow_mouse ? 0x01 : 0x08;
            for (int k = start; k <= 0xFE; ++k) {
                if (!allow_mouse) {
                    if (k == VK_LBUTTON || k == VK_RBUTTON || k == VK_MBUTTON ||
                        k == VK_XBUTTON1 || k == VK_XBUTTON2) continue;
                }
                if (GetAsyncKeyState(k) & 0x8000) {
                    *vk = k;
                    listening_id_global = 0;
                    changed = true;
                    break;
                }
            }
        }
    }

    ImGui::PopID();
    return changed;
}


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

// ========== v9 polished widgets ==========

void card_begin(const char* title, const char* subtitle, float height) {
    ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(252, 254, 255, 255));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 12.f);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildBorderSize, 1.f);
    ImGui::PushStyleColor(ImGuiCol_Border, IM_COL32(190, 215, 240, 180));

    ImGui::BeginChild(title, ImVec2(0, height), true,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    // Soft shadow stripe at top
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImVec2 wp = ImGui::GetWindowPos();
    ImVec2 ws = ImGui::GetWindowSize();
    dl->AddRectFilledMultiColor(
        wp, ImVec2(wp.x + ws.x, wp.y + 4),
        IM_COL32(195, 220, 250, 255),
        IM_COL32(170, 210, 245, 255),
        IM_COL32(170, 210, 245, 255),
        IM_COL32(195, 220, 250, 255));

    ImGui::Dummy(ImVec2(0, 2));
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(25, 45, 90, 255));
    ImGui::TextUnformatted(title);
    ImGui::PopStyleColor();
    if (subtitle && *subtitle) {
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(110, 135, 175, 255));
        ImGui::TextWrapped("%s", subtitle);
        ImGui::PopStyleColor();
    }
    ImGui::Dummy(ImVec2(0, 4));
    ImGui::Separator();
    ImGui::Dummy(ImVec2(0, 2));
}

void card_end() {
    ImGui::EndChild();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
    ImGui::Dummy(ImVec2(0, 10));
}

bool pill_toggle(const char* label, bool* v) {
    ImGui::PushID(label);
    float row_h = 28.f;
    float avail = ImGui::GetContentRegionAvail().x;
    ImVec2 row_start = ImGui::GetCursorScreenPos();

    // label on the left
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 100, 255));
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();

    // right-aligned pill
    float pill_w = 42.f, pill_h = 22.f;
    ImVec2 pill_tl(row_start.x + avail - pill_w, row_start.y + 3);
    ImVec2 pill_br(pill_tl.x + pill_w, pill_tl.y + pill_h);

    ImGui::SetCursorScreenPos(pill_tl);
    ImGui::InvisibleButton("##p", ImVec2(pill_w, pill_h));
    bool hov = ImGui::IsItemHovered();
    bool clicked = ImGui::IsItemClicked();
    if (clicked) *v = !*v;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    if (*v) {
        dl->AddRectFilledMultiColor(pill_tl, pill_br,
            IM_COL32(120,180,245,255), IM_COL32(170,210,250,255),
            IM_COL32(170,210,250,255), IM_COL32(120,180,245,255));
    } else {
        dl->AddRectFilled(pill_tl, pill_br, IM_COL32(220, 232, 246, 255), pill_h * 0.5f);
    }
    float kr = pill_h * 0.38f;
    float kx = *v ? (pill_br.x - kr - 3.f) : (pill_tl.x + kr + 3.f);
    ImVec2 kc(kx, pill_tl.y + pill_h * 0.5f);
    dl->AddCircleFilled(ImVec2(kc.x + 0.5f, kc.y + 1.5f), kr, IM_COL32(60, 90, 140, 60), 24);
    dl->AddCircleFilled(kc, kr, IM_COL32(255, 255, 255, 255), 24);
    if (hov)
        dl->AddCircle(kc, kr + 1.5f, IM_COL32(90, 160, 240, 200), 24, 1.2f);

    ImGui::Dummy(ImVec2(0, row_h - ImGui::GetTextLineHeight() - 4));
    ImGui::PopID();
    return clicked;
}

bool labeled_slider(const char* label, float* v, float lo, float hi, const char* fmt) {
    ImGui::PushID(label);
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 100, 255));
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();

    float avail = ImGui::GetContentRegionAvail().x;
    float slider_w = avail * 0.55f;
    ImGui::SameLine(avail - slider_w);
    ImGui::SetNextItemWidth(slider_w);
    ImGui::PushStyleColor(ImGuiCol_FrameBg,          IM_COL32(230, 240, 252, 255));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,   IM_COL32(210, 228, 248, 255));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab,       IM_COL32(120, 180, 245, 255));
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, IM_COL32( 80, 140, 230, 255));
    bool r = ImGui::SliderFloat("##s", v, lo, hi, fmt);
    ImGui::PopStyleColor(4);
    ImGui::PopID();
    return r;
}

bool labeled_slider_i(const char* label, int* v, int lo, int hi) {
    ImGui::PushID(label);
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 100, 255));
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();

    float avail = ImGui::GetContentRegionAvail().x;
    float slider_w = avail * 0.55f;
    ImGui::SameLine(avail - slider_w);
    ImGui::SetNextItemWidth(slider_w);
    ImGui::PushStyleColor(ImGuiCol_FrameBg,          IM_COL32(230, 240, 252, 255));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab,       IM_COL32(120, 180, 245, 255));
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, IM_COL32( 80, 140, 230, 255));
    bool r = ImGui::SliderInt("##s", v, lo, hi);
    ImGui::PopStyleColor(3);
    ImGui::PopID();
    return r;
}

bool labeled_combo(const char* label, int* selected, const char* const* items, int count) {
    ImGui::PushID(label);
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 100, 255));
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();

    float avail = ImGui::GetContentRegionAvail().x;
    float cb_w = avail * 0.55f;
    ImGui::SameLine(avail - cb_w);
    ImGui::SetNextItemWidth(cb_w);
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(230, 240, 252, 255));
    bool r = ImGui::Combo("##c", selected, items, count);
    ImGui::PopStyleColor();
    ImGui::PopID();
    return r;
}

bool labeled_kbd(const char* label, int* vk, bool allow_mouse) {
    ImGui::PushID(label);
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 100, 255));
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();

    float avail = ImGui::GetContentRegionAvail().x;
    float chip_w = 110.f;
    ImGui::SameLine(avail - chip_w);
    bool r = keybind_capture("##k", vk, chip_w, allow_mouse);
    ImGui::PopID();
    return r;
}

bool labeled_color4(const char* label, float col[4]) {
    ImGui::PushID(label);
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 100, 255));
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();

    float avail = ImGui::GetContentRegionAvail().x;
    ImGui::SameLine(avail - 180.f);
    ImGui::SetNextItemWidth(180.f);
    bool r = ImGui::ColorEdit4("##c", col,
        ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_AlphaBar);
    ImGui::PopID();
    return r;
}

void draw_tab_icon(ImDrawList* dl, TabIcon kind, ImVec2 c, float size, ImU32 col) {
    float r = size * 0.5f;
    switch (kind) {
        case ICON_COMBAT: {
            // crosshair: ring + cross
            dl->AddCircle(c, r, col, 20, 1.8f);
            dl->AddLine(ImVec2(c.x - r*1.3f, c.y), ImVec2(c.x - r*0.3f, c.y), col, 1.8f);
            dl->AddLine(ImVec2(c.x + r*0.3f, c.y), ImVec2(c.x + r*1.3f, c.y), col, 1.8f);
            dl->AddLine(ImVec2(c.x, c.y - r*1.3f), ImVec2(c.x, c.y - r*0.3f), col, 1.8f);
            dl->AddLine(ImVec2(c.x, c.y + r*0.3f), ImVec2(c.x, c.y + r*1.3f), col, 1.8f);
            dl->AddCircleFilled(c, 1.8f, col, 8);
        } break;
        case ICON_ESP: {
            // eye shape: two arcs + pupil
            dl->AddCircle(c, r, col, 20, 1.6f);
            dl->AddCircleFilled(c, r * 0.45f, col, 16);
        } break;
        case ICON_MISC: {
            // three dots
            dl->AddCircleFilled(ImVec2(c.x - r*0.7f, c.y), 2.4f, col, 10);
            dl->AddCircleFilled(c,                        2.4f, col, 10);
            dl->AddCircleFilled(ImVec2(c.x + r*0.7f, c.y), 2.4f, col, 10);
        } break;
        case ICON_DEBUG: {
            // wrench: line at angle
            dl->AddCircle(ImVec2(c.x - r*0.5f, c.y - r*0.5f), r*0.35f, col, 12, 1.6f);
            dl->AddLine(ImVec2(c.x - r*0.3f, c.y - r*0.3f),
                        ImVec2(c.x + r*0.8f, c.y + r*0.8f), col, 2.0f);
        } break;
        case ICON_CONFIG: {
            // gear-like: hex + inner circle
            const int seg = 8;
            ImVec2 pts[seg+1];
            for (int i = 0; i < seg; i++) {
                float a = (float)i / seg * 6.2831853f;
                float rr = (i % 2 == 0) ? r : r * 0.78f;
                pts[i] = ImVec2(c.x + std::cos(a)*rr, c.y + std::sin(a)*rr);
            }
            pts[seg] = pts[0];
            for (int i = 0; i < seg; i++) dl->AddLine(pts[i], pts[i+1], col, 1.6f);
            dl->AddCircleFilled(c, r * 0.3f, col, 10);
        } break;
    }
}

bool sidebar_tab(const char* label, TabIcon icon, bool active, float w, float h) {
    ImGui::PushID(label);
    ImVec2 pos = ImGui::GetCursorScreenPos();

    ImGui::PushStyleColor(ImGuiCol_Button,
        active ? IM_COL32(210, 230, 250, 255) : IM_COL32(248, 251, 255, 180));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
        active ? IM_COL32(220, 236, 252, 255) : IM_COL32(230, 240, 250, 230));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, IM_COL32(180, 215, 248, 255));
    ImGui::PushStyleColor(ImGuiCol_Text,
        active ? IM_COL32(25, 45, 90, 255) : IM_COL32(70, 100, 150, 255));

    // custom button: icon + text
    bool clicked = ImGui::InvisibleButton("##bt", ImVec2(w, h));
    bool hovered = ImGui::IsItemHovered();

    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImU32 bg = active ? IM_COL32(210, 230, 250, 255)
             : hovered ? IM_COL32(230, 240, 250, 230)
             : IM_COL32(248, 251, 255, 140);
    dl->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + h), bg, 10.f);
    if (active) {
        // left accent bar
        dl->AddRectFilledMultiColor(
            ImVec2(pos.x - 2, pos.y + 6),
            ImVec2(pos.x + 3, pos.y + h - 6),
            IM_COL32(80, 140, 230, 255),
            IM_COL32(80, 140, 230, 255),
            IM_COL32(170, 210, 250, 0),
            IM_COL32(170, 210, 250, 0));
    }

    ImU32 icol = active ? IM_COL32(25, 55, 110, 255) : IM_COL32(100, 130, 170, 255);
    ImVec2 ic(pos.x + 22, pos.y + h * 0.5f);
    draw_tab_icon(dl, icon, ic, 16.f, icol);

    ImU32 tcol = active ? IM_COL32(25, 45, 90, 255) : IM_COL32(70, 100, 150, 255);
    auto ts = ImGui::CalcTextSize(label);
    dl->AddText(ImVec2(pos.x + 44, pos.y + h * 0.5f - ts.y * 0.5f), tcol, label);

    ImGui::PopStyleColor(4);
    ImGui::PopID();
    return clicked;
}

} // namespace ui
