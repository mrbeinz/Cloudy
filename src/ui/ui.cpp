#include "ui.h"
#include "theme.h"
#include "widgets.h"
#include "updater/updater.h"
#include <imgui.h>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace ui {

enum Tab { TAB_COMBAT, TAB_ESP, TAB_PLAYERS, TAB_MISC, TAB_DEBUG, TAB_CONFIG };

static bool in_whitelist(const std::vector<std::string>& wl, const std::string& name) {
    for (auto& s : wl) if (s == name) return true;
    return false;
}

static void whitelist_add(std::vector<std::string>& wl, const std::string& name) {
    if (name.empty()) return;
    if (!in_whitelist(wl, name)) wl.push_back(name);
}

static void whitelist_remove(std::vector<std::string>& wl, const std::string& name) {
    for (auto it = wl.begin(); it != wl.end(); ++it) {
        if (*it == name) { wl.erase(it); return; }
    }
}
static int  g_tab = TAB_COMBAT;
static char g_profile[64] = "default";

// ---------- small helpers ----------

static void draw_cloud(ImDrawList* dl, ImVec2 c, float s, ImU32 col) {
    dl->AddCircleFilled(ImVec2(c.x - s*0.6f, c.y + s*0.1f),  s*0.45f, col, 24);
    dl->AddCircleFilled(ImVec2(c.x,          c.y - s*0.1f),  s*0.55f, col, 24);
    dl->AddCircleFilled(ImVec2(c.x + s*0.6f, c.y + s*0.05f), s*0.48f, col, 24);
    dl->AddRectFilled(
        ImVec2(c.x - s*0.7f, c.y + s*0.1f),
        ImVec2(c.x + s*0.7f, c.y + s*0.45f), col);
}

static void sky_banner(ImDrawList* dl, ImVec2 pos, float width, float height) {
    dl->AddRectFilledMultiColor(
        pos, ImVec2(pos.x + width, pos.y + height),
        IM_COL32(140, 195, 245, 255),
        IM_COL32(195, 220, 250, 255),
        IM_COL32(220, 235, 250, 255),
        IM_COL32(170, 210, 245, 255));

    float t = (float)ImGui::GetTime();
    auto drift = [&](float speed, float off, float y, float r, int a){
        float x = std::fmod(t * speed + off, width + 200.f) - 100.f;
        draw_cloud(dl, ImVec2(pos.x + x, pos.y + y), r, IM_COL32(255,255,255,a));
    };
    drift( 8.f,   0.f, height * 0.35f, 14.f, 170);
    drift( 5.f, 120.f, height * 0.65f, 10.f, 120);
    drift(11.f,  60.f, height * 0.25f, 12.f, 150);
}

static void info_chip(ImDrawList* dl, ImVec2 pos, const char* label, const char* value, ImU32 accent) {
    auto lts = ImGui::CalcTextSize(label);
    auto vts = ImGui::CalcTextSize(value);
    float w = lts.x + vts.x + 28.f;
    float h = 22.f;
    ImVec2 br(pos.x + w, pos.y + h);
    dl->AddRectFilled(pos, br, IM_COL32(255, 255, 255, 230), 6.f);
    dl->AddRect     (pos, br, IM_COL32(140, 180, 230, 150), 6.f, 0, 1.f);
    dl->AddCircleFilled(ImVec2(pos.x + 10, pos.y + h*0.5f), 3.f, accent, 16);
    dl->AddText(ImVec2(pos.x + 18, pos.y + 4),
        IM_COL32(100, 125, 160, 255), label);
    dl->AddText(ImVec2(pos.x + 18 + lts.x + 6, pos.y + 4),
        IM_COL32(20, 40, 80, 255), value);
}

