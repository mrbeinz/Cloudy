#include "ui.h"
#include "theme.h"
#include "widgets.h"
#include <imgui.h>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace ui {

enum Tab { TAB_COMBAT, TAB_ESP, TAB_MISC, TAB_DEBUG, TAB_CONFIG };
static int  g_tab = TAB_COMBAT;
static char g_profile[64] = "default";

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
    float w = lts.x + vts.x + 24.f;
    float h = 22.f;
    ImVec2 br(pos.x + w, pos.y + h);
    dl->AddRectFilled(pos, br, IM_COL32(255, 255, 255, 220), 6.f);
    dl->AddRect     (pos, br, IM_COL32(140, 180, 230, 150), 6.f, 0, 1.f);
    // accent dot
    dl->AddCircleFilled(ImVec2(pos.x + 8, pos.y + h*0.5f), 3.f, accent, 16);
    dl->AddText(ImVec2(pos.x + 15, pos.y + 4),
        IM_COL32(100, 120, 150, 255), label);
    dl->AddText(ImVec2(pos.x + 15 + lts.x + 4, pos.y + 4),
        IM_COL32(20, 40, 80, 255), value);
}

static void header(ImVec2 pos, ImVec2 sz, bool attached, const char* status, const DebugCtx& dbg) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    sky_banner(dl, pos, sz.x, 72.f);

    draw_cloud(dl, ImVec2(pos.x + 36, pos.y + 30), 14.f, IM_COL32(255,255,255,235));
    dl->AddText(ImVec2(pos.x + 68, pos.y + 12),
        IM_COL32(25, 45, 90, 255), "Cloudy");
    dl->AddText(ImVec2(pos.x + 68, pos.y + 32),
        IM_COL32(70, 100, 150, 220), "roblox overlay  \xc2\xb7  by mrbeinz");

    // live info chips row (bottom of the header strip)
    char fps_v[16], pl_v[16], hp_v[32];
    std::snprintf(fps_v, sizeof(fps_v), "%.0f", dbg.fps);
    std::snprintf(pl_v,  sizeof(pl_v),  "%d",   dbg.player_count);
    std::snprintf(hp_v,  sizeof(hp_v),  "%.0f / %.0f", dbg.local_health, dbg.local_max_hp);

    float chip_y = pos.y + sz.y /* viewport */;
    // place chips UNDER the banner
    chip_y = pos.y + 84.f;
    float chip_x = pos.x + 20.f;
    ImVec2 c1(chip_x,          chip_y);
    info_chip(dl, c1, "FPS",     fps_v, IM_COL32(120,180,245,255));
    auto lts1 = ImGui::CalcTextSize("FPS") ;
    auto vts1 = ImGui::CalcTextSize(fps_v);
    chip_x += lts1.x + vts1.x + 24.f + 8.f;
    ImVec2 c2(chip_x,          chip_y);
    info_chip(dl, c2, "Players", pl_v,  IM_COL32(170,210,250,255));
    auto lts2 = ImGui::CalcTextSize("Players");
    auto vts2 = ImGui::CalcTextSize(pl_v);
    chip_x += lts2.x + vts2.x + 24.f + 8.f;
    ImVec2 c3(chip_x,          chip_y);
    info_chip(dl, c3, "HP",      hp_v,  IM_COL32(90,200,140,255));

    // status pill
    char buf[96];
    std::snprintf(buf, sizeof(buf), "%s", status);
    ImU32 pill_a = attached ? IM_COL32(170, 230, 190, 255) : IM_COL32(250, 200, 200, 255);
    ImU32 pill_b = attached ? IM_COL32(120, 200, 150, 255) : IM_COL32(240, 160, 160, 255);
    ImU32 pill_t = attached ? IM_COL32( 20,  70,  40, 255) : IM_COL32( 90,  25,  25, 255);
    auto ts = ImGui::CalcTextSize(buf);
    ImVec2 pt(pos.x + sz.x - ts.x - 32, pos.y + 22);
    ImVec2 pb(pos.x + sz.x - 14,        pos.y + 46);
    dl->AddRectFilledMultiColor(pt, pb, pill_a, pill_b, pill_b, pill_a);
    dl->AddText(ImVec2(pt.x + 10, pt.y + 4), pill_t, buf);
}

