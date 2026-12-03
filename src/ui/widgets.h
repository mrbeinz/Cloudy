#pragma once
#include <imgui.h>

namespace ui {
    bool cloud_toggle    (const char* label, bool* v);
    bool cloud_slider    (const char* label, float* v, float lo, float hi, const char* fmt = "%.2f");
    bool cloud_slider_int(const char* label, int* v, int lo, int hi);
    bool tab_button      (const char* label, bool active);
    void section_header  (const char* title);
    void help_text       (const char* text);
}