static void header(ImVec2 pos, ImVec2 sz, bool attached, const char* status, const DebugCtx& dbg) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    sky_banner(dl, pos, sz.x, 76.f);

    draw_cloud(dl, ImVec2(pos.x + 36, pos.y + 32), 14.f, IM_COL32(255,255,255,235));
    dl->AddText(ImVec2(pos.x + 68, pos.y + 14),
        IM_COL32(25, 45, 90, 255), "Cloudy");
    dl->AddText(ImVec2(pos.x + 68, pos.y + 34),
        IM_COL32(70, 100, 150, 220), "roblox overlay  \xc2\xb7  by mrbeinz");

    // live info chips row
    char fps_v[16], pl_v[16], hp_v[32];
    std::snprintf(fps_v, sizeof(fps_v), "%.0f", dbg.fps);
    std::snprintf(pl_v,  sizeof(pl_v),  "%d",   dbg.player_count);
    std::snprintf(hp_v,  sizeof(hp_v),  "%.0f / %.0f", dbg.local_health, dbg.local_max_hp);

    float chip_x = pos.x + 220.f;
    float chip_y = pos.y + 26.f;

    info_chip(dl, ImVec2(chip_x, chip_y), "FPS", fps_v, IM_COL32(120,180,245,255));
    auto l1 = ImGui::CalcTextSize("FPS");  auto v1 = ImGui::CalcTextSize(fps_v);
    chip_x += l1.x + v1.x + 28.f + 8.f;
    info_chip(dl, ImVec2(chip_x, chip_y), "Players", pl_v, IM_COL32(170,210,250,255));
    auto l2 = ImGui::CalcTextSize("Players"); auto v2 = ImGui::CalcTextSize(pl_v);
    chip_x += l2.x + v2.x + 28.f + 8.f;
    info_chip(dl, ImVec2(chip_x, chip_y), "HP", hp_v, IM_COL32(90, 200, 140, 255));

    // status pill
    char buf[96];
    std::snprintf(buf, sizeof(buf), "%s", status);
    ImU32 pill_a = attached ? IM_COL32(170, 230, 190, 255) : IM_COL32(250, 200, 200, 255);
    ImU32 pill_b = attached ? IM_COL32(120, 200, 150, 255) : IM_COL32(240, 160, 160, 255);
    ImU32 pill_t = attached ? IM_COL32( 20,  70,  40, 255) : IM_COL32( 90,  25,  25, 255);
    auto ts = ImGui::CalcTextSize(buf);
    ImVec2 pt(pos.x + sz.x - ts.x - 32, pos.y + 54);
    ImVec2 pb(pos.x + sz.x - 14,        pos.y + 54 + ts.y + 10);
    dl->AddRectFilledMultiColor(pt, pb, pill_a, pill_b, pill_b, pill_a);
    dl->AddText(ImVec2(pt.x + 10, pt.y + 5), pill_t, buf);
}

// ---------- tabs rendered as card stacks ----------

