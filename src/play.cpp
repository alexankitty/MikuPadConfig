// FUN_140274230 (play, input, b) replaced: the original with the pad ids masked out of the input
// object's down set (+0x30), then the configured slots of the held pad inputs, FUN_14027c1e0 for
// new slide slots; a newly held input clears its slot in play +0x68 + 8b (FUN_140274520) as
// 1.0.6 FUN_002b6d00's per-input bits; docs/RE/keyconfig.md#mikupadconfig.
#include "play.h"

#include <windows.h>

#include <atomic>
#include <cstring>
#include <vector>

#include "config.h"
#include "hook.h"
#include "model.h"
#include "pc.h"

namespace play {

std::atomic<uint64_t> CALLS{0};
static std::atomic<uint64_t> LAST[8];
static std::atomic<uint32_t> PREV_HELD[8];
static uintptr_t g_trampoline = 0;

static const uint8_t PROLOGUE[14] = {0x48, 0x89, 0x5c, 0x24, 0x10, 0x48, 0x89, 0x6c, 0x24, 0x20, 0x56, 0x57, 0x41, 0x56};

template <typename T>
static bool rd(uintptr_t addr, T& out) {
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(addr), &out, sizeof(T), &got) &&
           got == sizeof(T);
}

static std::vector<uintptr_t> devices(uintptr_t head_at) {
    std::vector<uintptr_t> out;
    uint64_t head = 0, node = 0;
    if (!rd(head_at, head)) return out;
    if (!rd(head, node)) node = head;
    while (node != head && out.size() < 16) {
        out.push_back(node + 0x10);
        if (!rd(node, node)) break;
    }
    return out;
}

// Right stick down: id 157 unless a Steam Input pad is present (FUN_1402b3d70 at 0x1402b3e67).
static bool rstick_down(const uint64_t down[3]) {
    bool merged = (down[2] >> (157 - 128)) & 1;
    uint64_t mgr = 0;
    if (!rd(pc::PADS, mgr) || mgr == 0) return merged;
    std::vector<uintptr_t> steam = devices(mgr + 8);
    if (steam.empty()) return merged;
    auto bit = [](uintptr_t dev, uintptr_t at) {
        uint64_t w = 0;
        return rd(dev + at, w) && ((w >> 29) & 1);
    };
    for (uintptr_t d : devices(mgr + 0x18))
        if (bit(d, 0x48)) return true;
    for (uintptr_t d : devices(mgr + 0x28))
        if (bit(d, 0x60)) return true;
    for (uintptr_t d : steam) {
        int32_t ry = 0;
        float dz = 0;
        if (rd(d + 0xc8, ry) && rd(d + 0x27c, dz) && ry > int32_t(dz * 1000.0f)) return true;
    }
    return false;
}

static uint64_t hook_fn(uintptr_t play, uintptr_t input, uint32_t b) {
    auto original = reinterpret_cast<uint64_t (*)(uintptr_t, uintptr_t, uint32_t)>(g_trampoline);
    CALLS.fetch_add(1, std::memory_order_relaxed);
    if (input == 0) return original(play, input, b);
    auto* set = reinterpret_cast<volatile uint64_t*>(input + 0x30);
    uint64_t saved[3] = {set[0], set[1], set[2]};
    for (int i = 0; i < 3; i++) set[i] = saved[i] & ~model::PAD_IDS[i];
    uint64_t keys = original(play, input, b);
    for (int i = 0; i < 3; i++) set[i] = saved[i];

    uint8_t slots[model::PHYS];
    for (int p = 0; p < model::PHYS; p++) slots[p] = config::SLOTS[p].load(std::memory_order_relaxed);
    uint32_t held = model::held_inputs(saved, rstick_down(saved));
    uint64_t pad = model::slots_held(slots, held) & model::button_mask(b);
    uint64_t fresh = pad & ~keys;
    if (b < 8) {
        uint32_t prev = PREV_HELD[b].exchange(held, std::memory_order_relaxed);
        uint64_t retap = model::fresh_slots(slots, held, prev) & model::button_mask(b);
        if (retap) *reinterpret_cast<volatile uint64_t*>(play + 0x68 + 8 * b) &= ~retap;
    }
    if (config::LOG_INPUT.load(std::memory_order_relaxed) && b < 8 &&
        LAST[b].exchange(pad, std::memory_order_relaxed) != pad)
        config::log("b %u pad slots %#llx keys %#llx held %#x", b, (unsigned long long)pad,
                    (unsigned long long)keys, held);
    auto slide_held = reinterpret_cast<void (*)(uintptr_t, int)>(pc::SLIDE_HELD);
    for (int s = 8; s < 16; s++)
        if ((fresh >> s) & 1) slide_held(play + (s < 12 ? 0x8e8 : 0x8f8), s);
    return keys | pad;
}

bool install() {
    if (g_trampoline) return true;
    g_trampoline = hook::install(pc::PLAY_INPUT, PROLOGUE, sizeof PROLOGUE, reinterpret_cast<uintptr_t>(&hook_fn));
    return g_trampoline != 0;
}

}  // namespace play
