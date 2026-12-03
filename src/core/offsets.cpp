#include "offsets.h"
#include <string>
#include <vector>
#include <cstring>

namespace off {

AutoDetected g_auto;

static const char* k_target_services[] = {
    "Workspace", "Players", "Lighting", "ReplicatedStorage",
    "ReplicatedFirst", "ServerStorage", "ScriptContext",
    "StarterPlayer", "StarterPack", "StarterGui",
    "SoundService", "RunService", "Teams", "Chat",
    "NetworkClient", "UserInputService", "TestService",
    "LogService", "VoiceChatService", "CoreGui",
    "MaterialService",
};
constexpr size_t k_target_count =
    sizeof(k_target_services) / sizeof(k_target_services[0]);

static bool is_known_service(const std::string& n) {
    if (n.empty() || n.size() > 48) return false;
    for (size_t i = 0; i < k_target_count; ++i) {
        if (n == k_target_services[i]) return true;
    }
    return false;
}

// Walk children under a given access pattern. Capped at 500 children to
// avoid runaway reads if we hit the wrong offset.
static std::vector<uintptr_t> walk_children(const mem::Process& p,
                                            uintptr_t dm,
                                            bool children_ptr) {
    std::vector<uintptr_t> out;
    uintptr_t s = 0, e = 0;
    if (children_ptr) {
        uintptr_t vec = p.read<uintptr_t>(dm + instance::children_start);
        if (!vec) return out;
        s = p.read<uintptr_t>(vec);
        e = p.read<uintptr_t>(vec + 0x8);
    } else {
        s = p.read<uintptr_t>(dm + instance::children_start);
        e = p.read<uintptr_t>(dm + instance::children_end);
    }
    if (!s || e <= s) return out;
    uint64_t span = e - s;
    if (span > 500 * 0x10) return out;
    for (uintptr_t it = s; it < e; it += 0x10) {
        uintptr_t c = p.read<uintptr_t>(it);
        if (c) out.push_back(c);
        if (out.size() > 500) break;
    }
    return out;
}

static std::string read_name_with(const mem::Process& p,
                                  uintptr_t inst,
                                  uintptr_t name_off,
                                  bool is_pointer) {
    if (!inst) return {};
    if (is_pointer) {
        uintptr_t str_ptr = p.read<uintptr_t>(inst + name_off);
        if (!str_ptr) return {};
        return p.read_roblox_string(str_ptr);
    }
    return p.read_roblox_string(inst + name_off);
}

// Probe every sensible combination against the live DataModel and pick
// whichever one yields the most known-service matches. If nothing
// matches, fall back to defaults and leave detected=false.
static void probe_data_model(const mem::Process& p, uintptr_t dm) {
    const uintptr_t name_offsets[] = { 0x68, 0x78, 0x58, 0x60, 0x70, 0x80, 0x0 };

    AutoDetected best{};
    best.match_count = 0;

    for (int cmode = 0; cmode < 2; ++cmode) {
        bool children_ptr = (cmode == 0);
        auto kids = walk_children(p, dm, children_ptr);
        if (kids.empty()) continue;

        for (uintptr_t noff : name_offsets) {
            for (int nmode = 0; nmode < 2; ++nmode) {
                bool name_ptr = (nmode == 0);
                int hits = 0;
                for (auto k : kids) {
                    std::string n = read_name_with(p, k, noff, name_ptr);
                    if (is_known_service(n)) ++hits;
                }
                if (hits > best.match_count) {
                    best.children_ptr = children_ptr;
                    best.name_ptr     = name_ptr;
                    best.name_offset  = noff;
                    best.match_count  = hits;
                    best.detected     = true;
                }
            }
        }
    }

    if (best.match_count > 0) {
        g_auto = best;
    } else {
        // nothing matched — leave defaults alone so modules still run
        // on the hardcoded guess
        g_auto = AutoDetected{};
    }
}

bool resolve(mem::Process& p, Resolved& out) {
    uintptr_t base = p.module_base(L"RobloxPlayerBeta.exe");
    if (!base) return false;

    out.task_scheduler = p.read<uintptr_t>(base + rva::task_scheduler);
    out.visual_engine  = p.read<uintptr_t>(base + rva::visual_engine);
    out.fake_dm        = p.read<uintptr_t>(base + rva::fake_dm);

    if (out.fake_dm)
        out.data_model = p.read<uintptr_t>(out.fake_dm + fake_dm::real_dm);

    if (out.data_model) {
        out.workspace = p.read<uintptr_t>(out.data_model + data_model::workspace);
        if (out.workspace)
            out.camera = p.read<uintptr_t>(out.workspace + workspace::current_camera);
        // Run layout auto-detect against the live DataModel.
        probe_data_model(p, out.data_model);
    }
    return out.data_model != 0;
}

} // namespace off