static void tab_combat(Config& c) {
    card_begin("Aim Engine", "Hold your keybind to engage. FOV picks targets inside the circle.");
    pill_toggle   ("Enable",                  &c.combat.enabled);
    pill_toggle   ("Hold key (off = toggle)", &c.combat.hold_key);
    labeled_kbd   ("Aim keybind",             &c.combat.keybind,  true);
    labeled_slider("FOV",                     &c.combat.fov,    10.f, 500.f, "%.0f");
    labeled_slider("Smoothing",               &c.combat.smooth,  1.f,  25.f);
    const char* curves[] = { "linear", "ease-out" };
    labeled_combo ("Smoothing curve",         &c.combat.smoothing_curve, curves, 2);
    const char* bones[] = { "root", "head", "torso", "nearest" };
    labeled_combo ("Bone priority",           &c.combat.bone,            bones,  4);
    card_end();

    card_begin("Aim Lock", "Hold a single target until dead or out of FOV.");
    pill_toggle("Stick to target",     &c.combat.aimlock);
    pill_toggle("Auto-reset on kill",  &c.combat.auto_reset_on_kill);
    pill_toggle("Team check",          &c.combat.team_check);
    card_end();

    card_begin("Fire Gate", "Only aim while you are actively firing.");
    pill_toggle ("Only when firing", &c.combat.only_when_firing);
    labeled_kbd ("Fire keybind",     &c.combat.fire_key, true);
    card_end();

    card_begin("Humanization", "Jitter + input delay to defeat cursor-trace heuristics.");
    pill_toggle      ("Enable",            &c.combat.humanize);
    labeled_slider   ("Jitter (px)",       &c.combat.jitter_px,      0.f,  5.f, "%.1f");
    labeled_slider_i ("Input delay (ms)",  &c.combat.input_delay_ms, 0,   30);
    card_end();

    card_begin("Prediction", "Lead targets by their velocity vector.");
    pill_toggle   ("Enable prediction", &c.combat.prediction);
    const char* pmodes[] = { "linear", "arc (ballistic)" };
    labeled_combo ("Mode",              &c.combat.prediction_mode, pmodes, 2);
    labeled_slider("Strength (linear)", &c.combat.pred_strength, 0.f, 0.5f);
    labeled_slider("Projectile speed",  &c.combat.projectile_speed, 50.f, 5000.f, "%.0f");
    labeled_slider("Gravity",           &c.combat.projectile_grav,  0.f, 500.f,  "%.1f");
    card_end();

    card_begin("Bone Fallback", "If primary bone is off-screen, cascade head -> torso -> root.");
    pill_toggle("Multi-bone fallback",  &c.combat.multi_bone_fallback);
    card_end();

    card_begin("Triggerbot", "Auto-click when a target lands inside your crosshair zone.");
    pill_toggle     ("Enable",                  &c.trigger.enabled);
    pill_toggle     ("Hold key (off = toggle)", &c.trigger.hold_key);
    labeled_kbd     ("Trigger keybind",         &c.trigger.keybind, true);
    labeled_slider  ("Hit zone (x combat FOV)", &c.trigger.fov_scale,       0.02f, 1.0f, "%.2f");
    labeled_slider_i("Delay (ms)",              &c.trigger.delay_ms,        0, 500);
    labeled_slider_i("Delay jitter (ms)",       &c.trigger.delay_jitter_ms, 0, 200);
    pill_toggle     ("Team check",              &c.trigger.team_check);
    pill_toggle     ("Respect whitelist",       &c.trigger.respect_whitelist);
    pill_toggle     ("Hold click (auto-spray)", &c.trigger.held_click);
    pill_toggle     ("Burst mode",              &c.trigger.burst_mode);
    card_end();

    card_begin("Visuals", "What draws on screen for combat.");
    pill_toggle  ("Draw FOV circle",  &c.combat.draw_fov);
    pill_toggle  ("Draw target line", &c.combat.draw_target_line);
    labeled_color4("FOV color",       c.combat.col_fov);
    labeled_color4("Lock color",      c.combat.col_lock);
    card_end();
}

static void tab_esp(Config& c) {
    card_begin("World ESP", "Draw players through walls with box + name + distance.");
    pill_toggle   ("Enable",         &c.esp.enabled);
    pill_toggle   ("Box",            &c.esp.box);
    pill_toggle   ("Name",           &c.esp.name);
    pill_toggle   ("Health bar",     &c.esp.health_bar);
    pill_toggle   ("Distance",       &c.esp.distance);
    pill_toggle   ("Tracer",         &c.esp.tracer);
    pill_toggle   ("Team check",     &c.esp.team_check);
    labeled_slider("Max distance",   &c.esp.max_dist,  100.f, 5000.f, "%.0f");
    labeled_slider("Box thickness",  &c.esp.box_thick,   0.5f,   3.f);
    card_end();

    card_begin("Colors", "Team-aware tint for drawn elements.");
    labeled_color4("Enemy", c.esp.col_enemy);
    labeled_color4("Ally",  c.esp.col_ally);
    labeled_color4("Text",  c.esp.col_text);
    card_end();
}

