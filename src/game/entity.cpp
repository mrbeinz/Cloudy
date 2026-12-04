#include "entity.h"

namespace game {

static Player snapshot_one(const mem::Process& p, uintptr_t inst) {
    Player pl;
    pl.instance  = inst;
    pl.name      = read_name(p, inst);
    pl.team_ptr  = p.read<uintptr_t>(inst + off::g_auto.player_team);
    pl.character = p.read<uintptr_t>(inst + off::g_auto.player_character);
    if (!pl.character) return pl;

    pl.root_part = p.read<uintptr_t>(pl.character + off::g_auto.model_primary_part);
    if (!pl.root_part) pl.root_part = find_child(p, pl.character, "HumanoidRootPart");
    pl.humanoid  = find_child(p, pl.character, "Humanoid");

    if (pl.humanoid) {
        pl.health     = p.read<float>(pl.humanoid + off::g_auto.humanoid_health);
        pl.max_health = p.read<float>(pl.humanoid + off::g_auto.humanoid_max_hp);
        if (pl.max_health <= 0.f) pl.max_health = 100.f;
        pl.alive = pl.health > 0.f;
    }
    if (pl.root_part) {
        uintptr_t prim = p.read<uintptr_t>(pl.root_part + off::g_auto.part_primitive);
        if (prim) {
            p.read_raw(prim + off::g_auto.primitive_position, &pl.position, sizeof(Vec3));
            p.read_raw(prim + off::g_auto.primitive_velocity, &pl.velocity, sizeof(Vec3));
        }
    }
    return pl;
}

std::vector<Player> snapshot_players(const mem::Process& p, uintptr_t players_svc) {
    std::vector<Player> out;
    if (!players_svc) return out;
    // Children of the Players service are exclusively Player instances by
    // design. Skip the class-string filter so this works even if class
    // name reading is off on a given build.
    for (auto c : children(p, players_svc)) {
        out.push_back(snapshot_one(p, c));
    }
    return out;
}

Player snapshot_local(const mem::Process& p, uintptr_t players_svc) {
    Player pl;
    if (!players_svc) return pl;
    uintptr_t lp = p.read<uintptr_t>(players_svc + off::player::local_player);
    if (!lp) return pl;
    return snapshot_one(p, lp);
}

} // namespace game