static void tab_combat(Config& c) {
    section_header("aim engine");
    cloud_toggle("enable",                   &c.combat.enabled);
    cloud_toggle("hold key (off = toggle)",  &c.combat.hold_key);
    keybind_capture("aim keybind",           &c.combat.keybind,  140.f, true);
    keybind_capture("fire keybind",          &c.combat.fire_key, 140.f, true);
    cloud_toggle("only when firing",         &c.combat.only_when_firing);
    cloud_slider("fov",       &c.combat.fov,    10.f, 500.f, "%.0f");
    cloud_slider("smoothing", &c.combat.smooth,  1.f,  25.f, "%.2f");

    const char* curves[] = { "linear", "ease-out" };
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(222, 234, 250, 240));
    ImGui::Combo("smoothing curve", &c.combat.smoothing_curve, curves, 2);
    ImGui::PopStyleColor();

    const char* bones[] = { "root", "head", "torso", "nearest" };
    ImGui::PushStyleColor(ImGuiCol_FrameBg, IM_COL32(222, 234, 250, 240));
    ImGui::Combo("bone priority", &c.combat.bone, bones, 4);
    ImGui::PopStyleColor();

    ImGui::Dummy(ImVec2(0, 6));
    section_header("aimlock");
    cloud_toggle("stick to target",       &c.combat.aimlock);
    cloud_toggle("auto-reset on kill",    &c.combat.auto_reset_on_kill);
    cloud_toggle("team check",            &c.combat.team_check);

    ImGui::Dummy(ImVec2(0, 6));
    section_header("humanization");
    cloud_toggle("enable humanization",   &c.combat.humanize);
    cloud_slider("jitter (px)",   &c.combat.jitter_px,     0.f, 5.f, "%.1f");
    cloud_slider_int("input delay (ms)",  &c.combat.input_delay_ms, 0, 30);

    ImGui::Dummy(ImVec2(0, 6));
    section_header("prediction");
    cloud_toggle("enable prediction",     &c.combat.prediction);
    cloud_slider("strength",   &c.combat.pred_strength, 0.f, 0.5f);

    ImGui::Dummy(ImVec2(0, 6));
    section_header("visuals");
    cloud_toggle("draw fov circle",       &c.combat.draw_fov);
    cloud_toggle("draw target line",      &c.combat.draw_target_line);
    ImGui::ColorEdit4("fov color",  c.combat.col_fov);
    ImGui::ColorEdit4("lock color", c.combat.col_lock);
}

static void tab_esp(Config& c) {
    section_header("world esp");
    cloud_toggle("enable",      &c.esp.enabled);
    cloud_toggle("box",         &c.esp.box);
    cloud_toggle("name",        &c.esp.name);
    cloud_toggle("health bar",  &c.esp.health_bar);
    cloud_toggle("distance",    &c.esp.distance);
    cloud_toggle("tracer",      &c.esp.tracer);
    cloud_toggle("team check",  &c.esp.team_check);
    cloud_slider("max distance",  &c.esp.max_dist,  100.f, 5000.f, "%.0f");
    cloud_slider("box thickness", &c.esp.box_thick,   0.5f,   3.f);

    ImGui::Dummy(ImVec2(0, 6));
    section_header("colors");
    ImGui::ColorEdit4("enemy", c.esp.col_enemy);
    ImGui::ColorEdit4("ally",  c.esp.col_ally);
    ImGui::ColorEdit4("text",  c.esp.col_text);
}

static void tab_misc(Config& c) {
    section_header("menu");
    keybind_capture("menu toggle", &c.menu_key);
    help_text("Press this key in-game to show / hide the Cloudy menu.");

    ImGui::Dummy(ImVec2(0, 6));
    section_header("overlay");
    cloud_toggle("watermark", &c.misc.watermark);
    cloud_toggle("fps",       &c.misc.show_fps);
    cloud_toggle("crosshair", &c.misc.crosshair);
    cloud_slider_int("crosshair style",  &c.misc.cross_style, 0, 2);
    cloud_slider    ("crosshair size",   &c.misc.cross_sz,    2.f, 24.f, "%.0f");
    ImGui::ColorEdit4("crosshair color", c.misc.col_cross);

    ImGui::Dummy(ImVec2(0, 6));
    section_header("watermark tag");
    static char tag_buf[64] = {0};
    if (tag_buf[0] == 0) {
        std::strncpy(tag_buf, c.misc.tag.c_str(), sizeof(tag_buf) - 1);
    }
    if (ImGui::InputText("##tag", tag_buf, sizeof(tag_buf))) {
        c.misc.tag = tag_buf;
    }
}

static void row_hex(const char* label, uintptr_t v) {
    char buf[64];
    if (v) std::snprintf(buf, sizeof(buf), "0x%016llX", (unsigned long long)v);
    else   std::snprintf(buf, sizeof(buf), "(zero - resolve failed)");
    ImGui::TextUnformatted(label);
    ImGui::SameLine(190);
    ImU32 col = v ? IM_COL32(20, 100, 50, 255) : IM_COL32(170, 40, 40, 255);
    ImGui::PushStyleColor(ImGuiCol_Text, col);
    ImGui::TextUnformatted(buf);
    ImGui::PopStyleColor();
}

