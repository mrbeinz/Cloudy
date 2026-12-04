#include "combat.h"
#include "game/roblox.h"
#include <Windows.h>
#include <imgui.h>
#include <cmath>

namespace mod {

static ImU32 pack(const float c[4]) {
    return IM_COL32((int)(c[0]*255),(int)(c[1]*255),(int)(c[2]*255),(int)(c[3]*255));
}

static bool key_down(int vk, bool hold) {
    short s = GetAsyncKeyState(vk);
    return hold ? (s & 0x8000) != 0 : (s & 1) != 0;
}

static bool held(int vk) {
    return (GetAsyncKeyState(vk) & 0x8000) != 0;
}

// xorshift — avoid the stdlib rand lock contention on the hot path
static uint32_t xshift(uint32_t& s) {
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return s;
}
static float jitter(uint32_t& s, float px) {
    if (px <= 0.f) return 0.f;
    float t = (xshift(s) & 0xFFFF) / 65535.f;
    return (t - 0.5f) * 2.f * px;
}

// pick a bone position in world space. Falls back to root if head/torso missing.
static game::Vec3 read_bone_pos(const mem::Process& p, uintptr_t part) {
    game::Vec3 v{};
    if (!part) return v;
    uintptr_t prim = p.read<uintptr_t>(part + off::g_auto.part_primitive);
    if (!prim) return v;
    p.read_raw(prim + off::g_auto.primitive_position, &v, sizeof(game::Vec3));
    return v;
}

static game::Vec3 resolve_bone(const mem::Process& p, const game::Player& pl, int bone,
                               const game::Camera& cam,
                               float sw, float sh,
                               const game::Vec3& crosshair_ws_fallback) {
    (void)cam; (void)sw; (void)sh; (void)crosshair_ws_fallback;

    if (bone == BONE_ROOT)
        return pl.position;

    uintptr_t part = 0;
    if (bone == BONE_HEAD) {
        part = game::find_child(p, pl.character, "Head");
        if (!part) return pl.position;
        return read_bone_pos(p, part);
    }
    if (bone == BONE_TORSO) {
        part = game::find_child(p, pl.character, "UpperTorso");           // R15
        if (!part) part = game::find_child(p, pl.character, "Torso");     // R6
        if (!part) return pl.position;
        return read_bone_pos(p, part);
    }
    // BONE_NEAREST: pick whichever of head/torso/root lands closest to crosshair
    game::Vec3 root = pl.position;
    uintptr_t h_part = game::find_child(p, pl.character, "Head");
    uintptr_t t_part = game::find_child(p, pl.character, "UpperTorso");
    if (!t_part) t_part = game::find_child(p, pl.character, "Torso");

    game::Vec3 best = root;
    float best_rank = 1e9f;
    auto score = [&](const game::Vec3& v){
        float ox, oy;
        if (!game::world_to_screen(cam, v, sw, sh, ox, oy)) return;
        float dx = ox - sw*0.5f, dy = oy - sh*0.5f;
        float d = std::sqrt(dx*dx + dy*dy);
        if (d < best_rank) { best_rank = d; best = v; }
    };
    score(root);
    if (h_part) score(read_bone_pos(p, h_part));
    if (t_part) score(read_bone_pos(p, t_part));
    return best;
}

static float smoothed_fraction(int curve, float smooth, float remaining_dist) {
    float base = 1.f / smooth;                 // linear fraction per frame
    if (curve == CURVE_LINEAR) return base;
    // ease_out: when within ~80px of target, scale fraction down to 30% to prevent overshoot
    float near_band = 80.f;
    float t = remaining_dist < near_band ? (remaining_dist / near_band) : 1.f;
    float scale = 0.30f + 0.70f * t;
    return base * scale;
}

void tick_combat(const CombatCfg& cfg,
                 CombatState&     st,
                 const mem::Process& p,
                 const std::vector<game::Player>& players,
                 const game::Player& local,
                 const game::Camera& cam,
                 float sw, float sh,
                 float dt) {
    st.lock_has_target = false;
    if (!cfg.enabled) { st.locked_character = 0; return; }
    if (!key_down(cfg.keybind, cfg.hold_key)) { st.locked_character = 0; return; }
    if (cfg.only_when_firing && !held(cfg.fire_key)) return;

    // optional humanization delay — skip send this frame if we're inside the window
    if (cfg.humanize && cfg.input_delay_ms > 0) {
        st.accum_delay_s += dt;
        if (st.accum_delay_s * 1000.f < (float)cfg.input_delay_ms) return;
        st.accum_delay_s = 0.f;
    }

    const float cx = sw * 0.5f;
    const float cy = sh * 0.5f;

    const game::Player* chosen = nullptr;

    // --- aimlock: reuse locked target if still valid ---
    if (cfg.aimlock && st.locked_character) {
        for (auto& pl : players) {
            if (pl.character == st.locked_character) {
                bool dead = (cfg.auto_reset_on_kill && !pl.alive);
                game::Vec3 bone_pos = resolve_bone(p, pl, cfg.bone, cam, sw, sh, local.position);
                float sx, sy;
                bool  on_screen = game::world_to_screen(cam, bone_pos, sw, sh, sx, sy);
                float dx = sx - cx, dy = sy - cy;
                float d  = std::sqrt(dx*dx + dy*dy);
                bool  in_fov = on_screen && d <= cfg.fov;
                if (!dead && in_fov) { chosen = &pl; }
                break;
            }
        }
        if (!chosen) st.locked_character = 0;
    }

    // --- fresh pick if nothing locked ---
    if (!chosen) {
        float best = cfg.fov;
        for (auto& pl : players) {
            if (!pl.alive || !pl.root_part || pl.instance == local.instance) continue;
            if (cfg.team_check && pl.team_ptr != 0 && pl.team_ptr == local.team_ptr) continue;

            game::Vec3 bone_pos = resolve_bone(p, pl, cfg.bone, cam, sw, sh, local.position);
            if (cfg.prediction) {
                bone_pos.x += pl.velocity.x * cfg.pred_strength;
                bone_pos.y += pl.velocity.y * cfg.pred_strength;
                bone_pos.z += pl.velocity.z * cfg.pred_strength;
            }
            float sx, sy;
            if (!game::world_to_screen(cam, bone_pos, sw, sh, sx, sy)) continue;
            float dx = sx - cx, dy = sy - cy;
            float d  = std::sqrt(dx*dx + dy*dy);
            if (d < best) { best = d; chosen = &pl; }
        }
        if (chosen && cfg.aimlock) st.locked_character = chosen->character;
    }

    if (!chosen) return;

    // --- compute and send move for the chosen target ---
    game::Vec3 target = resolve_bone(p, *chosen, cfg.bone, cam, sw, sh, local.position);
    if (cfg.prediction) {
        target.x += chosen->velocity.x * cfg.pred_strength;
        target.y += chosen->velocity.y * cfg.pred_strength;
        target.z += chosen->velocity.z * cfg.pred_strength;
    }
    float sx, sy;
    if (!game::world_to_screen(cam, target, sw, sh, sx, sy)) return;

    float dx = sx - cx, dy = sy - cy;
    float dist = std::sqrt(dx*dx + dy*dy);
    float f    = smoothed_fraction(cfg.smoothing_curve, cfg.smooth, dist);
    float move_x = dx * f;
    float move_y = dy * f;

    if (cfg.humanize) {
        move_x += jitter(st.rng_state, cfg.jitter_px);
        move_y += jitter(st.rng_state, cfg.jitter_px);
    }

    INPUT in{};
    in.type       = INPUT_MOUSE;
    in.mi.dwFlags = MOUSEEVENTF_MOVE;
    in.mi.dx      = (LONG)move_x;
    in.mi.dy      = (LONG)move_y;
    SendInput(1, &in, sizeof(INPUT));

    st.lock_has_target = true;
    st.lock_screen_x   = sx;
    st.lock_screen_y   = sy;
}

void draw_combat_overlay(ImDrawList* dl,
                         const CombatCfg& cfg,
                         const CombatState& st,
                         float sw, float sh) {
    if (!cfg.enabled) return;
    if (cfg.draw_fov)
        dl->AddCircle({sw*0.5f, sh*0.5f}, cfg.fov, pack(cfg.col_fov), 96, 1.5f);

    if (cfg.draw_target_line && st.lock_has_target) {
        ImU32 col = pack(cfg.col_lock);
        ImVec2 c(sw*0.5f, sh*0.5f);
        ImVec2 t(st.lock_screen_x, st.lock_screen_y);
        dl->AddLine(c, t, col, 1.4f);
        dl->AddCircle(t, 6.f, col, 20, 1.8f);
    }
}

} // namespace mod
