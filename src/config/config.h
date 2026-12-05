#pragma once
#include "modules/esp.h"
#include "modules/combat.h"
#include "modules/misc.h"
#include "modules/trigger.h"
#include <string>
#include <vector>

struct Config {
    mod::EspCfg      esp;
    mod::CombatCfg   combat;
    mod::TriggerCfg  trigger;
    mod::MiscCfg     misc;
    bool             first_run_bound = false;
    int              menu_key        = 0x2D;

    // Whitelist: names of players to filter against aim / trigger.
    // mode 0 = disabled, 1 = exclude listed (friends), 2 = exclusive (only listed)
    std::vector<std::string> whitelist;
    int                      whitelist_mode = 0;
};

namespace cfg {
    std::string              dir();
    std::vector<std::string> list_profiles();
    bool save  (const std::string& name, const Config& c);
    bool load  (const std::string& name, Config& c);
    bool remove(const std::string& name);
}
