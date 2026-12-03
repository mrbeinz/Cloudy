#pragma once
#include "game/entity.h"
#include "game/camera.h"

struct ImDrawList;

namespace mod {

struct CombatCfg {
    bool  enabled       = false;
    bool  hold_key      = true;
    int   keybind       = 0x02;     // VK_RBUTTON
    float fov           = 150.f;
    float smooth        = 4.5f;     // 1 = snap, 20 = slow drag
    bool  prediction    = true;
    float pred_strength = 0.12f;
    bool  team_check    = true;
    bool  draw_fov      = true;
    bool  draw_target   = false;
    float col_fov[4]    = { 0.47f, 0.70f, 0.96f, 0.55f };
};

void tick_combat(const CombatCfg& cfg,
                 const std::vector<game::Player>& players,
                 const game::Player& local,
                 const game::Camera& cam,
                 float sw, float sh);

void draw_combat_overlay(ImDrawList* dl, const CombatCfg& cfg, float sw, float sh);

} // namespace mod
