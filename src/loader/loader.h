#pragma once
#include "core/memory.h"
#include "core/offsets.h"
#include "game/entity.h"
#include <string>

struct Attachment {
    mem::Process  proc;
    off::Resolved off;
    bool          attached = false;
    std::string   status   = "waiting for roblox";
};

struct Validation {
    bool ptr_resolved   = false;
    bool players_svc_ok = false;
    bool local_found    = false;
    bool char_found     = false;
    bool humanoid_ok    = false;
    bool primitive_ok   = false;
    bool camera_ok      = false;
    bool all_ok         = false;
    const char* first_fail = "";
};

namespace loader {
    bool       try_attach(Attachment& a);
    Validation validate (const Attachment& a,
                         uintptr_t players_svc,
                         const game::Player& local,
                         float cam_fov);
}
