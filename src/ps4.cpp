// docs/RE/keyconfig.md#ps4-controller-in-mikupadconfig.
#include "ps4.h"

#include <windows.h>

#include <cstdint>
#include <string>

#include "config.h"
#include "pc.h"
#include "ps4art.h"

namespace ps4 {

using pc::at;
using pc::fn;

namespace {

enum State { OFF, LOADING, READY, FAILED };
constexpr uint32_t KEEP_FRAMES = 30;
constexpr ULONGLONG LOAD_MS = 10000;

State g_state = OFF;
bool g_found = false;
bool g_in_use = false;
uint32_t g_frame = 0;
uint32_t g_since = 0;
ULONGLONG g_load_start = 0;

struct PcString {
    char buf[16];
    uint64_t size;
    uint64_t capacity;
};

bool listed(uintptr_t info, uint32_t id) {
    auto find = fn<uintptr_t (*)(uint64_t, uint32_t)>(info);
    return find(0, id) != find(0, 0x7fffffff);
}

bool check() {
    std::string aet, spr;
    const bool has_aet = config::read_mod_file(L"rom\\2d\\aet_ps4_custom.bin", aet), has_spr = config::read_mod_file(L"rom\\2d\\spr_ps4_custom.farc", spr);
    if (!has_aet && !has_spr) return false;
    if (!has_aet || !has_spr) config::log("PS4 controller off: rom/2d/%s is missing", has_aet ? "spr_ps4_custom.farc" : "aet_ps4_custom.bin");
    else if (!ps4art::aet_ok(aet)) config::log("PS4 controller off: rom/2d/aet_ps4_custom.bin is damaged or another file");
    else if (!ps4art::farc_ok(spr)) config::log("PS4 controller off: rom/2d/spr_ps4_custom.farc is damaged or another file");
    else if (!listed(pc::AET_SET_INFO, pc::PS4_AET_SET) || !listed(pc::AET_SCENE_INFO, pc::PS4_SCENE) || !listed(pc::SPR_SET_INFO, pc::PS4_SPR_SET))
        config::log("PS4 controller off: another mod's aet_db / spr_db has no PS4_CUSTOM entries");
    else return true;
    return false;
}

int family(uintptr_t type) {
    auto* in = fn<uint8_t* (*)(int)>(pc::INPUT_GET)(0);
    return in ? fn<int (*)(uint32_t)>(pc::PAD_FAMILY)(*reinterpret_cast<uint32_t*>(in + type)) : pc::FAMILY_KEYBOARD;
}

bool nintendo() {
    const int last = family(pc::INPUT_LAST);
    return (last == pc::FAMILY_KEYBOARD ? family(pc::INPUT_CONNECTED) : last) == pc::FAMILY_SWITCH;
}

bool busy() { return (fn<uint8_t (*)(uint32_t)>(pc::SPR_LOADING)(pc::PS4_SPR_SET) & 1) | (fn<uint8_t (*)(uint32_t)>(pc::AET_LOADING)(pc::PS4_AET_SET) & 1); }

void load() {
    static const char NONE[] = "";
    const char* range[2] = {NONE, NONE};
    PcString path{};
    path.capacity = sizeof path.buf - 1;
    fn<void (*)(uint32_t, const char**)>(pc::SPR_LOAD)(pc::PS4_SPR_SET, range);
    fn<void (*)(uint32_t, PcString*)>(pc::AET_LOAD)(pc::PS4_AET_SET, &path);
    g_state = LOADING;
    g_since = g_frame;
    g_load_start = GetTickCount64();
}

}  // namespace

void poll() {
    if (g_state != LOADING) return;
    if (!busy()) {
        g_state = READY;
        config::log("PS4 controller art loaded (%u frames)", g_frame - g_since);
    } else if (GetTickCount64() - g_load_start > LOAD_MS) {
        drop("its files did not finish loading");
    }
}

void enter() {
    g_in_use = true;
    if (g_state == FAILED) return;
    g_found = g_state != OFF || check();
    if (wanted() && g_state == OFF) load();
}

void leave() {
    g_in_use = false;
    if (g_state == READY) g_since = g_frame;
}

bool wanted() { return g_found && g_state != FAILED && !nintendo(); }

bool loading() {
    if (g_state == OFF) load();
    return g_state == LOADING;
}

bool ready() { return g_state == READY; }

void drop(const char* why) {
    config::log("PS4 controller off: %s", why);
    g_state = FAILED;
}

void frame() {
    g_frame++;
    if (g_in_use) return;
    if (g_state == LOADING) {
        poll();
        g_since = g_state == READY ? g_frame : g_since;
    } else if (g_state == READY && g_frame - g_since > KEEP_FRAMES) {
        fn<void (*)(uint32_t)>(pc::AET_UNLOAD)(pc::PS4_AET_SET);
        fn<void (*)(uint32_t)>(pc::SPR_UNLOAD)(pc::PS4_SPR_SET);
        g_state = OFF;
    }
}

}  // namespace ps4
