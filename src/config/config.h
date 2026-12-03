#pragma once
#include "modules/esp.h"
#include "modules/combat.h"
#include "modules/misc.h"
#include <string>
#include <vector>

struct Config {
    mod::EspCfg    esp;
    mod::CombatCfg combat;
    mod::MiscCfg   misc;
    bool           first_run_bound = false;  // flipped true once user binds a menu key
    int            menu_key        = 0x2D;   // VK_INSERT default — overwritten by first-run bind
};

namespace cfg {
    std::string              dir();
    std::vector<std::string> list_profiles();
    bool save  (const std::string& name, const Config& c);
    bool load  (const std::string& name, Config& c);
    bool remove(const std::string& name);
}