static void row_f3(const char* label, const float v[3]) {
    char buf[96];
    std::snprintf(buf, sizeof(buf), "%.2f, %.2f, %.2f", v[0], v[1], v[2]);
    ImGui::TextUnformatted(label);
    ImGui::SameLine(190);
    ImGui::TextUnformatted(buf);
}

static void draw_check(const char* label, bool ok, const char* note = nullptr) {
    ImU32 col = ok ? IM_COL32(20, 130, 60, 255) : IM_COL32(170, 40, 40, 255);
    const char* mark = ok ? "[OK]" : "[FAIL]";
    ImGui::PushStyleColor(ImGuiCol_Text, col);
    ImGui::TextUnformatted(mark);
    ImGui::PopStyleColor();
    ImGui::SameLine(80);
    ImGui::TextUnformatted(label);
    if (note && *note) {
        ImGui::SameLine();
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(118, 138, 170, 255));
        ImGui::Text("- %s", note);
        ImGui::PopStyleColor();
    }
}

static void tab_debug(const DebugCtx& d) {
    section_header("self-test");
    const auto& v = d.valid;
    draw_check("Pointer chain resolved (RVA -> DataModel)", v.ptr_resolved);
    draw_check("Players service found",                    v.players_svc_ok);
    draw_check("LocalPlayer found",                        v.local_found);
    draw_check("Character present (join game)",            v.char_found);
    draw_check("Humanoid offsets readable",                v.humanoid_ok);
    draw_check("BasePart / Primitive offsets readable",    v.primitive_ok);
    draw_check("Camera FOV offset readable",               v.camera_ok);

    ImGui::Dummy(ImVec2(0, 8));
    ImU32 verdict_col = v.all_ok ? IM_COL32(20, 130, 60, 255) : IM_COL32(170, 60, 40, 255);
    ImGui::PushStyleColor(ImGuiCol_Text, verdict_col);
    if (v.all_ok)
        ImGui::TextUnformatted("ALL CHECKS PASS - offsets are live, Cloudy is reading Roblox correctly");
    else
        ImGui::Text("FIRST FAILURE: %s", v.first_fail);
    ImGui::PopStyleColor();

    ImGui::Dummy(ImVec2(0, 10));
    section_header("probed entity offsets");
    auto probe_row = [](const char* label, uintptr_t v, bool done){
        ImU32 col = done ? IM_COL32(20, 100, 50, 255) : IM_COL32(170, 60, 40, 255);
        const char* mark = done ? "[PROBED]" : "[pending]";
        ImGui::PushStyleColor(ImGuiCol_Text, col);
        ImGui::TextUnformatted(mark);
        ImGui::PopStyleColor();
        ImGui::SameLine(95);
        ImGui::Text("%s = 0x%03X", label, (unsigned)v);
    };
    probe_row("Player.Character",     d.probed_player_character, d.probe_player_done);
    probe_row("Player.Team",          d.probed_player_team,      d.probe_player_done);
    probe_row("Model.PrimaryPart",    d.probed_model_primary,    d.probe_model_done);
    probe_row("Humanoid.Health",      d.probed_humanoid_health,  d.probe_humanoid_done);
    probe_row("Humanoid.MaxHealth",   d.probed_humanoid_max_hp,  d.probe_humanoid_done);
    probe_row("BasePart.Primitive",   d.probed_part_primitive,   d.probe_primitive_done);
    probe_row("Primitive.Position",   d.probed_primitive_pos,    d.probe_primitive_done);
    probe_row("Camera.FOV",           d.probed_camera_fov,       d.probe_camera_done);

    ImGui::Dummy(ImVec2(0, 10));
    section_header("auto-detected layout");
    char ad[192];
    if (d.auto_detected) {
        std::snprintf(ad, sizeof(ad),
            "Children: %s   Name: %s @ 0x%X   matches: %d",
            d.auto_children_ptr ? "ptr-to-vec" : "embedded",
            d.auto_name_ptr     ? "pointer"    : "embedded",
            (unsigned)d.auto_name_off, d.auto_matches);
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(20, 100, 50, 255));
    } else {
        std::snprintf(ad, sizeof(ad), "detection found no matches - using defaults");
        ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(170, 60, 40, 255));
    }
    ImGui::TextUnformatted(ad);
    ImGui::PopStyleColor();

    ImGui::Dummy(ImVec2(0, 10));
    section_header("resolved pointers");
    row_hex("FakeDataModel:", d.fake_dm);
    row_hex("DataModel:",     d.data_model);
    row_hex("Workspace:",     d.workspace);
    row_hex("Camera:",        d.camera);
    row_hex("VisualEngine:",  d.visual_engine);
    row_hex("Players svc:",   d.players_svc);
    row_hex("LocalPlayer:",   d.local_inst);

    ImGui::Dummy(ImVec2(0, 8));
    section_header("live readout");
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%d", d.player_count);
    ImGui::TextUnformatted("Players found:"); ImGui::SameLine(190); ImGui::TextUnformatted(buf);
    std::snprintf(buf, sizeof(buf), "%.1f / %.1f", d.local_health, d.local_max_hp);
    ImGui::TextUnformatted("Local HP:"); ImGui::SameLine(190); ImGui::TextUnformatted(buf);
    row_f3("Local position:", d.local_pos);
    row_f3("Camera position:", d.cam_pos);
    std::snprintf(buf, sizeof(buf), "%.1f", d.cam_fov);
    ImGui::TextUnformatted("Camera FOV:"); ImGui::SameLine(190); ImGui::TextUnformatted(buf);

    ImGui::Dummy(ImVec2(0, 10));
    help_text("If a pointer reads zero in-game, the matching offset is stale - "
              "paste these values back to your builder and the single field gets "
              "patched. Everything green = Cloudy is reading Roblox cleanly.");
}

