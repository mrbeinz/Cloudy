#pragma once
#include "config/config.h"
#include "loader/loader.h"
#include <cstdint>

namespace ui {

struct DebugCtx {
    uintptr_t fake_dm       = 0;
    uintptr_t data_model    = 0;
    uintptr_t workspace     = 0;
    uintptr_t camera        = 0;
    uintptr_t visual_engine = 0;
    uintptr_t players_svc   = 0;
    uintptr_t local_inst    = 0;
    int       player_count  = 0;
    float     local_health  = 0.f;
    float     local_max_hp  = 0.f;
    float     local_pos[3]  = {};
    float     cam_pos[3]    = {};
    float     cam_fov       = 0.f;
    Validation valid{};
};

void draw_menu(Config&         c,
               bool&           open,
               bool            attached,
               const char*     status,
               const DebugCtx& dbg);

} // namespace ui
