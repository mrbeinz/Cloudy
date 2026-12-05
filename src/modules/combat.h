#pragma once
#include "game/entity.h"
#include "game/camera.h"
#include <cstdint>
#include <set>
#include <string>

struct ImDrawList;

namespace mod {

enum Bone     { BONE_ROOT = 0, BONE_HEAD = 1, BONE_TORSO = 2, BONE_NEAREST = 3 };
enum SmoothCv { CURVE_LINEAR = 0, CURVE_EASE_OUT = 1 };
enum PredMode { PRED_LINEAR = 0, PRED_ARC = 1 };

struct CombatCfg {
    bool  enabled           = false;
    bool  hold_key          = true;
    int   keybind           = 0x02;    // VK_RBUTTON — aim-assist activate
    int   fire_key          = 0x01;    // VK_LBUTTON — used by "aim only when firing"
    bool  only_when_firing  = false;   // require fire_key AND aim key together

    float fov               = 150.f;
    float smooth            = 4.5f;    // 1 = snap, 25 = slow drag
    int   smoothing_curve   = CURVE_EASE_OUT;

    int   bone              = BONE_ROOT;   // 0 root, 1 head, 2 torso, 3 nearest

    bool  aimlock           = true;    // stick to one target until dead or out of fov
    bool  auto_reset_on_kill= true;

    bool  humanize          = false;
    float jitter_px         = 1.0f;
    int   input_delay_ms    = 0;

    bool  prediction        = true;
    int   prediction_mode   = PRED_LINEAR;  // 0 linear, 1 arc (ballistic lead)
    float pred_strength     = 0.12f;
    float projectile_speed  = 1000.f;        // studs/sec, for arc mode
    float projectile_grav   = 196.2f;        // roblox default gravity

    bool  multi_bone_fallback = true;       // head -> torso -> root cascade

    bool  team_check        = true;
    bool  draw_fov          = true;
    bool  draw_target_line  = true;
    float col_fov[4]        = { 0.47f, 0.70f, 0.96f, 0.55f };
    float col_lock[4]       = { 1.00f, 0.80f, 0.35f, 0.90f };
};

// persistent state the engine carries between frames
struct CombatState {
    uintptr_t locked_character = 0;
    float     accum_delay_s    = 0.f;
    uint32_t  rng_state        = 0x6967FACE;
    float     lock_screen_x    = 0.f;
    float     lock_screen_y    = 0.f;
    bool      lock_has_target  = false;
};

void tick_combat(const CombatCfg& cfg,
                 CombatState&     st,
                 const mem::Process& p,
                 const std::vector<game::Player>& players,
                 const game::Player& local,
                 const game::Camera& cam,
                 float sw, float sh,
                 float dt,
                 const std::set<std::string>* whitelist = nullptr,
                 int whitelist_mode = 0);

void draw_combat_overlay(ImDrawList* dl,
                         const CombatCfg& cfg,
                         const CombatState& st,
                         float sw, float sh);

} // namespace mod