static void tab_config(Config& c) {
    section_header("profiles");
    ImGui::InputText("name", g_profile, sizeof(g_profile));
    if (ImGui::Button("save",   ImVec2(90, 32))) cfg::save  (g_profile, c);
    ImGui::SameLine();
    if (ImGui::Button("load",   ImVec2(90, 32))) cfg::load  (g_profile, c);
    ImGui::SameLine();
    if (ImGui::Button("delete", ImVec2(90, 32))) cfg::remove(g_profile);

    ImGui::Dummy(ImVec2(0, 10));
    ImGui::TextDisabled("stored profiles");
    ImGui::BeginChild("profiles_list", ImVec2(0, 160), true);
    for (auto& p : cfg::list_profiles()) {
        if (ImGui::Selectable(p.c_str())) {
            std::strncpy(g_profile, p.c_str(), sizeof(g_profile) - 1);
            g_profile[sizeof(g_profile) - 1] = '\0';
        }
    }
    ImGui::EndChild();

    ImGui::Dummy(ImVec2(0, 10));
    help_text("Current menu toggle lives in Misc.   END exits Cloudy at any time.");
}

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

MenuBounds draw_menu(Config& c, bool& open, bool attached, const char* status, const DebugCtx& dbg) {
    MenuBounds mb;
    if (!c.first_run_bound) {
        first_run_window(c);
        // first-run window is centered 540x300 — approximate bounds for input capture
        ImGuiViewport* vp = ImGui::GetMainViewport();
        mb.w = 540; mb.h = 300;
        mb.x = vp->Size.x * 0.5f - mb.w * 0.5f;
        mb.y = vp->Size.y * 0.5f - mb.h * 0.5f;
        mb.visible = true;
        return mb;
    }
    if (!open) return mb;

    ImGui::SetNextWindowSize(ImVec2(920, 580), ImGuiCond_FirstUseEver);
    ImGui::Begin("##cloudy_main", &open,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar);

    ImVec2 wp = ImGui::GetWindowPos();
    ImVec2 ws = ImGui::GetWindowSize();
    mb.x = wp.x; mb.y = wp.y; mb.w = ws.x; mb.h = ws.y; mb.visible = true;
    header(wp, ws, attached, status, dbg);

    // room for the header + chips row
    ImGui::Dummy(ImVec2(0, 96));

    ImGui::BeginChild("tabs", ImVec2(160, 0), false);
        if (tab_button("combat",   g_tab == TAB_COMBAT)) g_tab = TAB_COMBAT;
        if (tab_button("esp",      g_tab == TAB_ESP))    g_tab = TAB_ESP;
        if (tab_button("misc",     g_tab == TAB_MISC))   g_tab = TAB_MISC;
        if (tab_button("debug",    g_tab == TAB_DEBUG))  g_tab = TAB_DEBUG;
        if (tab_button("configs",  g_tab == TAB_CONFIG)) g_tab = TAB_CONFIG;
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginChild("body", ImVec2(0, 0), true);
        switch (g_tab) {
            case TAB_COMBAT: tab_combat(c);  break;
            case TAB_ESP:    tab_esp(c);     break;
            case TAB_MISC:   tab_misc(c);    break;
            case TAB_DEBUG:  tab_debug(dbg); break;
            case TAB_CONFIG: tab_config(c);  break;
        }
    ImGui::EndChild();

    ImGui::End();
    return mb;
}

} // namespace ui
