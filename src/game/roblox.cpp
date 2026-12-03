#include "roblox.h"

namespace game {

std::string read_name(const mem::Process& p, uintptr_t inst) {
    if (!inst) return {};
    if (off::g_auto.name_ptr) {
        uintptr_t str_ptr = p.read<uintptr_t>(inst + off::g_auto.name_offset);
        if (!str_ptr) return {};
        return p.read_roblox_string(str_ptr);
    }
    return p.read_roblox_string(inst + off::g_auto.name_offset);
}

std::string read_class(const mem::Process& p, uintptr_t inst) {
    if (!inst) return {};
    uintptr_t desc = p.read<uintptr_t>(inst + off::instance::class_descriptor);
    if (!desc) return {};
    // Try direct SSO read first (embedded std::string on the descriptor).
    std::string s = p.read_roblox_string(desc + off::instance::class_name);
    if (!s.empty()) return s;
    // Fallback: C-string pointer at the same slot.
    uintptr_t cstr = p.read<uintptr_t>(desc + off::instance::class_name);
    if (!cstr) return {};
    return p.read_string(cstr, 64);
}

std::vector<uintptr_t> children(const mem::Process& p, uintptr_t inst) {
    std::vector<uintptr_t> out;
    if (!inst) return out;

    uintptr_t s = 0, e = 0;
    if (off::g_auto.children_ptr) {
        uintptr_t vec = p.read<uintptr_t>(inst + off::instance::children_start);
        if (!vec) return out;
        s = p.read<uintptr_t>(vec);
        e = p.read<uintptr_t>(vec + 0x8);
    } else {
        s = p.read<uintptr_t>(inst + off::instance::children_start);
        e = p.read<uintptr_t>(inst + off::instance::children_end);
    }
    if (!s || e <= s) return out;
    uint64_t span = e - s;
    if (span > 0x4000 * 0x10) return out;

    const size_t n = static_cast<size_t>(span / 0x10);
    out.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        uintptr_t c = p.read<uintptr_t>(s + i * 0x10);
        if (c) out.push_back(c);
    }
    return out;
}

uintptr_t find_child(const mem::Process& p, uintptr_t inst, const std::string& name) {
    for (auto c : children(p, inst)) {
        if (read_name(p, c) == name) return c;
    }
    return 0;
}

uintptr_t find_service(const mem::Process& p, uintptr_t dm, const std::string& svc) {
    return find_child(p, dm, svc);
}

} // namespace game