static void tab_players(Config& c, const std::vector<game::Player>& players, const game::Player& local) {
    card_begin("Whitelist mode", "Choose how the saved list behaves for aim + trigger.");
    const char* modes[] = { "Disabled", "Exclude (friends)", "Exclusive (only target listed)" };
    labeled_combo("Mode", &c.whitelist_mode, modes, 3);
    card_end();

    card_begin("Players in server", "Right side: + add to whitelist, x remove.");
    if (players.empty()) {
        help_text("No players snapshot yet - join a game and make sure Self-test passes.");
    } else {
        // Table headers
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(110, 135, 175, 255));
        ImGui::Text("%-24s %-8s %-10s %-10s", "Name", "Team?", "HP", "Dist");
        ImGui::PopStyleColor();
        ImGui::Separator();

        for (auto& pl : players) {
            if (pl.instance == local.instance) continue;
            bool is_friend = (pl.team_ptr != 0 && pl.team_ptr == local.team_ptr);
            float dx = pl.position.x - local.position.x;
            float dy = pl.position.y - local.position.y;
            float dz = pl.position.z - local.position.z;
            float dist = std::sqrt(dx*dx + dy*dy + dz*dz);

            char line[128];
            std::snprintf(line, sizeof(line),
                "%-24s %-8s %-10.0f %-10.1f",
                pl.name.empty() ? "(unnamed)" : pl.name.c_str(),
                is_friend ? "ally" : "enemy",
                pl.health,
                dist);

            ImU32 col = pl.alive ? (is_friend ? IM_COL32(40, 110, 180, 255)
                                              : IM_COL32(30, 50, 90, 255))
                                 : IM_COL32(150, 60, 60, 255);
            ImGui::PushStyleColor(ImGuiCol_Text, col);
            ImGui::TextUnformatted(line);
            ImGui::PopStyleColor();

            // Add/remove whitelist buttons
            ImGui::SameLine(ImGui::GetContentRegionAvail().x + ImGui::GetCursorPosX() - 72);
            ImGui::PushID(pl.name.c_str());
            bool listed = in_whitelist(c.whitelist, pl.name);
            if (listed) {
                ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(220, 150, 150, 255));
                if (ImGui::SmallButton("remove")) whitelist_remove(c.whitelist, pl.name);
                ImGui::PopStyleColor();
            } else {
                ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(170, 210, 250, 255));
                if (ImGui::SmallButton("whitelist")) whitelist_add(c.whitelist, pl.name);
                ImGui::PopStyleColor();
            }
            ImGui::PopID();
        }
    }
    card_end();

    card_begin("Saved whitelist", "Names in your whitelist, persisted in your config profile.");
    if (c.whitelist.empty()) {
        help_text("Whitelist is empty. Click 'whitelist' next to any player above to add them.");
    } else {
        for (size_t i = 0; i < c.whitelist.size(); ++i) {
            ImGui::PushID((int)i);
            ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 100, 255));
            ImGui::TextUnformatted(c.whitelist[i].c_str());
            ImGui::PopStyleColor();
            ImGui::SameLine(ImGui::GetContentRegionAvail().x + ImGui::GetCursorPosX() - 56);
            if (ImGui::SmallButton("remove")) {
                c.whitelist.erase(c.whitelist.begin() + (long)i);
                ImGui::PopID();
                break;
            }
            ImGui::PopID();
        }
    }
    card_end();
}

static void tab_misc(Config& c) {
    card_begin("Menu", "Toggle key, kept in your profile.");
    labeled_kbd("Menu toggle", &c.menu_key);
    help_text("Press this key in-game to show / hide Cloudy.");
    card_end();

    card_begin("Overlay", "On-screen chrome + crosshair.");
    pill_toggle     ("Watermark",         &c.misc.watermark);
    pill_toggle     ("Show FPS",          &c.misc.show_fps);
    pill_toggle     ("Crosshair",         &c.misc.crosshair);
    labeled_slider_i("Crosshair style",   &c.misc.cross_style, 0, 2);
    labeled_slider  ("Crosshair size",    &c.misc.cross_sz,    2.f, 24.f, "%.0f");
    labeled_color4  ("Crosshair color",   c.misc.col_cross);
    card_end();

    card_begin("Watermark tag", "Shown in the floating watermark.");
    static char tag_buf[64] = {0};
    if (tag_buf[0] == 0) {
        std::strncpy(tag_buf, c.misc.tag.c_str(), sizeof(tag_buf) - 1);
    }
    ImGui::SetNextItemWidth(-1);
    if (ImGui::InputText("##tag", tag_buf, sizeof(tag_buf))) {
        c.misc.tag = tag_buf;
    }
    card_end();
}

