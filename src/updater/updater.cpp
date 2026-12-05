#include "updater.h"
#include <Windows.h>
#include <winhttp.h>
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <vector>
#include <string>

#pragma comment(lib, "winhttp.lib")

namespace fs = std::filesystem;
using json   = nlohmann::json;

namespace upd {

static std::wstring utf8_to_wide(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
    return w;
}

static std::string wide_to_utf8(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), s.data(), n, nullptr, nullptr);
    return s;
}

// GET via WinHTTP. Returns body on success, empty on failure.
static std::string http_get(const std::wstring& host, const std::wstring& path, bool follow_redirects = true) {
    HINTERNET hSession = WinHttpOpen(L"Cloudy-Updater/1.0",
        WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) return {};

    HINTERNET hConnect = WinHttpConnect(hSession, host.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) { WinHttpCloseHandle(hSession); return {}; }

    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET", path.c_str(), nullptr,
        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!hRequest) {
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        return {};
    }

    // GitHub API requires a User-Agent
    const wchar_t* headers = L"User-Agent: Cloudy-Updater\r\nAccept: application/vnd.github+json";
    WinHttpAddRequestHeaders(hRequest, headers, (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD);

    DWORD redirect_policy = follow_redirects
        ? WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS
        : WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
    WinHttpSetOption(hRequest, WINHTTP_OPTION_REDIRECT_POLICY, &redirect_policy, sizeof(redirect_policy));

    BOOL sent = WinHttpSendRequest(hRequest,
        WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0);
    if (!sent) {
        WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession);
        return {};
    }
    if (!WinHttpReceiveResponse(hRequest, nullptr)) {
        WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession);
        return {};
    }

    std::string body;
    DWORD avail = 0;
    while (WinHttpQueryDataAvailable(hRequest, &avail) && avail > 0) {
        std::vector<char> buf(avail);
        DWORD got = 0;
        if (WinHttpReadData(hRequest, buf.data(), avail, &got) && got > 0) {
            body.append(buf.data(), got);
        } else break;
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return body;
}

// Download a URL directly to disk (streaming). Follows redirects.
static bool http_download(const std::string& url, const fs::path& out_path) {
    // Parse https://host/path
    std::string scheme, host, path;
    if (url.rfind("https://", 0) != 0) return false;
    size_t slash = url.find('/', 8);
    host  = url.substr(8, slash - 8);
    path  = (slash == std::string::npos) ? "/" : url.substr(slash);

    HINTERNET hSession = WinHttpOpen(L"Cloudy-Updater/1.0",
        WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) return false;
    HINTERNET hConnect = WinHttpConnect(hSession, utf8_to_wide(host).c_str(),
        INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) { WinHttpCloseHandle(hSession); return false; }
    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"GET",
        utf8_to_wide(path).c_str(), nullptr,
        WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!hRequest) {
        WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession); return false;
    }

    const wchar_t* ua = L"User-Agent: Cloudy-Updater";
    WinHttpAddRequestHeaders(hRequest, ua, (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD);

    DWORD redirect_policy = WINHTTP_OPTION_REDIRECT_POLICY_ALWAYS;
    WinHttpSetOption(hRequest, WINHTTP_OPTION_REDIRECT_POLICY, &redirect_policy, sizeof(redirect_policy));

    if (!WinHttpSendRequest(hRequest,
            WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(hRequest, nullptr))
    {
        WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession);
        return false;
    }

    std::ofstream of(out_path, std::ios::binary);
    if (!of) {
        WinHttpCloseHandle(hRequest); WinHttpCloseHandle(hConnect); WinHttpCloseHandle(hSession);
        return false;
    }
    DWORD avail = 0;
    while (WinHttpQueryDataAvailable(hRequest, &avail) && avail > 0) {
        std::vector<char> buf(avail);
        DWORD got = 0;
        if (!WinHttpReadData(hRequest, buf.data(), avail, &got) || got == 0) break;
        of.write(buf.data(), got);
    }
    of.close();

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    return fs::exists(out_path) && fs::file_size(out_path) > 1024;
}

