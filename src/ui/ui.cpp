#include "ui.h"
#include "theme.h"
#include "widgets.h"
#include <imgui.h>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace ui {

enum Tab { TAB_COMBAT, TAB_ESP, TAB_MISC, TAB_CONFIG };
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

static void header(ImVec2 pos, ImVec2 sz, bool attached, const char* status, int pc) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    dl->AddRectFilledMultiColor(
        pos, ImVec2(pos.x + sz.x, pos.y + 60),
        IM_COL32(140, 195, 245, 255),
        IM_COL32(195, 220, 250, 255),
        IM_COL32(220, 235, 250, 255),
        IM_COL32(170, 210, 245, 255));

    float t = (float)ImGui::GetTime();
    auto drift = [&](float speed, float off, float y, float r, int a){
        float x = std::fmod(t * speed + off, sz.x + 200.f) - 100.f;
        draw_cloud(dl, ImVec2(pos.x + x, pos.y + y), r, IM_COL32(255,255,255,a));
    };
    drift( 8.f,   0.f, 20.f, 14.f, 170);
    drift( 5.f, 120.f, 40.f, 10.f, 120);
    drift(11.f,  60.f, 14.f, 12.f, 150);

    draw_cloud(dl, ImVec2(pos.x + 36, pos.y + 30), 14.f, IM_COL32(255,255,255,235));
    dl->AddText(ImVec2(pos.x + 68, pos.y + 14),
        IM_COL32(25, 45, 90, 255), "Cloudy");
    dl->AddText(ImVec2(pos.x + 68, pos.y + 36),
        IM_COL32(70, 100, 150, 220), "roblox overlay  ·  by olivia");

    char buf[96];
    std::snprintf(buf, sizeof(buf), "%s  ·  %d players", status, pc);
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
    cloud_slider("fov",       &c.combat.fov,    10.f, 500.f, "%.0f");
    cloud_slider("smoothing", &c.combat.smooth,  1.f,  25.f, "%.2f");
    cloud_toggle("draw fov circle",          &c.combat.draw_fov);
    cloud_toggle("team check",               &c.combat.team_check);

    ImGui::Dummy(ImVec2(0, 6));
    section_header("prediction");
    cloud_toggle("enable prediction",        &c.combat.prediction);
    cloud_slider("strength",   &c.combat.pred_strength, 0.f, 0.5f);

    ImGui::Dummy(ImVec2(0, 6));
    section_header("colors");
    ImGui::ColorEdit4("fov color", c.combat.col_fov);
    help_text("Right-click binding = VK 0x02. Keybind capture widget — coming soon.");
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
    help_text("INSERT toggles menu + input passthrough.   END closes Cloudy.");
}

void draw_menu(Config& c, bool& open, bool attached, const char* status, int pc) {
    if (!open) return;
    ImGui::SetNextWindowSize(ImVec2(760, 500), ImGuiCond_FirstUseEver);
    ImGui::Begin("##cloudy_main", &open,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoScrollbar);

    ImVec2 wp = ImGui::GetWindowPos();
    ImVec2 ws = ImGui::GetWindowSize();
    header(wp, ws, attached, status, pc);

    ImGui::Dummy(ImVec2(0, 48));

    ImGui::BeginChild("tabs", ImVec2(160, 0), false);
        if (tab_button("combat",   g_tab == TAB_COMBAT)) g_tab = TAB_COMBAT;
        if (tab_button("esp",      g_tab == TAB_ESP))    g_tab = TAB_ESP;
        if (tab_button("misc",     g_tab == TAB_MISC))   g_tab = TAB_MISC;
        if (tab_button("configs",  g_tab == TAB_CONFIG)) g_tab = TAB_CONFIG;
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginChild("body", ImVec2(0, 0), true);
        switch (g_tab) {
            case TAB_COMBAT: tab_combat(c); break;
            case TAB_ESP:    tab_esp(c);    break;
            case TAB_MISC:   tab_misc(c);   break;
            case TAB_CONFIG: tab_config(c); break;
        }
    ImGui::EndChild();

    ImGui::End();
}

} // namespace ui
