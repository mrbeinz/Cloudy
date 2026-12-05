#include "config.h"
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <Windows.h>
#include <ShlObj.h>

using json = nlohmann::json;
namespace fs = std::filesystem;

namespace cfg {

std::string dir() {
    PWSTR p = nullptr;
    SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &p);
    std::wstring w = p ? std::wstring(p) : L"";
    if (p) CoTaskMemFree(p);
    fs::path d = fs::path(w) / L"Cloudy" / L"profiles";
    std::error_code ec; fs::create_directories(d, ec);
    return d.string();
}

std::vector<std::string> list_profiles() {
    std::vector<std::string> out;
    std::error_code ec;
    if (!fs::exists(dir(), ec)) return out;
    for (auto& e : fs::directory_iterator(dir(), ec))
        if (!ec && e.path().extension() == ".json")
            out.push_back(e.path().stem().string());
    return out;
}

static json pack4(const float* a) {
    json arr = json::array();
    arr.push_back(a[0]);
    arr.push_back(a[1]);
    arr.push_back(a[2]);
    arr.push_back(a[3]);
    return arr;
}

static json serialize(const Config& c) {
    json j;

    json& e = j["esp"];
    e["enabled"]    = c.esp.enabled;
    e["box"]        = c.esp.box;
    e["name"]       = c.esp.name;
    e["health_bar"] = c.esp.health_bar;
    e["distance"]   = c.esp.distance;
    e["team_check"] = c.esp.team_check;
    e["tracer"]     = c.esp.tracer;
    e["max_dist"]   = c.esp.max_dist;
    e["box_thick"]  = c.esp.box_thick;
    e["col_enemy"]  = pack4(c.esp.col_enemy);
    e["col_ally"]   = pack4(c.esp.col_ally);
    e["col_text"]   = pack4(c.esp.col_text);

    json& k = j["combat"];
    k["enabled"]          = c.combat.enabled;
    k["hold_key"]         = c.combat.hold_key;
    k["keybind"]          = c.combat.keybind;
    k["fire_key"]         = c.combat.fire_key;
    k["only_when_firing"] = c.combat.only_when_firing;
    k["fov"]              = c.combat.fov;
    k["smooth"]           = c.combat.smooth;
    k["smoothing_curve"]  = c.combat.smoothing_curve;
    k["bone"]             = c.combat.bone;
    k["aimlock"]          = c.combat.aimlock;
    k["auto_reset_on_kill"] = c.combat.auto_reset_on_kill;
    k["humanize"]         = c.combat.humanize;
    k["jitter_px"]        = c.combat.jitter_px;
    k["input_delay_ms"]   = c.combat.input_delay_ms;
    k["prediction"]       = c.combat.prediction;
    k["pred_strength"]    = c.combat.pred_strength;
    k["team_check"]       = c.combat.team_check;
    k["draw_fov"]         = c.combat.draw_fov;
    k["draw_target_line"] = c.combat.draw_target_line;
    k["col_fov"]          = pack4(c.combat.col_fov);
    k["col_lock"]         = pack4(c.combat.col_lock);

    json& m = j["misc"];
    m["watermark"]   = c.misc.watermark;
    m["show_fps"]    = c.misc.show_fps;
    m["crosshair"]   = c.misc.crosshair;
    m["cross_style"] = c.misc.cross_style;
    m["cross_sz"]    = c.misc.cross_sz;
    m["col_cross"]   = pack4(c.misc.col_cross);
    m["tag"]         = c.misc.tag;

    j["first_run_bound"] = c.first_run_bound;
    j["menu_key"]        = c.menu_key;

    json& t = j["trigger"];
    t["enabled"]           = c.trigger.enabled;
    t["hold_key"]          = c.trigger.hold_key;
    t["keybind"]           = c.trigger.keybind;
    t["fov_scale"]         = c.trigger.fov_scale;
    t["delay_ms"]          = c.trigger.delay_ms;
    t["delay_jitter_ms"]   = c.trigger.delay_jitter_ms;
    t["team_check"]        = c.trigger.team_check;
    t["respect_whitelist"] = c.trigger.respect_whitelist;
    t["held_click"]        = c.trigger.held_click;
    t["burst_mode"]        = c.trigger.burst_mode;

    j["combat"]["prediction_mode"]  = c.combat.prediction_mode;
    j["combat"]["projectile_speed"] = c.combat.projectile_speed;
    j["combat"]["projectile_grav"]  = c.combat.projectile_grav;
    j["combat"]["multi_bone_fallback"] = c.combat.multi_bone_fallback;

    j["whitelist"]      = c.whitelist;
    j["whitelist_mode"] = c.whitelist_mode;

    return j;
}

static void read4(const json& arr, float* dst) {
    for (int i = 0; i < 4 && i < (int)arr.size(); ++i) dst[i] = arr[i].get<float>();
}

