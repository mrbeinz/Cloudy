#pragma once
#include <string>

namespace upd {

// Version is injected at build time via CMake from CLOUDY_VERSION_STR.
// CI sets it to v0.12.<run_number>; local dev builds fall back to a dev string.
#ifndef CLOUDY_VERSION_STR
#define CLOUDY_VERSION_STR "v0.12.0-dev"
#endif
inline constexpr const char* CLOUDY_VERSION = CLOUDY_VERSION_STR;

struct UpdateStatus {
    bool        checked        = false;
    bool        update_avail   = false;
    bool        check_failed   = false;
    bool        downloading    = false;
    bool        download_done  = false;
    bool        download_failed= false;
    std::string latest_tag;
    std::string download_url;
    std::string error;
};

// Called from a background thread — blocks on WinHTTP calls.
void check_for_update_blocking(UpdateStatus& out);

// Download the exe to a temp path next to the current binary, then
// schedule self-replace + relaunch. Returns false on failure.
bool download_and_self_replace(UpdateStatus& st);

// On launch: if "<exe>.old" exists next to us, delete it (post-update cleanup).
void sweep_old_binary_if_any();

} // namespace upd