static void draw_check(const char* label, bool ok, const char* note = nullptr) {
    ImU32 col = ok ? IM_COL32(20, 130, 60, 255) : IM_COL32(170, 40, 40, 255);
    const char* mark = ok ? "[OK]" : "[FAIL]";
    ImGui::PushStyleColor(ImGuiCol_Text, col);
    ImGui::TextUnformatted(mark);
    ImGui::PopStyleColor();
    ImGui::SameLine(80);
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 100, 255));
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();
    if (note && *note) {
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(118, 138, 170, 255));
        ImGui::Text("- %s", note);
        ImGui::PopStyleColor();
    }
}

static void row_hex(const char* label, uintptr_t v) {
    char buf[64];
    if (v) std::snprintf(buf, sizeof(buf), "0x%016llX", (unsigned long long)v);
    else   std::snprintf(buf, sizeof(buf), "(zero - resolve failed)");
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 100, 255));
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();
    ImGui::SameLine(190);
    ImU32 col = v ? IM_COL32(20, 100, 50, 255) : IM_COL32(170, 40, 40, 255);
    ImGui::PushStyleColor(ImGuiCol_Text, col);
    ImGui::TextUnformatted(buf);
    ImGui::PopStyleColor();
}

static void row_f3(const char* label, const float v[3]) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "%.2f, %.2f, %.2f", v[0], v[1], v[2]);
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 100, 255));
    ImGui::TextUnformatted(label);
    ImGui::PopStyleColor();
    ImGui::SameLine(190);
    ImGui::TextUnformatted(buf);
}

