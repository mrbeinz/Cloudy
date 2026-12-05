#include "offsets.h"
#include <string>
#include <vector>
#include <cstring>
#include <cmath>

namespace off {

AutoDetected g_auto;

static bool looks_like_heap_ptr(uintptr_t v) {
    return v >= 0x10000 && v < 0x7FFFFFFFFFFFULL;
}

static bool finite_float(float v) {
    return v == v && v > -1e10f && v < 1e10f;
}

// Forward declaration — defined later in the file; needed by has_child_named
// which lives inside the deferred-probe section above probed_name's body.
static std::string probed_name(const mem::Process& p, uintptr_t inst);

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

// Walk children under a given access pattern & offset.
static std::vector<uintptr_t> walk_children_at(const mem::Process& p,
                                               uintptr_t dm,
                                               uintptr_t children_off,
                                               bool children_ptr) {
    std::vector<uintptr_t> out;
    uintptr_t s = 0, e = 0;
    if (children_ptr) {
        uintptr_t vec = p.read<uintptr_t>(dm + children_off);
        if (!vec || !looks_like_heap_ptr(vec)) return out;
        s = p.read<uintptr_t>(vec);
        e = p.read<uintptr_t>(vec + 0x8);
    } else {
        s = p.read<uintptr_t>(dm + children_off);
        e = p.read<uintptr_t>(dm + children_off + 0x8);
    }
    if (!s || e <= s) return out;
    if (!looks_like_heap_ptr(s)) return out;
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

// Wide brute-force probe. 16 children-offset candidates × 2 modes ×
// 25 name-offset candidates × 2 modes = 1600 combos, bounded to ~0.5s
// of RPM calls on a cold attach. Pick the combo yielding the most
// known service matches.
static void probe_data_model(const mem::Process& p, uintptr_t dm) {
    static const uintptr_t children_candidates[] = {
        0x70, 0x78, 0x80, 0x68, 0x60, 0x58, 0x50,
        0x88, 0x90, 0x98, 0xA0, 0xA8, 0xB0, 0xB8, 0xC0, 0xC8,
    };
    static const uintptr_t name_candidates[] = {
        0x68, 0x78, 0x58, 0x60, 0x70, 0x80, 0x0, 0x8, 0x10, 0x18,
        0x20, 0x28, 0x30, 0x38, 0x40, 0x48, 0x50, 0x88, 0x90, 0x98,
        0xA0, 0xA8, 0xB0, 0xB8, 0xC0,
    };

    AutoDetected best{};
    best.match_count = 0;

    for (uintptr_t co : children_candidates) {
        for (int cmode = 0; cmode < 2; ++cmode) {
            bool children_ptr = (cmode == 0);
            auto kids = walk_children_at(p, dm, co, children_ptr);
            if (kids.size() < 3) continue;  // DataModel always has >3 services

            for (uintptr_t no : name_candidates) {
                for (int nmode = 0; nmode < 2; ++nmode) {
                    bool name_ptr = (nmode == 0);
                    int hits = 0;
                    for (auto k : kids) {
                        std::string n = read_name_with(p, k, no, name_ptr);
                        if (is_known_service(n)) ++hits;
                    }
                    if (hits > best.match_count) {
                        best.children_offset = co;
                        best.children_ptr    = children_ptr;
                        best.name_ptr        = name_ptr;
                        best.name_offset     = no;
                        best.match_count     = hits;
                        best.detected        = true;
                    }
                }
            }
        }
    }

    if (best.match_count > 0) {
        g_auto = best;
    } else {
        // Nothing matched — leave existing defaults so modules still try.
        g_auto = AutoDetected{};
    }
}

// ---------- deferred probes ----------

// Walk the children of `inst` using detected layout, look for a child whose
// name matches `want`. Used by Character probe to verify Humanoid presence.
static bool has_child_named(const mem::Process& p, uintptr_t inst, const char* want) {
    if (!inst) return false;
    uintptr_t s = 0, e = 0;
    if (g_auto.children_ptr) {
        uintptr_t vec = p.read<uintptr_t>(inst + g_auto.children_offset);
        if (!vec) return false;
        s = p.read<uintptr_t>(vec);
        e = p.read<uintptr_t>(vec + 0x8);
    } else {
        s = p.read<uintptr_t>(inst + g_auto.children_offset);
        e = p.read<uintptr_t>(inst + g_auto.children_offset + 0x8);
    }
    if (!s || e <= s || (e - s) > 500 * 0x10) return false;
    for (uintptr_t it = s; it < e; it += 0x10) {
        uintptr_t c = p.read<uintptr_t>(it);
        if (!c) continue;
        if (probed_name(p, c) == want) return true;
    }
    return false;
}

void probe_player_fields(const mem::Process& p, uintptr_t lp) {
    if (!lp || g_auto.player_probed) return;

    // Character: a ptr field on Player that points to a Model instance with
    // a "Humanoid" or "HumanoidRootPart" child. The humanoid-child check
    // rejects false positives like Instance.Parent (0x60), which just
    // points back up the tree.
    bool found = false;
    for (uintptr_t off = 0x100; off <= 0x400; off += 8) {
        uintptr_t c = p.read<uintptr_t>(lp + off);
        if (!looks_like_heap_ptr(c)) continue;
        if (has_child_named(p, c, "Humanoid") ||
            has_child_named(p, c, "HumanoidRootPart")) {
            g_auto.player_character = off;
            found = true;
            break;
        }
    }
    // Fallback: accept any ptr with a readable name slot if humanoid-check
    // found nothing (rare corner case — player loaded but no humanoid yet).
    if (!found) {
        for (uintptr_t off = 0x100; off <= 0x400; off += 8) {
            uintptr_t c = p.read<uintptr_t>(lp + off);
            if (!looks_like_heap_ptr(c)) continue;
            uintptr_t name_slot = c + g_auto.name_offset;
            uintptr_t str_ptr = g_auto.name_ptr ? p.read<uintptr_t>(name_slot) : name_slot;
            if (!looks_like_heap_ptr(str_ptr)) continue;
            g_auto.player_character = off;
            break;
        }
    }
    g_auto.player_probed = true;

    // Team: ptr (nullable). Try common offsets, accept 0 or a valid pointer.
    static const uintptr_t team_candidates[] = {
        0x300, 0x2F8, 0x2F0, 0x308, 0x310, 0x4F0, 0x4E8, 0x4F8, 0x500, 0x508
    };
    for (uintptr_t off : team_candidates) {
        uintptr_t t = p.read<uintptr_t>(lp + off);
        if (t == 0 || looks_like_heap_ptr(t)) { g_auto.player_team = off; break; }
    }
}

void probe_model_fields(const mem::Process& p, uintptr_t character) {
    if (!character || g_auto.model_probed) return;
    const uintptr_t pp_candidates[] = { 0x248, 0x240, 0x250, 0x258, 0x238, 0x260 };
    for (uintptr_t off : pp_candidates) {
        uintptr_t pp = p.read<uintptr_t>(character + off);
        if (!looks_like_heap_ptr(pp)) continue;
        // sanity: should look like an Instance (readable name slot)
        uintptr_t name_slot = pp + g_auto.name_offset;
        uintptr_t str_ptr = g_auto.name_ptr ? p.read<uintptr_t>(name_slot) : name_slot;
        if (looks_like_heap_ptr(str_ptr)) {
            g_auto.model_primary_part = off;
            g_auto.model_probed = true;
            break;
        }
    }
    if (!g_auto.model_probed) g_auto.model_probed = true; // accept default
}

void probe_humanoid_fields(const mem::Process& p, uintptr_t h) {
    if (!h || g_auto.humanoid_probed) return;
    // Scan 0x100..0x200 for a float pair (health, max_health) where
    // 0 <= health <= max_health <= 10000 and both finite. Pick the pair
    // where max_health is a round-ish default (100, 500, 1000).
    uintptr_t best_h = 0, best_m = 0;
    float     best_score = -1.f;
    for (uintptr_t off = 0x100; off <= 0x1F0; off += 4) {
        float hv = p.read<float>(h + off);
        if (!finite_float(hv) || hv < 0.f || hv > 10000.f) continue;
        for (unsigned gap : { 0x4u, 0x8u, 0xCu, 0x10u, 0x14u, 0x18u, 0x1Cu, 0x20u, 0x24u, 0x28u }) {
            float mv = p.read<float>(h + off + gap);
            if (!finite_float(mv) || mv <= 0.f || mv > 10000.f) continue;
            if (hv > mv) continue;
            // score: favor max_health near common defaults, favor non-zero health
            float score = 1.f;
            if (mv >= 100.f - 1 && mv <= 100.f + 1) score += 5.f;
            if (mv >= 500.f - 1 && mv <= 500.f + 1) score += 3.f;
            if (mv >= 1000.f - 1 && mv <= 1000.f + 1) score += 3.f;
            if (hv > 0.f) score += 2.f;
            if (score > best_score) {
                best_score = score;
                best_h = off;
                best_m = off + gap;
            }
        }
    }
    if (best_score > 0.f) {
        g_auto.humanoid_health = best_h;
        g_auto.humanoid_max_hp = best_m;
    }
    g_auto.humanoid_probed = true;
}

void probe_primitive_fields(const mem::Process& p, uintptr_t base_part,
                            float cam_x, float cam_y, float cam_z) {
    if (!base_part || g_auto.primitive_probed) return;
    // Find Primitive pointer offset on BasePart, then find Position offset on Primitive.
    // Position should be a Vec3 within ~200 studs of the camera (local player is near camera).
    const uintptr_t prim_candidates[] = { 0x178, 0x180, 0x170, 0x188, 0x168 };
    const uintptr_t pos_candidates[]  = { 0xD4, 0xC0, 0xCC, 0xE0, 0xE8, 0xF0 };
    for (uintptr_t po : prim_candidates) {
        uintptr_t prim = p.read<uintptr_t>(base_part + po);
        if (!looks_like_heap_ptr(prim)) continue;
        for (uintptr_t qo : pos_candidates) {
            float x = p.read<float>(prim + qo);
            float y = p.read<float>(prim + qo + 4);
            float z = p.read<float>(prim + qo + 8);
            if (!finite_float(x) || !finite_float(y) || !finite_float(z)) continue;
            float dx = x - cam_x, dy = y - cam_y, dz = z - cam_z;
            float d2 = dx*dx + dy*dy + dz*dz;
            // within ~500 studs of camera — local player is near their view
            if (d2 < 500.f * 500.f) {
                g_auto.part_primitive     = po;
                g_auto.primitive_position = qo;
                // Velocity is typically right after position
                g_auto.primitive_velocity = qo + 0xC;
                g_auto.primitive_probed   = true;
                return;
            }
        }
    }
    g_auto.primitive_probed = true; // accept defaults if nothing matched
}

void probe_camera_fields(const mem::Process& p, uintptr_t cam) {
    if (!cam || g_auto.camera_fov_probed) return;
    // FOV scan — pick first float in [20, 120] (typical ranges 50-90).
    // Wider range than before: 0x100-0x200 in 4-byte steps.
    bool found = false;
    for (uintptr_t off = 0x100; off <= 0x200; off += 4) {
        float v = p.read<float>(cam + off);
        if (finite_float(v) && v > 20.f && v < 120.f) {
            g_auto.camera_fov = off;
            found = true;
            break;
        }
    }
    (void)found;
    g_auto.camera_fov_probed = true;
}

// internal: use detected name access to read an instance's name
static std::string probed_name(const mem::Process& p, uintptr_t inst) {
    if (!inst) return {};
    if (g_auto.name_ptr) {
        uintptr_t str_ptr = p.read<uintptr_t>(inst + g_auto.name_offset);
        if (!str_ptr) return {};
        return p.read_roblox_string(str_ptr);
    }
    return p.read_roblox_string(inst + g_auto.name_offset);
}

// Probe for the DataModel -> Workspace pointer field by scanning for a
// uintptr that leads to an Instance whose name reads "Workspace".
static void probe_dm_workspace(const mem::Process& p, uintptr_t dm) {
    for (uintptr_t off = 0x100; off <= 0x200; off += 8) {
        uintptr_t cand = p.read<uintptr_t>(dm + off);
        if (!looks_like_heap_ptr(cand)) continue;
        if (probed_name(p, cand) == "Workspace") {
            g_auto.dm_workspace_off = off;
            break;
        }
    }
    g_auto.dm_workspace_probed = true;
}

// Probe for Workspace -> CurrentCamera. The child instance under the field
// should have its name read as "Camera".
static void probe_ws_camera(const mem::Process& p, uintptr_t workspace) {
    for (uintptr_t off = 0x400; off <= 0x560; off += 8) {
        uintptr_t cand = p.read<uintptr_t>(workspace + off);
        if (!looks_like_heap_ptr(cand)) continue;
        if (probed_name(p, cand) == "Camera") {
            g_auto.ws_camera_off = off;
            break;
        }
    }
    g_auto.ws_camera_probed = true;
}

// Probe Camera for a 3-float position field that reads as finite + reasonable
// world coordinates (within +/- 1e6 studs).
static void probe_camera_position(const mem::Process& p, uintptr_t cam) {
    if (!cam) { g_auto.camera_position_probed = true; return; }
    static const uintptr_t cand_offs[] = {
        0xE4, 0xE0, 0xE8, 0xF0, 0xC0, 0xC4, 0xCC, 0xD4, 0xDC, 0xF4, 0xF8
    };
    for (uintptr_t off : cand_offs) {
        float x = p.read<float>(cam + off);
        float y = p.read<float>(cam + off + 4);
        float z = p.read<float>(cam + off + 8);
        if (!finite_float(x) || !finite_float(y) || !finite_float(z)) continue;
        float mag = std::sqrt(x*x + y*y + z*z);
        if (mag > 1e6f) continue;
        g_auto.camera_position_off = off;
        break;
    }
    g_auto.camera_position_probed = true;
}

// Probe VisualEngine for the 4x4 ViewMatrix. Expects all 16 finite floats
// and plausible diagonal magnitudes.
static void probe_view_matrix(const mem::Process& p, uintptr_t ve) {
    if (!ve) { g_auto.view_matrix_probed = true; return; }
    static const uintptr_t cand_offs[] = {
        0x1B0, 0x1A0, 0x1C0, 0x1D0, 0x190, 0x180, 0x200, 0x210, 0x220, 0x240
    };
    for (uintptr_t off : cand_offs) {
        float m[16];
        if (!p.read_raw(ve + off, m, sizeof(m))) continue;
        bool all_finite = true;
        for (int i = 0; i < 16; ++i) if (!finite_float(m[i])) { all_finite = false; break; }
        if (!all_finite) continue;
        // sanity: at least one of the first-column/row components should be non-zero + reasonable
        float sum = std::abs(m[0]) + std::abs(m[5]) + std::abs(m[10]);
        if (sum < 0.01f || sum > 1000.f) continue;
        g_auto.visual_view_matrix_off = off;
        break;
    }
    g_auto.view_matrix_probed = true;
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
        // 1. Probe Instance layout first (names + children). Everything downstream
        //    depends on being able to read an Instance's name.
        probe_data_model(p, out.data_model);

        // 2. Probe DataModel -> Workspace offset using detected name access.
        probe_dm_workspace(p, out.data_model);
        out.workspace = p.read<uintptr_t>(out.data_model + g_auto.dm_workspace_off);

        if (out.workspace) {
            // 3. Probe Workspace -> CurrentCamera.
            probe_ws_camera(p, out.workspace);
            out.camera = p.read<uintptr_t>(out.workspace + g_auto.ws_camera_off);
        }

        // 4. Probe Camera.Position layout.
        probe_camera_position(p, out.camera);

        // 5. Probe VisualEngine.ViewMatrix layout.
        probe_view_matrix(p, out.visual_engine);
    }
    return out.data_model != 0;
}

} // namespace off
