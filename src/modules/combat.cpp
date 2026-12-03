#include "combat.h"
#include <Windows.h>
#include <imgui.h>
#include <cmath>

namespace mod {

static bool key_down(int vk, bool hold) {
    short s = GetAsyncKeyState(vk);
    return hold ? (s & 0x8000) != 0 : (s & 1) != 0;
}

static ImU32 pack(const float c[4]) {
    return IM_COL32((int)(c[0]*255),(int)(c[1]*255),(int)(c[2]*255),(int)(c[3]*255));
}

void tick_combat(const CombatCfg& cfg,
                 const std::vector<game::Player>& players,
                 const game::Player& local,
                 const game::Camera& cam,
                 float sw, float sh) {
    if (!cfg.enabled) return;
    if (!key_down(cfg.keybind, cfg.hold_key)) return;

    const float cx = sw * 0.5f;
    const float cy = sh * 0.5f;

    float best_d = cfg.fov;
    float bx = 0.f, by = 0.f;
    bool  found = false;

    for (auto& p : players) {
        if (!p.alive || !p.root_part || p.instance == local.instance) continue;
        if (cfg.team_check && p.team_ptr != 0 && p.team_ptr == local.team_ptr) continue;

        game::Vec3 target = p.position;
        if (cfg.prediction) {
            target.x += p.velocity.x * cfg.pred_strength;
            target.y += p.velocity.y * cfg.pred_strength;
            target.z += p.velocity.z * cfg.pred_strength;
        }
        float sx, sy;
        if (!game::world_to_screen(cam, target, sw, sh, sx, sy)) continue;

        float dx = sx - cx, dy = sy - cy;
        float d  = std::sqrt(dx*dx + dy*dy);
        if (d < best_d) { best_d = d; bx = sx; by = sy; found = true; }
    }
    if (!found) return;

    float move_x = (bx - cx) / cfg.smooth;
    float move_y = (by - cy) / cfg.smooth;

    INPUT in{};
    in.type       = INPUT_MOUSE;
    in.mi.dwFlags = MOUSEEVENTF_MOVE;
    in.mi.dx      = (LONG)move_x;
    in.mi.dy      = (LONG)move_y;
    SendInput(1, &in, sizeof(INPUT));
}

void draw_combat_overlay(ImDrawList* dl, const CombatCfg& cfg, float sw, float sh) {
    if (!cfg.enabled || !cfg.draw_fov) return;
    dl->AddCircle({sw*0.5f, sh*0.5f}, cfg.fov, pack(cfg.col_fov), 96, 1.5f);
}

} // namespace mod
