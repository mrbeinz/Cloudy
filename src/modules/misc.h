#pragma once
#include <string>

struct ImDrawList;

namespace mod {

struct MiscCfg {
    bool watermark  = true;
    bool show_fps   = true;
    bool crosshair  = false;
    int  cross_style= 0;   // 0 dot, 1 cross, 2 chevron
    float cross_sz  = 6.f;
    float col_cross[4] = { 1.f, 1.f, 1.f, 0.9f };
    std::string tag = "Cloudy";
};

void draw_misc(ImDrawList* dl, const MiscCfg& cfg, float sw, float sh, float fps);

} // namespace mod