// Compare two "v0.12.0"-style semantic versions. Returns >0 if lhs > rhs.
static int cmp_version(const std::string& a, const std::string& b) {
    auto parse = [](const std::string& s){
        std::vector<int> out;
        size_t i = (s.size() > 0 && (s[0] == 'v' || s[0] == 'V')) ? 1 : 0;
        int cur = 0; bool in_num = false;
        for (; i <= s.size(); ++i) {
            if (i == s.size() || s[i] == '.') {
                if (in_num) out.push_back(cur);
                cur = 0; in_num = false;
                if (i == s.size()) break;
            } else if (s[i] >= '0' && s[i] <= '9') {
                cur = cur * 10 + (s[i] - '0');
                in_num = true;
            }
        }
        while (out.size() < 3) out.push_back(0);
        return out;
    };
    auto av = parse(a), bv = parse(b);
    for (size_t i = 0; i < 3; ++i) {
        if (av[i] != bv[i]) return av[i] - bv[i];
    }
    return 0;
}

void check_for_update_blocking(UpdateStatus& out) {
    out.checked = true;
    std::string body = http_get(L"api.github.com", L"/repos/mrbeinz/Cloudy/releases/latest");
    if (body.empty()) { out.check_failed = true; out.error = "no response"; return; }

    try {
        json j = json::parse(body);
        if (!j.contains("tag_name")) { out.check_failed = true; out.error = "no tag_name"; return; }
        std::string latest = j["tag_name"].get<std::string>();
        out.latest_tag = latest;

        if (cmp_version(latest, CLOUDY_VERSION) <= 0) {
            out.update_avail = false;
            return;
        }

        // Find the .exe asset download URL
        if (j.contains("assets") && j["assets"].is_array()) {
            for (auto& a : j["assets"]) {
                if (!a.contains("name")) continue;
                std::string name = a["name"].get<std::string>();
                if (name.size() >= 4 && name.substr(name.size() - 4) == ".exe"
                    && a.contains("browser_download_url")) {
                    out.download_url = a["browser_download_url"].get<std::string>();
                    out.update_avail = true;
                    return;
                }
            }
        }
        out.check_failed = true;
        out.error = "no .exe asset in release";
    } catch (const std::exception& e) {
        out.check_failed = true;
        out.error = e.what();
    }
}

static fs::path self_path() {
    wchar_t buf[MAX_PATH];
    GetModuleFileNameW(nullptr, buf, MAX_PATH);
    return fs::path(buf);
}

bool download_and_self_replace(UpdateStatus& st) {
    if (st.download_url.empty()) return false;

    st.downloading = true;
    fs::path me     = self_path();
    fs::path dir    = me.parent_path();
    fs::path newp   = dir / L"cloudy.new.exe";
    fs::path oldp   = dir / L"cloudy.old.exe";

    if (!http_download(st.download_url, newp)) {
        st.downloading = false;
        st.download_failed = true;
        st.error = "download failed";
        return false;
    }

    // Can't delete running exe, so rename current -> cloudy.old.exe, then
    // rename new -> cloudy.exe, launch it, exit ourselves.
    std::error_code ec;
    fs::remove(oldp, ec);                 // sweep any leftover
    fs::rename(me,   oldp, ec);
    if (ec) {
        st.downloading = false;
        st.download_failed = true;
        st.error = "rename self failed";
        return false;
    }
    fs::rename(newp, me,   ec);
    if (ec) {
        // try to recover
        std::error_code ec2;
        fs::rename(oldp, me, ec2);
        st.downloading = false;
        st.download_failed = true;
        st.error = "install failed";
        return false;
    }

    // Launch the new binary and exit
    STARTUPINFOW si{ sizeof(si) };
    PROCESS_INFORMATION pi{};
    std::wstring cmdline = L"\"" + me.wstring() + L"\"";
    CreateProcessW(nullptr, cmdline.data(), nullptr, nullptr, FALSE, 0,
                   nullptr, dir.c_str(), &si, &pi);
    if (pi.hProcess) CloseHandle(pi.hProcess);
    if (pi.hThread)  CloseHandle(pi.hThread);

    st.download_done = true;
    st.downloading   = false;
    return true;
}

void sweep_old_binary_if_any() {
    fs::path oldp = self_path().parent_path() / L"cloudy.old.exe";
    std::error_code ec;
    fs::remove(oldp, ec);
}

} // namespace upd
