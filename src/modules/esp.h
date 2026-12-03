#pragma once
#include "game/entity.h"
#include "game/camera.h"

struct ImDrawList;

namespace mod {

struct EspCfg {
    bool  enabled      = true;
    bool  box          = true;
    bool  name         = true;
    bool  health_bar   = true;
    bool  distance     = true;
    bool  team_check   = true;
    bool  tracer       = false;
    float max_dist     = 2000.f;
    float box_thick    = 1.4f;
    float col_enemy[4] = { 0.95f, 0.35f, 0.55f, 1.f };
    float col_ally [4] = { 0.40f, 0.80f, 1.00f, 1.f };
    float col_text [4] = { 1.00f, 1.00f, 1.00f, 1.f };
};

void draw_esp(ImDrawList* dl,
              const EspCfg& cfg,
              const std::vector<game::Player>& players,
              const game::Player& local,
              const game::Camera& cam,
              float sw, float sh);

} // namespace mod
