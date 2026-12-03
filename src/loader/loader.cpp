#include "loader.h"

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
        a.status   = "attached — offsets stale (update header)";
        a.attached = false;
        return false;
    }
    a.status   = "attached";
    a.attached = true;
    return true;
}

} // namespace loader
