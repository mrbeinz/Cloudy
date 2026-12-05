#pragma once
#include <imgui.h>
#include <string>

namespace ui {

enum TabIcon { ICON_COMBAT, ICON_ESP, ICON_MISC, ICON_DEBUG, ICON_CONFIG };

// ---- basic widgets ----
bool        cloud_toggle    (const char* label, bool* v);
bool        cloud_slider    (const char* label, float* v, float lo, float hi, const char* fmt = "%.2f");
bool        cloud_slider_int(const char* label, int* v, int lo, int hi);
void        section_header  (const char* title);
void        help_text       (const char* text);
std::string vk_name         (int vk);
bool        keybind_capture (const char* label, int* vk, float btn_w = 140.f, bool allow_mouse = false);

// ---- v9 polished widgets ----
void card_begin(const char* title, const char* subtitle = nullptr, float height = 0);
void card_end  ();

bool pill_toggle      (const char* label, bool* v);
bool labeled_slider   (const char* label, float* v, float lo, float hi, const char* fmt = "%.2f");
bool labeled_slider_i (const char* label, int* v, int lo, int hi);
bool labeled_combo    (const char* label, int* selected, const char* const* items, int count);
bool labeled_kbd      (const char* label, int* vk, bool allow_mouse = false);
bool labeled_color4   (const char* label, float col[4]);

void draw_tab_icon    (ImDrawList* dl, TabIcon kind, ImVec2 center, float size, ImU32 col);
bool sidebar_tab      (const char* label, TabIcon icon, bool active, float w = 148.f, float h = 44.f);

} // namespace ui
