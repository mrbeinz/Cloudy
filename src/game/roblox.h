#pragma once
#include "core/memory.h"
#include "core/offsets.h"
#include <string>
#include <vector>

namespace game {

std::string read_name (const mem::Process& p, uintptr_t inst);
std::string read_class(const mem::Process& p, uintptr_t inst);

std::vector<uintptr_t> children(const mem::Process& p, uintptr_t inst);
uintptr_t find_child  (const mem::Process& p, uintptr_t inst, const std::string& name);
uintptr_t find_service(const mem::Process& p, uintptr_t dm,   const std::string& svc);

} // namespace game
