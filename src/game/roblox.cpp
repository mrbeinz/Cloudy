#include "roblox.h"

namespace game {

std::string read_name(const mem::Process& p, uintptr_t inst) {
    if (!inst) return {};
    uintptr_t name_str = p.read<uintptr_t>(inst + off::instance::name);
    return p.read_roblox_string(name_str);
}

std::string read_class(const mem::Process& p, uintptr_t inst) {
    if (!inst) return {};
    uintptr_t desc = p.read<uintptr_t>(inst + off::instance::class_descriptor);
    if (!desc) return {};
    uintptr_t name_str = p.read<uintptr_t>(desc + off::instance::class_name);
    return p.read_roblox_string(name_str);
}

std::vector<uintptr_t> children(const mem::Process& p, uintptr_t inst) {
    std::vector<uintptr_t> out;
    if (!inst) return out;
    uintptr_t vec = p.read<uintptr_t>(inst + off::instance::children_start);
    if (!vec) return out;
    uintptr_t s = p.read<uintptr_t>(vec);
    uintptr_t e = p.read<uintptr_t>(vec + 0x8);
    if (!s || e <= s || (e - s) > (0x4000 * 0x10)) return out;
    const size_t n = static_cast<size_t>((e - s) / 0x10);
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