static void tab_debug(const DebugCtx& d) {
    card_begin("Self-test", "Every field Cloudy depends on, verified live.");
    const auto& v = d.valid;
    draw_check("Pointer chain resolved (RVA -> DataModel)", v.ptr_resolved);
    draw_check("Players service found",                    v.players_svc_ok);
    draw_check("LocalPlayer found",                        v.local_found);
    draw_check("Character present (join a game)",          v.char_found);
    draw_check("Humanoid offsets readable",                v.humanoid_ok);
    draw_check("BasePart / Primitive offsets readable",    v.primitive_ok);
    draw_check("Camera FOV offset readable",               v.camera_ok);

    ImGui::Dummy(ImVec2(0, 6));
    ImU32 verdict_col = v.all_ok ? IM_COL32(20, 130, 60, 255) : IM_COL32(170, 60, 40, 255);
    ImGui::PushStyleColor(ImGuiCol_Text, verdict_col);
    if (v.all_ok)
        ImGui::TextUnformatted("ALL CHECKS PASS");
    else
        ImGui::Text("FIRST FAILURE: %s", v.first_fail);
    ImGui::PopStyleColor();
    card_end();

    card_begin("Auto-detected layout", "What the wide probe picked for Instance layout.");
    char ad[192];
    if (d.auto_detected) {
        std::snprintf(ad, sizeof(ad),
            "Children: %s @ 0x%X\nName: %s @ 0x%X\nService matches: %d",
            d.auto_children_ptr ? "ptr-to-vec" : "embedded",
            (unsigned)off::g_auto.children_offset,
            d.auto_name_ptr     ? "pointer"    : "embedded",
            (unsigned)d.auto_name_off,
            d.auto_matches);
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(20, 100, 50, 255));
    } else {
        std::snprintf(ad, sizeof(ad), "detection found no matches - using defaults");
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(170, 60, 40, 255));
    }
    ImGui::TextUnformatted(ad);
    ImGui::PopStyleColor();
    card_end();

    card_begin("Probed pointer-chain offsets", "DataModel/Workspace/Camera plumbing, auto-tuned at attach.");
    auto chain_row = [](const char* label, uintptr_t v, bool done){
        ImU32 col = done ? IM_COL32(20, 100, 50, 255) : IM_COL32(170, 60, 40, 255);
        const char* mark = done ? "[PROBED]" : "[pending]";
        ImGui::PushStyleColor(ImGuiCol_Text, col);
        ImGui::TextUnformatted(mark);
        ImGui::PopStyleColor();
        ImGui::SameLine(95);
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 100, 255));
        ImGui::Text("%s = 0x%03X", label, (unsigned)v);
        ImGui::PopStyleColor();
    };
    chain_row("DataModel.Workspace",         d.probed_dm_workspace_off, d.probe_dm_ws_done);
    chain_row("Workspace.CurrentCamera",     d.probed_ws_camera_off,    d.probe_ws_cam_done);
    chain_row("Camera.Position",             d.probed_cam_pos_off,      d.probe_cam_pos_done);
    chain_row("VisualEngine.ViewMatrix",     d.probed_view_matrix_off,  d.probe_view_matrix_done);
    card_end();

    card_begin("Probed entity offsets", "Fields auto-tuned once their target was first readable.");
    auto probe_row = [](const char* label, uintptr_t v, bool done){
        ImU32 col = done ? IM_COL32(20, 100, 50, 255) : IM_COL32(170, 60, 40, 255);
        const char* mark = done ? "[PROBED]" : "[pending]";
        ImGui::PushStyleColor(ImGuiCol_Text, col);
        ImGui::TextUnformatted(mark);
        ImGui::PopStyleColor();
        ImGui::SameLine(95);
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 100, 255));
        ImGui::Text("%s = 0x%03X", label, (unsigned)v);
        ImGui::PopStyleColor();
    };
    probe_row("Player.Character",     d.probed_player_character, d.probe_player_done);
    probe_row("Player.Team",          d.probed_player_team,      d.probe_player_done);
    probe_row("Model.PrimaryPart",    d.probed_model_primary,    d.probe_model_done);
    probe_row("Humanoid.Health",      d.probed_humanoid_health,  d.probe_humanoid_done);
    probe_row("Humanoid.MaxHealth",   d.probed_humanoid_max_hp,  d.probe_humanoid_done);
    probe_row("BasePart.Primitive",   d.probed_part_primitive,   d.probe_primitive_done);
    probe_row("Primitive.Position",   d.probed_primitive_pos,    d.probe_primitive_done);
    probe_row("Camera.FOV",           d.probed_camera_fov,       d.probe_camera_done);
    card_end();

    card_begin("Resolved pointers", "Raw addresses of every Roblox object Cloudy tracks.");
    row_hex("FakeDataModel:", d.fake_dm);
    row_hex("DataModel:",     d.data_model);
    row_hex("Workspace:",     d.workspace);
    row_hex("Camera:",        d.camera);
    row_hex("VisualEngine:",  d.visual_engine);
    row_hex("Players svc:",   d.players_svc);
    row_hex("LocalPlayer:",   d.local_inst);
    card_end();

    card_begin("Live readout", "What Cloudy sees for you right now.");
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%d", d.player_count);
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 100, 255));
    ImGui::TextUnformatted("Players found:");
    ImGui::PopStyleColor();
    ImGui::SameLine(190);
    ImGui::TextUnformatted(buf);
    std::snprintf(buf, sizeof(buf), "%.1f / %.1f", d.local_health, d.local_max_hp);
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 100, 255));
    ImGui::TextUnformatted("Local HP:");
    ImGui::PopStyleColor();
    ImGui::SameLine(190);
    ImGui::TextUnformatted(buf);
    row_f3("Local position:",  d.local_pos);
    row_f3("Camera position:", d.cam_pos);
    std::snprintf(buf, sizeof(buf), "%.1f", d.cam_fov);
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 100, 255));
    ImGui::TextUnformatted("Camera FOV:");
    ImGui::PopStyleColor();
    ImGui::SameLine(190);
    ImGui::TextUnformatted(buf);
    card_end();
}

