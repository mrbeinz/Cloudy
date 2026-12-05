#pragma once
#include "config/config.h"
#include "loader/loader.h"
#include "game/entity.h"
#include <cstdint>
#include <vector>

namespace ui {

struct DebugCtx {
    float     fps           = 0.f;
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

    // auto-detection summary (copied from off::g_auto)
    bool      auto_detected  = false;
    bool      auto_children_ptr = true;
    bool      auto_name_ptr  = true;
    uintptr_t auto_name_off  = 0x68;
    int       auto_matches   = 0;

    // probed entity offsets
    uintptr_t probed_player_character  = 0x2C0;
    uintptr_t probed_player_team       = 0x300;
    uintptr_t probed_model_primary     = 0x248;
    uintptr_t probed_humanoid_health   = 0x184;
    uintptr_t probed_humanoid_max_hp   = 0x1A0;
    uintptr_t probed_part_primitive    = 0x178;
    uintptr_t probed_primitive_pos     = 0xD4;
    uintptr_t probed_camera_fov        = 0x128;
    bool      probe_player_done        = false;
    bool      probe_model_done         = false;
    bool      probe_humanoid_done      = false;
    bool      probe_primitive_done     = false;
    bool      probe_camera_done        = false;

    // probed pointer-chain offsets
    uintptr_t probed_dm_workspace_off  = 0x168;
    uintptr_t probed_ws_camera_off     = 0x4A8;
    uintptr_t probed_cam_pos_off       = 0xE4;
    uintptr_t probed_view_matrix_off   = 0x1B0;
    bool      probe_dm_ws_done         = false;
    bool      probe_ws_cam_done        = false;
    bool      probe_cam_pos_done       = false;
    bool      probe_view_matrix_done   = false;
};

struct MenuBounds {
    float x = 0, y = 0, w = 0, h = 0;
    bool  visible = false;
};

struct UpdateUI {
    bool        update_avail  = false;
    bool        downloading   = false;
    bool        check_failed  = false;
    std::string latest_tag;
    bool        install_clicked = false;  // out param: UI sets true when user clicks install
};

MenuBounds draw_menu(Config&                              c,
                     bool&                                open,
                     bool                                 attached,
                     const char*                          status,
                     const DebugCtx&                      dbg,
                     const std::vector<game::Player>&     players,
                     const game::Player&                  local,
                     UpdateUI&                            upd);

} // namespace ui
