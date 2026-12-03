#pragma once
#include "core/memory.h"
#include "core/offsets.h"
#include <string>

struct Attachment {
    mem::Process  proc;
    off::Resolved off;
    bool          attached = false;
    std::string   status   = "waiting for roblox";
};

namespace loader {
    bool try_attach(Attachment& a);
}