static void tab_config(Config& c) {
    card_begin("Profiles", "Save, load and manage your settings presets.");
    ImGui::SetNextItemWidth(-120);
    ImGui::InputText("##pname", g_profile, sizeof(g_profile));
    ImGui::SameLine();
    if (ImGui::Button("save",   ImVec2(32, 24))) cfg::save  (g_profile, c);
    ImGui::SameLine();
    if (ImGui::Button("load",   ImVec2(32, 24))) cfg::load  (g_profile, c);
    ImGui::SameLine();
    if (ImGui::Button("delete", ImVec2(42, 24))) cfg::remove(g_profile);

    ImGui::Dummy(ImVec2(0, 8));
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(110, 135, 175, 255));
    ImGui::TextUnformatted("Stored profiles");
    ImGui::PopStyleColor();
    ImGui::BeginChild("profiles_list", ImVec2(0, 160), true);
    for (auto& p : cfg::list_profiles()) {
        if (ImGui::Selectable(p.c_str())) {
            std::strncpy(g_profile, p.c_str(), sizeof(g_profile) - 1);
            g_profile[sizeof(g_profile) - 1] = '\0';
        }
    }
    ImGui::EndChild();
    card_end();

    card_begin("Hotkeys", "What Cloudy listens for.");
    help_text("The menu toggle lives in Misc.   END exits Cloudy at any time.");
    card_end();
}

// ---------- first-run window ----------

static void first_run_window(Config& c) {
    ImGuiViewport* vp = ImGui::GetMainViewport();
    ImVec2 size(540, 300);
    ImGui::SetNextWindowPos(ImVec2(vp->Size.x * 0.5f, vp->Size.y * 0.5f),
                            ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(size);

    bool open = true;
    ImGui::Begin("##first_run", &open,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove     | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings);

    ImVec2 wp = ImGui::GetWindowPos();
    ImVec2 ws = ImGui::GetWindowSize();
    ImDrawList* dl = ImGui::GetWindowDrawList();
    sky_banner(dl, wp, ws.x, 64.f);
    draw_cloud(dl, ImVec2(wp.x + 32, wp.y + 32), 16.f, IM_COL32(255,255,255,235));
    dl->AddText(ImVec2(wp.x + 66, wp.y + 16),
        IM_COL32(25, 45, 90, 255), "Welcome to Cloudy");
    dl->AddText(ImVec2(wp.x + 66, wp.y + 40),
        IM_COL32(70, 100, 150, 230), "by mrbeinz \xc2\xb7 first-time setup \xc2\xb7 one step");

    ImGui::Dummy(ImVec2(0, 56));
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(40, 60, 110, 255));
    ImGui::TextWrapped("Bind a key to show and hide the menu.");
    ImGui::PopStyleColor();

    ImGui::Dummy(ImVec2(0, 6));
    help_text("Click the button below, then press any key on your keyboard. "
              "Pick something that won't collide with your game's keybinds "
              "(F6, F8, Insert, ` or - all work well).");
    ImGui::Dummy(ImVec2(0, 14));

    if (keybind_capture("menu toggle", &c.menu_key, 200.f)) {
        c.first_run_bound = true;
        cfg::save("default", c);
    }

    ImGui::Dummy(ImVec2(0, 14));
    char line[128];
    std::snprintf(line, sizeof(line), "Current bind: %s", vk_name(c.menu_key).c_str());
    ImGui::TextDisabled("%s", line);

    ImGui::End();
}

// ---------- main draw ----------

