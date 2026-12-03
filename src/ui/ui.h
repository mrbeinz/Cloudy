#pragma once
#include "config/config.h"

namespace ui {
    void draw_menu(Config& c,
                   bool&       open,
                   bool        attached,
                   const char* status,
                   int         player_count);
}
