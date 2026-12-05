#include "clog.h"
#include <Windows.h>
#include <ShlObj.h>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <ctime>
#include <cstdio>

namespace fs = std::filesystem;

namespace clog {

static std::ofstream g_file;
static std::mutex    g_mtx;
static bool          g_inited = false;

static fs::path log_path() {
    PWSTR p = nullptr;
    SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &p);
    std::wstring w = p ? std::wstring(p) : L"";
    if (p) CoTaskMemFree(p);
    fs::path d = fs::path(w) / L"Cloudy";
    std::error_code ec; fs::create_directories(d, ec);
    return d / L"cloudy.log";
}

void init() {
    std::lock_guard<std::mutex> lk(g_mtx);
    if (g_inited) return;
    fs::path p = log_path();
    std::error_code ec;
    // rotate at 1MB
    if (fs::exists(p, ec) && fs::file_size(p, ec) > 1024 * 1024) {
        fs::path bak = p; bak += L".old";
        fs::remove(bak, ec);
        fs::rename(p, bak, ec);
    }
    g_file.open(p, std::ios::app);
    g_inited = true;
    if (g_file) {
        char buf[64];
        std::time_t t = std::time(nullptr);
        std::tm tm_s{};
        localtime_s(&tm_s, &t);
        std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &tm_s);
        g_file << "\n=== cloudy session start " << buf << " ===\n";
        g_file.flush();
    }
}

void line(const char* tag, const std::string& msg) {
    std::lock_guard<std::mutex> lk(g_mtx);
    if (!g_file.is_open()) return;
    char tbuf[16];
    std::time_t t = std::time(nullptr);
    std::tm tm_s{};
    localtime_s(&tm_s, &t);
    std::strftime(tbuf, sizeof(tbuf), "%H:%M:%S", &tm_s);
    g_file << "[" << tbuf << "] " << tag << " " << msg << "\n";
    g_file.flush();
}

void shutdown() {
    std::lock_guard<std::mutex> lk(g_mtx);
    if (g_file.is_open()) {
        g_file << "=== session end ===\n";
        g_file.close();
    }
    g_inited = false;
}

} // namespace clog
