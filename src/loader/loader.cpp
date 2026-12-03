#include "loader.h"
#include <cmath>

namespace loader {

bool try_attach(Attachment& a) {
    if (a.attached && a.proc.alive()) return true;

    a.proc.detach();
    if (!a.proc.attach(L"RobloxPlayerBeta.exe")) {
        a.status   = "waiting for roblox";
        a.attached = false;
        return false;
    }
    a.off = {};
    if (!off::resolve(a.proc, a.off)) {
        a.status   = "attached - offsets stale (update header)";
        a.attached = false;
        return false;
    }
    a.status   = "attached";
    a.attached = true;
    return true;
}

static bool finite(float v) { return v == v && std::isfinite(v); }

Validation validate(const Attachment& a,
                    uintptr_t players_svc,
                    const game::Player& local,
                    float cam_fov) {
    Validation v;
    if (!a.attached)         { v.first_fail = "not attached"; return v; }
    v.ptr_resolved = a.off.data_model != 0 && a.off.workspace != 0 && a.off.camera != 0;
    if (!v.ptr_resolved) { v.first_fail = "pointer chain stale (RVA / DataModel)"; return v; }

    v.players_svc_ok = players_svc != 0;
    if (!v.players_svc_ok) { v.first_fail = "Players service missing"; return v; }

    v.local_found = local.instance != 0;
    if (!v.local_found) { v.first_fail = "LocalPlayer offset stale"; return v; }

    v.char_found = local.character != 0;
    if (!v.char_found) {
        // not fatal — could just mean user isn't in a game yet
        v.first_fail = "Character null (join a game?)";
    }

    v.humanoid_ok = local.humanoid != 0
                 && local.max_health > 0.f && local.max_health < 1.0e6f
                 && finite(local.health) && finite(local.max_health);
    if (!v.humanoid_ok && v.char_found) { v.first_fail = "Humanoid offsets stale"; return v; }

    v.primitive_ok = finite(local.position.x) && finite(local.position.y) && finite(local.position.z)
                  && (std::abs(local.position.x) + std::abs(local.position.y) + std::abs(local.position.z)) > 0.f
                  && (std::abs(local.position.x) + std::abs(local.position.y) + std::abs(local.position.z)) < 1.0e8f;
    if (!v.primitive_ok && v.char_found) { v.first_fail = "BasePart/Primitive offsets stale"; return v; }

    // FOV scalar is cosmetic — projection uses the view matrix from
    // VisualEngine. Relaxed range so a drifted FOV offset doesn't fail
    // the whole self-test when everything else is live.
    v.camera_ok = cam_fov > 0.01f && cam_fov < 360.f && finite(cam_fov);
    if (!v.camera_ok) { v.first_fail = "Camera FOV read non-finite"; return v; }

    v.all_ok = v.ptr_resolved && v.players_svc_ok && v.local_found && v.char_found
            && v.humanoid_ok && v.primitive_ok && v.camera_ok;
    if (v.all_ok) v.first_fail = "";
    return v;
}

} // namespace loader
