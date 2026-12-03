#pragma once
#include "roblox.h"

namespace game {

struct Vec3 { float x = 0, y = 0, z = 0; };

struct Player {
    uintptr_t   instance    = 0;
    uintptr_t   character   = 0;
    uintptr_t   root_part   = 0;
    uintptr_t   humanoid    = 0;
    std::string name;
    uintptr_t   team_ptr    = 0;
    Vec3        position    {};
    Vec3        velocity    {};
    float       health      = 0.f;
    float       max_health  = 100.f;
    bool        alive       = false;
};

std::vector<Player> snapshot_players(const mem::Process& p, uintptr_t players_svc);
Player              snapshot_local  (const mem::Process& p, uintptr_t players_svc);

} // namespace game
