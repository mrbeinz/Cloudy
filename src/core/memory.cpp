#include "memory.h"
#include <Psapi.h>

#pragma comment(lib, "Psapi.lib")

namespace mem {

static DWORD find_pid(const std::wstring& exe) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{ sizeof(pe) };
    DWORD pid = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, exe.c_str()) == 0) {
                pid = pe.th32ProcessID; break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

bool Process::attach(const std::wstring& exe) {
    detach();
    pid_ = find_pid(exe);
    if (!pid_) return false;
    h_ = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, pid_);
    if (!h_) { pid_ = 0; return false; }
    return true;
}

void Process::detach() {
    if (h_) CloseHandle(h_);
    h_ = nullptr;
    pid_ = 0;
}

bool Process::alive() const {
    if (!h_) return false;
    DWORD code = 0;
    return GetExitCodeProcess(h_, &code) && code == STILL_ACTIVE;
}

bool Process::read_raw(uintptr_t addr, void* out, size_t size) const {
    if (!h_ || !addr) return false;
    SIZE_T got = 0;
    return ReadProcessMemory(h_, (LPCVOID)addr, out, size, &got) && got == size;
}

std::string Process::read_string(uintptr_t addr, size_t max) const {
    std::string s; s.resize(max);
    if (!read_raw(addr, s.data(), max)) return {};
    s.resize(strnlen(s.c_str(), max));
    return s;
}

std::wstring Process::read_wstring(uintptr_t addr, size_t max) const {
    std::wstring s; s.resize(max);
    if (!read_raw(addr, s.data(), max * sizeof(wchar_t))) return {};
    s.resize(wcsnlen(s.c_str(), max));
    return s;
}

// MSVC std::string SSO layout:
//   [0x00] union { char buf[16]; char* ptr; }
//   [0x10] size_t size
//   [0x18] size_t capacity
std::string Process::read_roblox_string(uintptr_t addr) const {
    if (!addr) return {};
    uint64_t size = read<uint64_t>(addr + 0x10);
    if (size == 0 || size > 1024) return {};
    if (size < 0x10) {
        char buf[16]{};
        read_raw(addr, buf, 16);
        return std::string(buf, (size_t)size);
    }
    uintptr_t p = read<uintptr_t>(addr);
    return read_string(p, (size_t)size);
}

uintptr_t Process::module_base(const std::wstring& name) const {
    HMODULE mods[1024]; DWORD cb = 0;
    if (!EnumProcessModulesEx(h_, mods, sizeof(mods), &cb, LIST_MODULES_ALL)) return 0;
    const DWORD n = cb / sizeof(HMODULE);
    for (DWORD i = 0; i < n; ++i) {
        wchar_t base[MAX_PATH];
        if (GetModuleBaseNameW(h_, mods[i], base, MAX_PATH)) {
            if (_wcsicmp(base, name.c_str()) == 0) return (uintptr_t)mods[i];
        }
    }
    return 0;
}

size_t Process::module_size(const std::wstring& name) const {
    HMODULE mods[1024]; DWORD cb = 0;
    if (!EnumProcessModulesEx(h_, mods, sizeof(mods), &cb, LIST_MODULES_ALL)) return 0;
    const DWORD n = cb / sizeof(HMODULE);
    for (DWORD i = 0; i < n; ++i) {
        wchar_t base[MAX_PATH];
        if (GetModuleBaseNameW(h_, mods[i], base, MAX_PATH) && _wcsicmp(base, name.c_str()) == 0) {
            MODULEINFO mi{};
            if (GetModuleInformation(h_, mods[i], &mi, sizeof(mi))) return mi.SizeOfImage;
        }
    }
    return 0;
}

std::vector<uint8_t> Process::dump_module(const std::wstring& name) const {
    uintptr_t b = module_base(name);
    size_t    s = module_size(name);
    if (!b || !s) return {};
    std::vector<uint8_t> buf(s);
    read_raw(b, buf.data(), s);
    return buf;
}

} // namespace mem
