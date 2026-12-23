// docs/RE/keyconfig.md#mikupadconfig.
#include "config.h"

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <exception>
#include <string>

namespace config {

std::atomic<uint8_t> SLOTS[model::PHYS];
std::atomic<bool> LOG_INPUT{false};

struct Lock {
    SRWLOCK l = SRWLOCK_INIT;
};
struct Guard {
    SRWLOCK* l;
    explicit Guard(Lock& m) : l(&m.l) { AcquireSRWLockExclusive(l); }
    ~Guard() { ReleaseSRWLockExclusive(l); }
};
static Lock g_mu;
static Lock g_write_mu;
static std::wstring g_dir;
static FILETIME g_stamp{};
static bool g_have_stamp = false;
static FILE* g_log = nullptr;
static uint8_t g_pad[model::PHYS];
static bool g_pad_set = false;

static const std::wstring& dir() {
    if (g_dir.empty()) {
        HMODULE m = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&dir), &m);
        wchar_t buf[4096];
        DWORD n = m ? GetModuleFileNameW(m, buf, 4096) : 0;
        std::wstring p = n && n < 4096 ? std::wstring(buf, n) : L"mods\\MikuPadConfig\\x";
        size_t s = p.find_last_of(L"\\/");
        g_dir = s == std::wstring::npos ? L"." : p.substr(0, s);
    }
    return g_dir;
}

static std::wstring path(const wchar_t* name) { return dir() + L"\\" + name; }

void open_log() {
    for (auto& s : SLOTS) s.store(model::NO_SLOT);
    Guard l(g_mu);
    g_log = _wfopen(path(L"MikuPadConfig.log").c_str(), L"w");
}

void log(const char* fmt, ...) {
    char buf[2048];
    va_list a;
    va_start(a, fmt);
    vsnprintf(buf, sizeof buf, fmt, a);
    va_end(a);
    Guard l(g_mu);
    if (g_log) {
        std::fputs(buf, g_log);
        std::fputc('\n', g_log);
        std::fflush(g_log);
    }
}

static bool read_file(const std::wstring& p, std::string& out) {
    FILE* f = _wfopen(p.c_str(), L"rb");
    if (!f) return false;
    char buf[65536];
    size_t n;
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) out.append(buf, n);
    std::fclose(f);
    return true;
}

bool read_mod_file(const wchar_t* name, std::string& out) { return read_file(path(name), out); }

static bool stamp(const std::wstring& p, FILETIME& t) {
    WIN32_FILE_ATTRIBUTE_DATA d;
    if (!GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &d)) return false;
    t = d.ftLastWriteTime;
    return true;
}

static void apply(const uint8_t pad[model::PHYS]) {
    uint8_t slots[model::PHYS];
    model::assign_slots(pad, slots);
    for (int p = 0; p < model::PHYS; p++) SLOTS[p].store(slots[p]);
    std::memcpy(g_pad, pad, model::PHYS);
    g_pad_set = true;
}

void reload(bool force) {
    std::wstring p = path(L"config.toml");
    FILETIME t{};
    bool have = stamp(p, t);
    {
        Guard l(g_mu);
        bool same = have == g_have_stamp && (!have || CompareFileTime(&t, &g_stamp) == 0);
        if (!force && same) return;
        g_stamp = t;
        g_have_stamp = have;
    }
    std::string text;
    read_file(p, text);
    model::Settings s;
    std::string err;
    bool ok = false;
    try {
        ok = model::parse_config(text, s, err);
    } catch (const std::exception& e) {
        err = e.what();
    }
    if (!ok) {
        log("config.toml not read (%s); keeping the last map", err.c_str());
        return;
    }
    for (const std::string& r : s.rejected) log("ignoring %s", r.c_str());
    {
        Guard l(g_mu);
        apply(s.pad);
    }
    LOG_INPUT.store(s.log_input);
    log("pad map: %s", model::describe(s.pad).c_str());
}

void current(uint8_t out[model::PHYS]) {
    Guard l(g_mu);
    std::memcpy(out, g_pad_set ? g_pad : model::PAD_DEFAULT, model::PHYS);
}

bool loaded() {
    Guard l(g_mu);
    return g_pad_set;
}

struct Job {
    uint8_t pad[model::PHYS];
};

static DWORD WINAPI writer(LPVOID arg) {
    Job* job = static_cast<Job*>(arg);
    std::wstring p = path(L"config.toml"), tmp = path(L"config.toml.tmp");
    Guard w(g_write_mu);
    std::string text;
    read_file(p, text);
    std::string out;
    try {
        out = model::rewrite_pad(text, job->pad);
    } catch (const std::exception& e) {
        log("config.toml NOT written (%s)", e.what());
        delete job;
        return 0;
    }
    bool ok = false;
    if (FILE* f = _wfopen(tmp.c_str(), L"wb")) {
        ok = std::fwrite(out.data(), 1, out.size(), f) == out.size();
        ok = std::fclose(f) == 0 && ok;
    }
    ok = ok && MoveFileExW(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (ok) {
        FILETIME t{};
        if (stamp(p, t)) {
            Guard l(g_mu);
            g_stamp = t;
            g_have_stamp = true;
        }
        log("config.toml written: %s", model::describe(job->pad).c_str());
    } else {
        log("config.toml NOT written (error %lu)", GetLastError());
    }
    delete job;
    return 0;
}

void store(const uint8_t pad[model::PHYS]) {
    {
        Guard l(g_mu);
        apply(pad);
    }
    log("pad map: %s", model::describe(pad).c_str());
    Job* job = new Job;
    std::memcpy(job->pad, pad, model::PHYS);
    HANDLE h = CreateThread(nullptr, 0, writer, job, 0, nullptr);
    if (h) CloseHandle(h);
    else writer(job);
}

}  // namespace config
