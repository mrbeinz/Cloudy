#include "trigger.h"
#include <Windows.h>
#include <cmath>

namespace mod {

static bool key_active(int vk, bool hold) {
    short s = GetAsyncKeyState(vk);
    return hold ? (s & 0x8000) != 0 : (s & 1) != 0;
}

static uint32_t xshift(uint32_t& s) {
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return s;
}

static void send_click(bool down) {
    INPUT in{};
    in.type = INPUT_MOUSE;
    in.mi.dwFlags = down ? MOUSEEVENTF_LEFTDOWN : MOUSEEVENTF_LEFTUP;
    SendInput(1, &in, sizeof(INPUT));
}

static void send_pulse_click() {
    send_click(true);
    Sleep(10);
    send_click(false);
}

void tick_trigger(const TriggerCfg& cfg,
                  TriggerState&     st,
                  const mem::Process& /*p*/,
                  const std::vector<game::Player>& players,
                  const game::Player& local,
                  const game::Camera& cam,
                  float sw, float sh,
                  float dt,
                  float combat_fov,
                  const std::set<std::string>& whitelist,
                  int whitelist_mode) {
    if (!cfg.enabled) {
        if (cfg.held_click) send_click(false);
        st.fire_pending = false;
        st.armed_target_seen = false;
        return;
    }
    if (!key_active(cfg.keybind, cfg.hold_key)) {
        if (cfg.held_click) send_click(false);
        st.fire_pending = false;
        st.armed_target_seen = false;
        return;
    }

    const float cx = sw * 0.5f;
    const float cy = sh * 0.5f;
    const float radius = combat_fov * cfg.fov_scale;

    bool target_in_hit_zone = false;
    for (auto& pl : players) {
        if (!pl.alive || !pl.root_part || pl.instance == local.instance) continue;
        if (cfg.team_check && pl.team_ptr != 0 && pl.team_ptr == local.team_ptr) continue;
        if (cfg.respect_whitelist && !whitelist.empty()) {
            bool listed = whitelist.count(pl.name) > 0;
            // mode 1 = exclude: skip listed. mode 2 = exclusive: only listed.
            if (whitelist_mode == 1 && listed)  continue;
            if (whitelist_mode == 2 && !listed) continue;
        }

        float sx, sy;
        if (!game::world_to_screen(cam, pl.position, sw, sh, sx, sy)) continue;
        float dx = sx - cx, dy = sy - cy;
        float d = std::sqrt(dx*dx + dy*dy);
        if (d <= radius) { target_in_hit_zone = true; break; }
    }

    if (target_in_hit_zone) {
        if (!st.armed_target_seen) {
            // fresh acquisition — arm delay timer
            float jitter = (float)(int32_t)(xshift(st.rng_state) % (uint32_t)(cfg.delay_jitter_ms * 2 + 1))
                           - (float)cfg.delay_jitter_ms;
            float total_ms = (float)cfg.delay_ms + jitter;
            if (total_ms < 0.f) total_ms = 0.f;
            st.arm_timer_s = total_ms / 1000.f;
            st.fire_pending = true;
            st.armed_target_seen = true;
        }
        if (st.fire_pending) {
            st.arm_timer_s -= dt;
            if (st.arm_timer_s <= 0.f) {
                if (cfg.held_click) {
                    send_click(true);
                } else {
                    send_pulse_click();
                }
                st.fire_pending = false;
                if (cfg.burst_mode) {
                    st.armed_target_seen = true; // require fresh acquisition
                }
            }
        }
    } else {
        // target left zone
        if (cfg.held_click) send_click(false);
        st.fire_pending = false;
        st.armed_target_seen = false;
    }
}

} // namespace mod