MenuBounds draw_menu(Config& c, bool& open, bool attached, const char* status,
                     const DebugCtx& dbg,
                     const std::vector<game::Player>& players,
                     const game::Player& local,
                     UpdateUI& upd) {
    MenuBounds mb;
    if (!c.first_run_bound) {
        first_run_window(c);
        ImGuiViewport* vp = ImGui::GetMainViewport();
        mb.w = 540; mb.h = 300;
        mb.x = vp->Size.x * 0.5f - mb.w * 0.5f;
        mb.y = vp->Size.y * 0.5f - mb.h * 0.5f;
        mb.visible = true;
        return mb;
    }
    if (!open) return mb;

    ImGui::SetNextWindowSize(ImVec2(940, 600), ImGuiCond_FirstUseEver);
    ImGui::Begin("##cloudy_main", &open,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar);

    ImVec2 wp = ImGui::GetWindowPos();
    ImVec2 ws = ImGui::GetWindowSize();
    mb.x = wp.x; mb.y = wp.y; mb.w = ws.x; mb.h = ws.y; mb.visible = true;

    header(wp, ws, attached, status, dbg);
    ImGui::Dummy(ImVec2(0, 96));

    // Sidebar
    ImGui::BeginChild("sidebar", ImVec2(168, 0), false);
        ImGui::Dummy(ImVec2(0, 6));
        if (sidebar_tab("Combat",  ICON_COMBAT, g_tab == TAB_COMBAT)) g_tab = TAB_COMBAT;
        ImGui::Dummy(ImVec2(0, 4));
        if (sidebar_tab("ESP",     ICON_ESP,    g_tab == TAB_ESP))    g_tab = TAB_ESP;
        ImGui::Dummy(ImVec2(0, 4));
        if (sidebar_tab("Players", ICON_ESP,    g_tab == TAB_PLAYERS))g_tab = TAB_PLAYERS;
        ImGui::Dummy(ImVec2(0, 4));
        if (sidebar_tab("Misc",    ICON_MISC,   g_tab == TAB_MISC))   g_tab = TAB_MISC;
        ImGui::Dummy(ImVec2(0, 4));
        if (sidebar_tab("Debug",   ICON_DEBUG,  g_tab == TAB_DEBUG))  g_tab = TAB_DEBUG;
        ImGui::Dummy(ImVec2(0, 4));
        if (sidebar_tab("Configs", ICON_CONFIG, g_tab == TAB_CONFIG)) g_tab = TAB_CONFIG;

        // footer with version + update chip
        float footer_h = upd.update_avail ? 86.f : 36.f;
        float remaining = ImGui::GetContentRegionAvail().y - footer_h;
        if (remaining > 0) ImGui::Dummy(ImVec2(0, remaining));
        ImGui::Separator();
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(110, 135, 175, 255));
        char ver_line[64];
        std::snprintf(ver_line, sizeof(ver_line), "%s \xc2\xb7 by mrbeinz", upd::CLOUDY_VERSION);
        ImGui::TextUnformatted(ver_line);
        ImGui::PopStyleColor();
        if (upd.update_avail) {
            ImGui::Dummy(ImVec2(0, 4));
            ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(25, 90, 50, 255));
            ImGui::Text("New: %s", upd.latest_tag.c_str());
            ImGui::PopStyleColor();
            ImGui::PushStyleColor(ImGuiCol_Button,         IM_COL32(170, 230, 190, 255));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered,  IM_COL32(190, 240, 210, 255));
            const char* lbl = upd.downloading ? "installing..." : "install update";
            if (ImGui::Button(lbl, ImVec2(148, 24)) && !upd.downloading) {
                upd.install_clicked = true;
            }
            ImGui::PopStyleColor(2);
        } else if (upd.check_failed) {
            ImGui::Dummy(ImVec2(0, 4));
            ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(170, 60, 40, 255));
            ImGui::TextUnformatted("update check offline");
            ImGui::PopStyleColor();
        }
    ImGui::EndChild();

    ImGui::SameLine();

    // Content pane
    ImGui::PushStyleColor(ImGuiCol_ChildBg, IM_COL32(242, 247, 253, 180));
    ImGui::BeginChild("content", ImVec2(0, 0), false);
        ImGui::Dummy(ImVec2(0, 4));
        switch (g_tab) {
            case TAB_COMBAT:  tab_combat(c);                       break;
            case TAB_ESP:     tab_esp(c);                          break;
            case TAB_PLAYERS: tab_players(c, players, local);      break;
            case TAB_MISC:    tab_misc(c);                         break;
            case TAB_DEBUG:   tab_debug(dbg);                      break;
            case TAB_CONFIG:  tab_config(c);                       break;
        }
    ImGui::EndChild();
    ImGui::PopStyleColor();

    ImGui::End();
    return mb;
}

} // namespace ui
