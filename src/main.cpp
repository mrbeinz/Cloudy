#include "overlay/dx11.h"
#include "loader/loader.h"
#include "game/roblox.h"
#include "game/entity.h"
#include "game/camera.h"
#include "modules/esp.h"
#include "modules/combat.h"
#include "modules/misc.h"
#include "config/config.h"
#include "ui/theme.h"
#include "ui/ui.h"

#include <imgui.h>
#include <Windows.h>
#include <chrono>

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    gfx::Overlay o;
    if (!o.init()) return 1;
    ui::apply_theme();

    Config cfg;
    cfg::load("default", cfg);

    Attachment att;
    bool  menu_open    = true;
    bool  passthrough  = false;
    o.set_click_through(passthrough);

    auto  last    = std::chrono::steady_clock::now();
    float fps     = 0.f;
    int   retry_t = 0;

    uintptr_t players_svc = 0;

    while (o.pump()) {
        auto now = std::chrono::steady_clock::now();
        float dt = std::chrono::duration<float>(now - last).count();
        last = now;
        if (dt > 0.f) fps = 0.9f * fps + 0.1f * (1.f / dt);

        if (GetAsyncKeyState(VK_INSERT) & 1) {
            menu_open   = !menu_open;
            passthrough = !menu_open;
            o.set_click_through(passthrough);
        }
        if (GetAsyncKeyState(VK_END) & 1) break;

        if (!att.attached && (retry_t++ % 120 == 0)) {
            loader::try_attach(att);
            players_svc = 0;
        }
        if (att.attached && !att.proc.alive()) {
            att.attached = false;
            att.status   = "lost process";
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
        }

        o.begin_frame();
        ImDrawList* dl = ImGui::GetWindowDrawList();

        mod::draw_esp(dl, cfg.esp, players, local, cam, (float)o.w, (float)o.h);
        mod::tick_combat(cfg.combat, players, local, cam, (float)o.w, (float)o.h);
        mod::draw_combat_overlay(dl, cfg.combat, (float)o.w, (float)o.h);
        mod::draw_misc(dl, cfg.misc, (float)o.w, (float)o.h, fps);

        ui::draw_menu(cfg, menu_open, att.attached, att.status.c_str(), (int)players.size());

        o.end_frame();
    }

    cfg::save("default", cfg);
    o.shutdown();
    return 0;
}
