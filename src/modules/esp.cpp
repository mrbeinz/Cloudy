#include "esp.h"
#include <imgui.h>
#include <cmath>
#include <cstdio>

namespace mod {

static ImU32 pack(const float c[4]) {
    return IM_COL32((int)(c[0]*255), (int)(c[1]*255), (int)(c[2]*255), (int)(c[3]*255));
}

void draw_esp(ImDrawList* dl, const EspCfg& cfg,
              const std::vector<game::Player>& players,
              const game::Player& local,
              const game::Camera& cam,
              float sw, float sh) {
    if (!cfg.enabled) return;

    for (auto& p : players) {
        if (!p.alive || !p.root_part)             continue;
        if (p.instance == local.instance)         continue;

        bool enemy = !cfg.team_check || (p.team_ptr != local.team_ptr) || p.team_ptr == 0;

        float dx = p.position.x - cam.pos.x;
        float dy = p.position.y - cam.pos.y;
        float dz = p.position.z - cam.pos.z;
        float dist = std::sqrt(dx*dx + dy*dy + dz*dz);
        if (dist > cfg.max_dist) continue;

        float sx, sy;
        if (!game::world_to_screen(cam, p.position, sw, sh, sx, sy)) continue;

        float h = 2200.f / (dist + 12.f);
        float w = h * 0.45f;
        ImVec2 tl(sx - w*0.5f, sy - h*0.5f);
        ImVec2 br(sx + w*0.5f, sy + h*0.5f);
        ImU32 col = pack(enemy ? cfg.col_enemy : cfg.col_ally);

        if (cfg.tracer) {
            ImVec2 origin(sw * 0.5f, sh);
            dl->AddLine(origin, {sx, sy + h*0.5f}, col, 1.2f);
        }
        if (cfg.box) {
            dl->AddRect(tl, br, IM_COL32_BLACK,     0.f, 0, cfg.box_thick + 1.8f);
            dl->AddRect(tl, br, col,                0.f, 0, cfg.box_thick);
        }
        if (cfg.health_bar) {
            float pct = p.max_health > 0 ? (p.health / p.max_health) : 0.f;
            if (pct < 0.f) pct = 0.f; if (pct > 1.f) pct = 1.f;
            ImVec2 hb_tl(tl.x - 6.f, tl.y);
            ImVec2 hb_br(tl.x - 3.f, br.y);
            dl->AddRectFilled(hb_tl, hb_br, IM_COL32(0, 0, 0, 200));
            float fill_y = hb_tl.y + (hb_br.y - hb_tl.y) * (1.f - pct);
            ImU32 hcol = IM_COL32((int)((1.f-pct)*255),(int)(pct*220), 80, 255);
            dl->AddRectFilled({hb_tl.x, fill_y}, hb_br, hcol);
        }
        if (cfg.name && !p.name.empty()) {
            auto ts = ImGui::CalcTextSize(p.name.c_str());
            ImVec2 pos(sx - ts.x*0.5f, tl.y - ts.y - 3.f);
            dl->AddText({pos.x+1, pos.y+1}, IM_COL32_BLACK, p.name.c_str());
            dl->AddText(pos, pack(cfg.col_text), p.name.c_str());
        }
        if (cfg.distance) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%.0fm", dist * 0.28f);
            auto ts = ImGui::CalcTextSize(buf);
            ImVec2 pos(sx - ts.x*0.5f, br.y + 2.f);
            dl->AddText({pos.x+1, pos.y+1}, IM_COL32_BLACK, buf);
            dl->AddText(pos, pack(cfg.col_text), buf);
        }
    }
}

} // namespace mod
