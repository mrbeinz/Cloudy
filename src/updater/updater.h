#pragma once
#include <string>

namespace upd {

// Build-embedded version. Bump this when tagging a release.
inline constexpr const char* CLOUDY_VERSION = "v0.12.0";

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
