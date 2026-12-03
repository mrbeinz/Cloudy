#include "misc.h"
#include <imgui.h>
#include <cstdio>

namespace mod {

static ImU32 pack(const float c[4]) {
    return IM_COL32((int)(c[0]*255),(int)(c[1]*255),(int)(c[2]*255),(int)(c[3]*255));
}

static void draw_watermark(ImDrawList* dl, const MiscCfg& cfg, float sw, float, float fps) {
    char buf[128];
    if (cfg.show_fps) std::snprintf(buf, sizeof(buf), "%s  |  %.0f fps", cfg.tag.c_str(), fps);
    else              std::snprintf(buf, sizeof(buf), "%s", cfg.tag.c_str());

    auto ts = ImGui::CalcTextSize(buf);
    ImVec2 pad(12, 7);
    ImVec2 tl(sw - ts.x - pad.x*2 - 18, 18);
    ImVec2 br(sw - 18, 18 + ts.y + pad.y*2);

    dl->AddRectFilledMultiColor(tl, br,
        IM_COL32(255, 255, 255, 220),
        IM_COL32(220, 235, 250, 220),
        IM_COL32(195, 220, 250, 220),
        IM_COL32(230, 240, 252, 220));
    dl->AddRect(tl, br, IM_COL32(120, 180, 245, 200), 8.f, 0, 1.3f);
    dl->AddText({tl.x + pad.x, tl.y + pad.y}, IM_COL32(25, 45, 90, 255), buf);
}

static void draw_crosshair(ImDrawList* dl, const MiscCfg& cfg, float sw, float sh) {
    ImVec2 c(sw * 0.5f, sh * 0.5f);
    ImU32 col = pack(cfg.col_cross);
    switch (cfg.cross_style) {
        case 0:
            dl->AddCircleFilled(c, 2.f, col);
            break;
        case 1:
            dl->AddLine({c.x - cfg.cross_sz, c.y}, {c.x + cfg.cross_sz, c.y}, col, 1.2f);
            dl->AddLine({c.x, c.y - cfg.cross_sz}, {c.x, c.y + cfg.cross_sz}, col, 1.2f);
            break;
        case 2:
            dl->AddLine({c.x - cfg.cross_sz, c.y + cfg.cross_sz*0.6f}, c, col, 1.2f);
            dl->AddLine({c.x + cfg.cross_sz, c.y + cfg.cross_sz*0.6f}, c, col, 1.2f);
            break;
    }
}

void draw_misc(ImDrawList* dl, const MiscCfg& cfg, float sw, float sh, float fps) {
    if (cfg.watermark) draw_watermark(dl, cfg, sw, sh, fps);
    if (cfg.crosshair) draw_crosshair(dl, cfg, sw, sh);
}

} // namespace mod
