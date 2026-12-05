#pragma once
#include "game/entity.h"
#include "game/camera.h"
#include <set>
#include <string>

namespace mod {

struct TriggerCfg {
    bool  enabled           = false;
    bool  hold_key          = true;
    int   keybind           = 0x14;          // VK_CAPITAL (Caps Lock) default
    float fov_scale         = 0.15f;         // fraction of combat fov used as hit radius
    int   delay_ms          = 20;            // reaction delay before click
    int   delay_jitter_ms   = 15;            // random +/- jitter on delay
    bool  team_check        = true;
    bool  respect_whitelist = true;
    bool  held_click        = false;         // true = hold mouse down, false = single click
    bool  burst_mode        = false;         // if true, click once per target acquisition
};

struct TriggerState {
    float    arm_timer_s        = 0.f;
    bool     fire_pending       = false;
    bool     armed_target_seen  = false;
    uint32_t rng_state          = 0xFACECAFE;
};

void tick_trigger(const TriggerCfg&                  cfg,
                  TriggerState&                      st,
                  const mem::Process&                p,
                  const std::vector<game::Player>&   players,
                  const game::Player&                local,
                  const game::Camera&                cam,
                  float sw, float sh,
                  float dt,
                  float combat_fov,
                  const std::set<std::string>&       whitelist,
                  int                                whitelist_mode);

} // namespace mod
