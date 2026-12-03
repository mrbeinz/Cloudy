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
};

namespace cfg {
    std::string              dir();
    std::vector<std::string> list_profiles();
    bool save  (const std::string& name, const Config& c);
    bool load  (const std::string& name, Config& c);
    bool remove(const std::string& name);
}
