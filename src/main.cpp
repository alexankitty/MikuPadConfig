// diva_padcfg.dll, the MikuPadConfig DivaModLoader mod; docs/RE/keyconfig.md#mikupadconfig,
// mods/MikuPadConfig/README.md.
#include <windows.h>

#include <atomic>
#include <cstdint>

#include "config.h"
#include "keycfg.h"
#include "pc.h"
#include "play.h"

namespace {

std::atomic<uint32_t> g_frame{0};
bool g_done = false;
bool g_version_ok = false;

bool version_ok() {
    auto base = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
    if (base != pc::IMAGE_BASE) {
        config::log("unknown exe: image base %#llx", (unsigned long long)base);
        return false;
    }
    auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
    auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(base + dos->e_lfanew);
    uint32_t tds = nt->FileHeader.TimeDateStamp, size = nt->OptionalHeader.SizeOfImage;
    if (tds != pc::TIME_DATE_STAMP || size != pc::SIZE_OF_IMAGE) {
        config::log("unknown exe: TimeDateStamp %#x SizeOfImage %#x (want %#x %#x); nothing hooked", tds, size,
                    pc::TIME_DATE_STAMP, pc::SIZE_OF_IMAGE);
        return false;
    }
    return true;
}

// From the game's thread once it runs, retried every second for a minute.
void install(uint32_t frame) {
    if (g_done || frame < 30 || frame % 60 != 0) return;
    if (!g_version_ok) {
        g_version_ok = version_ok();
        if (!g_version_ok) {
            g_done = true;
            return;
        }
    }
    if (play::install()) {
        config::log("play input hook installed");
    } else if (frame < 30 + 60 * 60) {
        return;
    } else {
        config::log("play input hook NOT installed: unexpected code (other exe version?)");
    }
    g_done = true;
    if (keycfg::install()) config::log("controller screen installed");
}

}  // namespace

extern "C" __declspec(dllexport) void Init() {
    config::open_log();
    config::reload(true);
}

extern "C" __declspec(dllexport) void PostInit() {}

extern "C" __declspec(dllexport) void OnFrame(void*) {
    uint32_t frame = g_frame.fetch_add(1);
    install(frame);
    keycfg::frame();
    if (frame % 60 == 0) config::reload(false);
    if (frame % 600 == 0 && config::LOG_INPUT.load())
        config::log("frame %u: %llu play input calls", frame, (unsigned long long)play::CALLS.load());
}

BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) { return TRUE; }
