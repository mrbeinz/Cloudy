#pragma once
#include <cstdint>
#include "memory.h"

// Merged from two independent dumps of version-a6be0dc9d0dd480e
//   yub-x (aimbot.h / discord)  — camera, datamodel, scheduler, lua
//   nvx   (proohio / discord.gg/getnvx) — humanoid, baseapart, primitive, player.character/team
// Instance.ChildrenEnd corrected from both dumps' bogus 0x8 to real 0x78.

namespace off {

inline constexpr const char* CLIENT_VERSION = "version-a6be0dc9d0dd480e";

// === Image-relative pointer slots (RVAs into RobloxPlayerBeta.exe) ===
namespace rva {
    constexpr uintptr_t task_scheduler = 0x8F17A58;
    constexpr uintptr_t visual_engine  = 0x8A07518;
    constexpr uintptr_t fake_dm        = 0x8F64F10;
}

struct Resolved {
    uintptr_t task_scheduler = 0;
    uintptr_t visual_engine  = 0;
    uintptr_t fake_dm        = 0;
    uintptr_t data_model     = 0;
    uintptr_t workspace      = 0;
    uintptr_t camera         = 0;
    uintptr_t players_svc    = 0;
    uintptr_t local_player   = 0;
};

// Auto-discovered Instance layout. Probed at resolve() by running every
// (children-mode, name-mode, name-offset) combo against the live
// DataModel and counting known service name matches.
struct AutoDetected {
    bool      children_ptr   = true;   // true: inst+0x70 holds ptr to vector object
                                       // false: inst+0x70 is the vector begin directly
    bool      name_ptr       = true;   // true: inst+name_offset holds ptr to std::string
                                       // false: inst+name_offset IS the std::string
    uintptr_t name_offset    = 0x68;
    int       match_count    = 0;      // how many known services the winner matched
    bool      detected       = false;  // true only if match_count > 0
};
extern AutoDetected g_auto;

namespace instance {
    constexpr uintptr_t name             = 0x0;
    constexpr uintptr_t class_name       = 0x8;
    constexpr uintptr_t class_descriptor = 0x18;
    constexpr uintptr_t parent           = 0x60;
    constexpr uintptr_t name_container   = 0x68;
    constexpr uintptr_t children_start   = 0x70;
    constexpr uintptr_t children_end     = 0x78;  // corrected
}

namespace fake_dm {
    constexpr uintptr_t real_dm          = 0x1F8;
}

namespace data_model {
    constexpr uintptr_t workspace        = 0x168;
    constexpr uintptr_t job_id           = 0x108;
    constexpr uintptr_t place_id         = 0x1A0;
    constexpr uintptr_t script_context   = 0x470;
}

namespace workspace {
    constexpr uintptr_t current_camera   = 0x4A8;
    constexpr uintptr_t world            = 0x408;
    constexpr uintptr_t dist_game_time   = 0x4C8;
}

namespace world {
    constexpr uintptr_t gravity          = 0x210;
    constexpr uintptr_t steps_per_sec    = 0x870;
}

namespace camera {
    constexpr uintptr_t cframe           = 0xC0;
    constexpr uintptr_t rotation         = 0xC0;
    constexpr uintptr_t position         = 0xE4;
    constexpr uintptr_t focus            = 0xF0;
    constexpr uintptr_t field_of_view    = 0x128;
    constexpr uintptr_t viewport         = 0x2C4;
    constexpr uintptr_t camera_subject   = 0xB0;
}

namespace visual_engine {
    constexpr uintptr_t view_matrix      = 0x1B0;
    constexpr uintptr_t dimensions       = 0xB10;
    constexpr uintptr_t render_view      = 0xC50;
}

namespace task_scheduler {
    constexpr uintptr_t job_start        = 0xC8;
    constexpr uintptr_t job_end          = 0xD0;
    constexpr uintptr_t job_name         = 0x18;
    constexpr uintptr_t max_fps          = 0xB0;
}

namespace humanoid {
    constexpr uintptr_t health           = 0x184;
    constexpr uintptr_t max_health       = 0x1A0;
    constexpr uintptr_t walk_speed       = 0x1C8;
    constexpr uintptr_t jump_power       = 0x19C;
    constexpr uintptr_t hip_height       = 0x188;
    constexpr uintptr_t rig_type         = 0x1B8;
    constexpr uintptr_t jump             = 0x1D4;
    constexpr uintptr_t platform_stand   = 0x1D5;
    constexpr uintptr_t auto_rotate      = 0x1CD;
    constexpr uintptr_t humanoid_state   = 0x8A8;
}

namespace part {
    constexpr uintptr_t primitive        = 0x178;
    constexpr uintptr_t transparency     = 0x118;
}

namespace primitive {
    constexpr uintptr_t position         = 0xD4;   // Vec3
    constexpr uintptr_t assembly_lin_vel = 0xE0;   // Vec3
    constexpr uintptr_t assembly_ang_vel = 0xEC;   // Vec3
    constexpr uintptr_t size             = 0x1C4;  // Vec3
    constexpr uintptr_t flags            = 0x1BE;
}

namespace model {
    constexpr uintptr_t primary_part     = 0x248;
}

namespace player {
    constexpr uintptr_t local_player     = 0x118;
    constexpr uintptr_t display_name     = 0x120;
    constexpr uintptr_t user_id          = 0xB8;
    constexpr uintptr_t account_age      = 0x384;
    constexpr uintptr_t character        = 0x2C0;
    constexpr uintptr_t team             = 0x300;
}

namespace team {
    constexpr uintptr_t team_color       = 0xA0;
}

bool resolve(mem::Process& p, Resolved& out);

} // namespace off