static void apply_json(const json& j, Config& c) {
    if (j.contains("esp")) {
        auto& e = j["esp"];
        c.esp.enabled    = e.value("enabled",    c.esp.enabled);
        c.esp.box        = e.value("box",        c.esp.box);
        c.esp.name       = e.value("name",       c.esp.name);
        c.esp.health_bar = e.value("health_bar", c.esp.health_bar);
        c.esp.distance   = e.value("distance",   c.esp.distance);
        c.esp.team_check = e.value("team_check", c.esp.team_check);
        c.esp.tracer     = e.value("tracer",     c.esp.tracer);
        c.esp.max_dist   = e.value("max_dist",   c.esp.max_dist);
        c.esp.box_thick  = e.value("box_thick",  c.esp.box_thick);
        if (e.contains("col_enemy")) read4(e["col_enemy"], c.esp.col_enemy);
        if (e.contains("col_ally"))  read4(e["col_ally"],  c.esp.col_ally);
        if (e.contains("col_text"))  read4(e["col_text"],  c.esp.col_text);
    }
    if (j.contains("combat")) {
        auto& k = j["combat"];
        c.combat.enabled            = k.value("enabled",            c.combat.enabled);
        c.combat.hold_key           = k.value("hold_key",           c.combat.hold_key);
        c.combat.keybind            = k.value("keybind",            c.combat.keybind);
        c.combat.fire_key           = k.value("fire_key",           c.combat.fire_key);
        c.combat.only_when_firing   = k.value("only_when_firing",   c.combat.only_when_firing);
        c.combat.fov                = k.value("fov",                c.combat.fov);
        c.combat.smooth             = k.value("smooth",             c.combat.smooth);
        c.combat.smoothing_curve    = k.value("smoothing_curve",    c.combat.smoothing_curve);
        c.combat.bone               = k.value("bone",               c.combat.bone);
        c.combat.aimlock            = k.value("aimlock",            c.combat.aimlock);
        c.combat.auto_reset_on_kill = k.value("auto_reset_on_kill", c.combat.auto_reset_on_kill);
        c.combat.humanize           = k.value("humanize",           c.combat.humanize);
        c.combat.jitter_px          = k.value("jitter_px",          c.combat.jitter_px);
        c.combat.input_delay_ms     = k.value("input_delay_ms",     c.combat.input_delay_ms);
        c.combat.prediction         = k.value("prediction",         c.combat.prediction);
        c.combat.pred_strength      = k.value("pred_strength",      c.combat.pred_strength);
        c.combat.team_check         = k.value("team_check",         c.combat.team_check);
        c.combat.draw_fov           = k.value("draw_fov",           c.combat.draw_fov);
        c.combat.draw_target_line   = k.value("draw_target_line",   c.combat.draw_target_line);
        if (k.contains("col_fov"))  read4(k["col_fov"],  c.combat.col_fov);
        if (k.contains("col_lock")) read4(k["col_lock"], c.combat.col_lock);
    }
    if (j.contains("misc")) {
        auto& m = j["misc"];
        c.misc.watermark   = m.value("watermark",   c.misc.watermark);
        c.misc.show_fps    = m.value("show_fps",    c.misc.show_fps);
        c.misc.crosshair   = m.value("crosshair",   c.misc.crosshair);
        c.misc.cross_style = m.value("cross_style", c.misc.cross_style);
        c.misc.cross_sz    = m.value("cross_sz",    c.misc.cross_sz);
        c.misc.tag         = m.value("tag",         c.misc.tag);
        if (m.contains("col_cross")) read4(m["col_cross"], c.misc.col_cross);
    }
    c.first_run_bound = j.value("first_run_bound", c.first_run_bound);
    c.menu_key        = j.value("menu_key",        c.menu_key);

    if (j.contains("trigger")) {
        auto& t = j["trigger"];
        c.trigger.enabled           = t.value("enabled",           c.trigger.enabled);
        c.trigger.hold_key          = t.value("hold_key",          c.trigger.hold_key);
        c.trigger.keybind           = t.value("keybind",           c.trigger.keybind);
        c.trigger.fov_scale         = t.value("fov_scale",         c.trigger.fov_scale);
        c.trigger.delay_ms          = t.value("delay_ms",          c.trigger.delay_ms);
        c.trigger.delay_jitter_ms   = t.value("delay_jitter_ms",   c.trigger.delay_jitter_ms);
        c.trigger.team_check        = t.value("team_check",        c.trigger.team_check);
        c.trigger.respect_whitelist = t.value("respect_whitelist", c.trigger.respect_whitelist);
        c.trigger.held_click        = t.value("held_click",        c.trigger.held_click);
        c.trigger.burst_mode        = t.value("burst_mode",        c.trigger.burst_mode);
    }
    if (j.contains("combat")) {
        auto& k = j["combat"];
        c.combat.prediction_mode     = k.value("prediction_mode",     c.combat.prediction_mode);
        c.combat.projectile_speed    = k.value("projectile_speed",    c.combat.projectile_speed);
        c.combat.projectile_grav     = k.value("projectile_grav",     c.combat.projectile_grav);
        c.combat.multi_bone_fallback = k.value("multi_bone_fallback", c.combat.multi_bone_fallback);
    }
    if (j.contains("whitelist") && j["whitelist"].is_array()) {
        c.whitelist.clear();
        for (auto& v : j["whitelist"]) c.whitelist.push_back(v.get<std::string>());
    }
    c.whitelist_mode = j.value("whitelist_mode", c.whitelist_mode);
}

bool save(const std::string& name, const Config& c) {
    std::ofstream f(dir() + "/" + name + ".json");
    if (!f) return false;
    f << serialize(c).dump(2);
    return true;
}

bool load(const std::string& name, Config& c) {
    std::ifstream f(dir() + "/" + name + ".json");
    if (!f) return false;
    try {
        json j; f >> j;
        apply_json(j, c);
        return true;
    } catch (...) { return false; }
}

bool remove(const std::string& name) {
    std::error_code ec;
    return fs::remove(dir() + "/" + name + ".json", ec);
}

} // namespace cfg
