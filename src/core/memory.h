#pragma once
#include <Windows.h>
#include <TlHelp32.h>
#include <cstdint>
#include <string>
#include <vector>
#include <optional>

namespace mem {

class Process {
public:
    bool attach(const std::wstring& exe_name);
    void detach();

    bool read_raw(uintptr_t addr, void* out, size_t size) const;

    template<typename T>
    T read(uintptr_t addr) const {
        T v{};
        read_raw(addr, &v, sizeof(T));
        return v;
    }

    template<typename T>
    std::optional<T> read_safe(uintptr_t addr) const {
        T v{};
        if (!read_raw(addr, &v, sizeof(T))) return std::nullopt;
        return v;
    }

    std::string  read_string (uintptr_t addr, size_t max = 256) const;
    std::wstring read_wstring(uintptr_t addr, size_t max = 256) const;
    std::string  read_roblox_string(uintptr_t addr) const;

    uintptr_t module_base(const std::wstring& name) const;
    size_t    module_size(const std::wstring& name) const;
    std::vector<uint8_t> dump_module(const std::wstring& name) const;

    DWORD  pid()    const { return pid_; }
    HANDLE handle() const { return h_;   }
    bool   alive()  const;

private:
    DWORD  pid_ = 0;
    HANDLE h_   = nullptr;
};

} // namespace mem
