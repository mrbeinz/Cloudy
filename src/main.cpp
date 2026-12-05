#include "overlay/dx11.h"
#include "loader/loader.h"
#include "game/roblox.h"
#include "game/entity.h"
#include "game/camera.h"
#include "modules/esp.h"
#include "modules/combat.h"
#include "modules/misc.h"
#include "modules/trigger.h"
#include "updater/updater.h"
#include "core/clog.h"
#include <set>
#include <thread>
#include <atomic>
#include <string>
#include "config/config.h"
#include "ui/theme.h"
#include "ui/ui.h"

#include <imgui.h>
#include <Windows.h>
#include <chrono>
#include <cstdio>
#include <string>

static HWND find_roblox_window() {
    // Prefer title match ("Roblox") — the class name has changed between builds.
    return FindWindowW(nullptr, L"Roblox");
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    clog::init();
    clog::info(std::string("cloudy ") + upd::CLOUDY_VERSION + " starting");

    upd::sweep_old_binary_if_any();

    gfx::Overlay o;
    if (!o.init()) {
        clog::fail("overlay init failed");
        clog::shutdown();
        return 1;
    }
    clog::info("overlay initialized");
    ui::apply_theme();

    upd::UpdateStatus  upd_status;
    std::atomic<bool>  upd_check_running{true};
    std::atomic<bool>  upd_install_running{false};
    auto               last_upd_check = std::chrono::steady_clock::now();

    auto kick_update_check = [&](){
        if (upd_check_running) return;
        upd_check_running = true;
        std::thread([&upd_status, &upd_check_running](){
            upd::UpdateStatus fresh;
            upd::check_for_update_blocking(fresh);
            upd_status = fresh;
            if (fresh.update_avail)
                clog::info("update available: " + fresh.latest_tag);
            else if (fresh.check_failed)
                clog::warn("update check failed: " + fresh.error);
            upd_check_running = false;
        }).detach();
    };
    kick_update_check();

    Config cfg;
    cfg::load("default", cfg);

    Attachment att;
    mod::CombatState  combat_state;
    mod::TriggerState trigger_state;
    bool menu_open   = true;
    bool passthrough = false;
    o.set_click_through(passthrough);

    auto  last    = std::chrono::steady_clock::now();
    float fps     = 0.f;
    int   retry_t = 0;

    uintptr_t players_svc  = 0;
    int       prev_menu_key = cfg.menu_key;
    HWND      roblox_hwnd   = nullptr;
    int       rbx_recheck_t = 0;
    bool      is_visible    = true;
    bool      last_passthrough = passthrough;
    ui::MenuBounds last_bounds;

    while (o.pump()) {
        auto now = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(now - last).count();
        last = now;
        if (dt > 0.f) fps = 0.9f * fps + 0.1f * (1.f / dt);

        // -------- Roblox window tracking --------
        if (!roblox_hwnd || !IsWindow(roblox_hwnd)) {
            if (rbx_recheck_t++ % 60 == 0) roblox_hwnd = find_roblox_window();
        }

        bool should_show = true;
        if (roblox_hwnd && IsWindow(roblox_hwnd)) {
            if (IsIconic(roblox_hwnd)) {
                should_show = false;
            } else {
                RECT r;
                if (GetWindowRect(roblox_hwnd, &r)) {
                    int rw = r.right - r.left;
                    int rh = r.bottom - r.top;
                    if (rw > 100 && rh > 100) {
                        o.move_to(r.left, r.top, rw, rh);
                        o.resize(rw, rh);
                    }
                }
                // Hide Cloudy unless Roblox or Cloudy itself is the active window.
                HWND fg = GetForegroundWindow();
                should_show = (fg == roblox_hwnd || fg == o.hwnd);
            }
        }
        if (should_show != is_visible) {
            o.set_visible(should_show);
            is_visible = should_show;
        }

        // -------- Hotkey + first-run gate --------
        if (!cfg.first_run_bound) {
            if (!menu_open) menu_open = true;
        } else {
            if (prev_menu_key != cfg.menu_key) {
                (void)GetAsyncKeyState(cfg.menu_key);
                prev_menu_key = cfg.menu_key;
            }
            if (GetAsyncKeyState(cfg.menu_key) & 1) {
                menu_open = !menu_open;
            }
        }
        if (GetAsyncKeyState(VK_END) & 1) break;

        // -------- Dynamic input passthrough --------
        // Only capture input when cursor is actually over the menu's rect.
        // Everywhere else on the overlay, input passes straight to Roblox.
        POINT cursor_screen{};
        GetCursorPos(&cursor_screen);
        bool cursor_in_menu = false;
        if (last_bounds.visible && menu_open) {
            // menu bounds are in Cloudy's client coords; Cloudy covers Roblox's
            // rect, so Cloudy-local == screen-local offset by the overlay
            // window position
            POINT local = cursor_screen;
            ScreenToClient(o.hwnd, &local);
            cursor_in_menu =
                local.x >= last_bounds.x &&
                local.x <  last_bounds.x + last_bounds.w &&
                local.y >= last_bounds.y &&
                local.y <  last_bounds.y + last_bounds.h;
        }
        // Also always capture input during first-run bind modal regardless.
        bool want_pass = !cursor_in_menu;
        if (!cfg.first_run_bound) want_pass = false;
        if (!menu_open)             want_pass = true;

        if (want_pass != last_passthrough) {
            o.set_click_through(want_pass);
            last_passthrough = want_pass;
        }

        // -------- Attach / probe / snapshot --------
        if (!att.attached && (retry_t++ % 120 == 0)) {
            bool was = att.attached;
            if (loader::try_attach(att) && !was) {
                clog::info("attached to Roblox PID " + std::to_string(att.proc.pid()));
                players_svc = 0;
            } else if (!att.attached) {
                static std::string last_status;
                if (att.status != last_status) {
                    clog::warn("attach failed: " + att.status);
                    last_status = att.status;
                }
            }
        }
        static bool ever_attached = false;
        if (att.attached) ever_attached = true;
        if (ever_attached && att.attached && !att.proc.alive()) {
            clog::info("Roblox exited, closing Cloudy");
            break;
        }

        // Periodic update re-check every 10 minutes
        auto now_steady = std::chrono::steady_clock::now();
        if (now_steady - last_upd_check > std::chrono::minutes(10)) {
            last_upd_check = now_steady;
            kick_update_check();
        }

        std::vector<game::Player> players;
        game::Player              local;
        game::Camera              cam;

        if (att.attached && att.off.data_model) {
            if (!players_svc)
                players_svc = game::find_service(att.proc, att.off.data_model, "Players");
            if (players_svc) {
                players = game::snapshot_players(att.proc, players_svc);
                local   = game::snapshot_local  (att.proc, players_svc);
            }
            if (att.off.camera) {
                cam = game::read_camera(att.proc, att.off.camera, att.off.visual_engine);
            }

            if (att.off.camera && !off::g_auto.camera_fov_probed) {
                off::probe_camera_fields(att.proc, att.off.camera);
            }
            if (local.instance && !off::g_auto.player_probed) {
                off::probe_player_fields(att.proc, local.instance);
            }
            if (local.character && !off::g_auto.model_probed) {
                off::probe_model_fields(att.proc, local.character);
            }
            if (local.humanoid && !off::g_auto.humanoid_probed) {
                off::probe_humanoid_fields(att.proc, local.humanoid);
            }
            if (local.root_part && !off::g_auto.primitive_probed && att.off.camera) {
                off::probe_primitive_fields(att.proc, local.root_part,
                                            cam.pos.x, cam.pos.y, cam.pos.z);
            }
        }

        Validation v = loader::validate(att, players_svc, local, cam.fov);
        std::string status_str = att.status;
        if (att.attached) {
            if (v.all_ok) status_str = "attached - verified";
            else if (v.first_fail && *v.first_fail) {
                status_str  = "attached - ";
                status_str += v.first_fail;
            }
        }

        // Self-healing: if a probed field is now reported broken by the
        // validator, clear its probe flag so the next frame re-fires.
        // Backoff: cap each field at 3 re-probes — if the same wrong value
        // keeps matching, further resets are futile and only muddy the UI.
        {
            static int humanoid_reprobes = 0;
            static int primitive_reprobes = 0;
            static int camera_reprobes   = 0;
            if (att.attached) {
                if (!v.humanoid_ok  && off::g_auto.humanoid_probed && humanoid_reprobes < 3) {
                    clog::warn("re-probing humanoid (#" + std::to_string(humanoid_reprobes + 1) + ")");
                    off::g_auto.humanoid_probed = false;
                    humanoid_reprobes++;
                }
                if (!v.primitive_ok && off::g_auto.primitive_probed && primitive_reprobes < 3) {
                    clog::warn("re-probing primitive (#" + std::to_string(primitive_reprobes + 1) + ")");
                    off::g_auto.primitive_probed = false;
                    primitive_reprobes++;
                }
                if (!v.camera_ok    && off::g_auto.camera_fov_probed && camera_reprobes < 3) {
                    clog::warn("re-probing camera FOV (#" + std::to_string(camera_reprobes + 1) + ")");
                    off::g_auto.camera_fov_probed = false;
                    camera_reprobes++;
                }
            } else {
                // reset backoff when we lose the attach so a fresh one gets 3 tries
                humanoid_reprobes = primitive_reprobes = camera_reprobes = 0;
            }
        }

        // Full attach reset if we've been "attached" but critically broken
        // for more than 10 seconds — resolve() ran but the data is junk.
        static int bad_attach_frames = 0;
        if (att.attached && !v.all_ok && !v.players_svc_ok) {
            bad_attach_frames++;
            if (bad_attach_frames > 600) {  // ~10s at 60fps
                clog::warn("attach stuck in broken state - full re-resolve");
                att.attached = false;
                att.off      = {};
                off::g_auto  = off::AutoDetected{};
                players_svc  = 0;
                bad_attach_frames = 0;
            }
        } else {
            bad_attach_frames = 0;
        }

        // Log self-test state transitions (not every frame, only transitions)
        {
            static bool last_all_ok = false;
            if (v.all_ok != last_all_ok) {
                if (v.all_ok)
                    clog::info("self-test now ALL PASS");
                else
                    clog::warn(std::string("self-test now failing: ") + (v.first_fail ? v.first_fail : "unknown"));
                last_all_ok = v.all_ok;
            }
        }

        ui::DebugCtx dbg;
        dbg.fps           = fps;
        dbg.fake_dm       = att.off.fake_dm;
        dbg.data_model    = att.off.data_model;
        dbg.workspace     = att.off.workspace;
        dbg.camera        = att.off.camera;
        dbg.visual_engine = att.off.visual_engine;
        dbg.players_svc   = players_svc;
        dbg.local_inst    = local.instance;
        dbg.player_count  = (int)players.size();
        dbg.local_health  = local.health;
        dbg.local_max_hp  = local.max_health;
        dbg.local_pos[0]  = local.position.x;
        dbg.local_pos[1]  = local.position.y;
        dbg.local_pos[2]  = local.position.z;
        dbg.cam_pos[0]    = cam.pos.x;
        dbg.cam_pos[1]    = cam.pos.y;
        dbg.cam_pos[2]    = cam.pos.z;
        dbg.cam_fov       = cam.fov;
        dbg.valid         = v;
        dbg.auto_detected     = off::g_auto.detected;
        dbg.auto_children_ptr = off::g_auto.children_ptr;
        dbg.auto_name_ptr     = off::g_auto.name_ptr;
        dbg.auto_name_off     = off::g_auto.name_offset;
        dbg.auto_matches      = off::g_auto.match_count;
        dbg.probed_player_character = off::g_auto.player_character;
        dbg.probed_player_team      = off::g_auto.player_team;
        dbg.probed_model_primary    = off::g_auto.model_primary_part;
        dbg.probed_humanoid_health  = off::g_auto.humanoid_health;
        dbg.probed_humanoid_max_hp  = off::g_auto.humanoid_max_hp;
        dbg.probed_part_primitive   = off::g_auto.part_primitive;
        dbg.probed_primitive_pos    = off::g_auto.primitive_position;
        dbg.probed_camera_fov       = off::g_auto.camera_fov;
        dbg.probe_player_done       = off::g_auto.player_probed;
        dbg.probe_model_done        = off::g_auto.model_probed;
        dbg.probe_humanoid_done     = off::g_auto.humanoid_probed;
        dbg.probe_primitive_done    = off::g_auto.primitive_probed;
        dbg.probe_camera_done       = off::g_auto.camera_fov_probed;
        dbg.probed_dm_workspace_off = off::g_auto.dm_workspace_off;
        dbg.probed_ws_camera_off    = off::g_auto.ws_camera_off;
        dbg.probed_cam_pos_off      = off::g_auto.camera_position_off;
        dbg.probed_view_matrix_off  = off::g_auto.visual_view_matrix_off;
        dbg.probe_dm_ws_done        = off::g_auto.dm_workspace_probed;
        dbg.probe_ws_cam_done       = off::g_auto.ws_camera_probed;
        dbg.probe_cam_pos_done      = off::g_auto.camera_position_probed;
        dbg.probe_view_matrix_done  = off::g_auto.view_matrix_probed;

        o.begin_frame();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        std::set<std::string> wl_set(cfg.whitelist.begin(), cfg.whitelist.end());

        if (cfg.first_run_bound) {
            mod::draw_esp(dl, cfg.esp, players, local, cam, (float)o.w, (float)o.h);
            mod::tick_combat(cfg.combat, combat_state, att.proc,
                             players, local, cam,
                             (float)o.w, (float)o.h, dt,
                             &wl_set, cfg.whitelist_mode);
            mod::draw_combat_overlay(dl, cfg.combat, combat_state, (float)o.w, (float)o.h);
            mod::tick_trigger(cfg.trigger, trigger_state, att.proc,
                              players, local, cam,
                              (float)o.w, (float)o.h, dt,
                              cfg.combat.fov, wl_set, cfg.whitelist_mode);
            mod::draw_misc(dl, cfg.misc, (float)o.w, (float)o.h, fps);
        }

        // Expose updater state to the UI
        ui::UpdateUI upd_ui;
        upd_ui.update_avail = upd_status.update_avail;
        upd_ui.downloading  = upd_install_running.load();
        upd_ui.check_failed = upd_status.check_failed;
        upd_ui.latest_tag   = upd_status.latest_tag;

        last_bounds = ui::draw_menu(cfg, menu_open, att.attached, status_str.c_str(), dbg,
                                    players, local, upd_ui);

        // If the user clicked install, kick the installer on a background thread.
        if (upd_ui.install_clicked && !upd_install_running) {
            upd_install_running = true;
            clog::info("user accepted update to " + upd_status.latest_tag);
            std::thread([&upd_status, &upd_install_running](){
                bool ok = upd::download_and_self_replace(upd_status);
                upd_install_running = false;
                if (ok && upd_status.download_done) {
                    clog::info("update installed, exiting for restart");
                    clog::shutdown();
                    std::exit(0);
                } else {
                    clog::fail("update install failed: " + upd_status.error);
                }
            }).detach();
        }

        o.end_frame();
    }

    cfg::save("default", cfg);
    clog::info("saved default config, shutting down overlay");
    o.shutdown();
    clog::info("clean exit");
    clog::shutdown();
    return 0;
}
