// The 1.0.6 old-style screen in MM+ PC's Key Config Controller tab: FUN_14060b9b0 / FUN_14060c730
// thunks (0x140611f90 / 0x140611fa0) replaced, owner callback FUN_140674810 (1.0.6 0x00854780),
// dialog result FUN_1406746c0 (1.0.6 FUN_00854230); docs/RE/keyconfig.md#old-style-screen-in-mikupadconfig.
#include "keycfg.h"

#include <windows.h>

#include <cmath>
#include <cstring>

#include "config.h"
#include "hook.h"
#include "model.h"
#include "pc.h"
#include "screen.h"

namespace keycfg {

using pc::at;
using pc::fn;

namespace {

struct alignas(16) LayerObj {
    uint8_t b[0x200];
};
LayerObj g_layers[sw::L_COUNT];
bool g_constructed = false;

void* obj(int l) { return g_layers[l].b; }
uint32_t handle(int l) { return *reinterpret_cast<uint32_t*>(g_layers[l].b + pc::LAYER_HANDLE); }

void* input_obj() { return fn<void* (*)(int)>(pc::INPUT_GET)(0); }
bool tap_id(int id) {
    void* in = input_obj();
    return in && (fn<uint8_t (*)(void*, int)>(pc::INPUT_TAP)(in, id) & 1);
}
bool repeat_id(int id) {
    void* in = input_obj();
    return in && (fn<uint8_t (*)(void*, int)>(pc::INPUT_REPEAT)(in, id) & 1);
}

uint8_t g_edit[model::PHYS];
uint8_t g_backup[model::PHYS];
bool g_session = false;
bool g_enabled = false;
uint32_t g_frame = 0;
uint32_t g_last_draw = 0;
uint32_t g_last_input = 0;
int g_dialog_kind = -1;
bool g_waiting_dialog = false;
bool g_dialog_done = false;
bool g_hidden = false;
uint8_t g_pc_visible[64];

void dialog_result(uintptr_t owner, int r);

struct PcEngine : sw::Engine {
    void create(int l, const char* name, int prio, int mode) override {
        free(l);
        fn<void (*)(void*, const char*, int, int, int)>(pc::LAYER_CREATE)(obj(l), name, prio, mode, pc::SCENE);
    }
    void replay(int l, int mode) override {
        if (handle(l)) fn<void (*)(void*, int)>(pc::LAYER_REPLAY)(obj(l), mode);
    }
    void show(int l) override {
        if (handle(l)) fn<void (*)(void*)>(pc::LAYER_SHOW)(obj(l));
    }
    void hide(int l) override {
        if (handle(l)) fn<void (*)(void*)>(pc::LAYER_HIDE)(obj(l));
    }
    void visible(int l, bool on) override {
        if (handle(l)) fn<void (*)(void*, bool)>(pc::LAYER_VISIBLE)(obj(l), on);
    }
    void free(int l) override {
        if (handle(l)) fn<void (*)(void*)>(pc::LAYER_FREE)(obj(l));
    }
    bool ended(int l) override { return fn<uint8_t (*)(void*)>(pc::LAYER_ENDED)(obj(l)) & 1; }
    bool placeholder(int comp, const char* name, float pos[3], float* opacity) override {
        if (!handle(comp)) return false;
        float p[3] = {NAN, NAN, NAN};
        fn<void (*)(void*, const char*, float*)>(pc::LAYER_PLACEHOLDER)(obj(comp), name, p);
        if (std::isnan(p[0])) return false;
        std::memcpy(pos, p, sizeof p);
        if (opacity) {
            float c[4] = {1, 1, 1, 1};
            fn<void (*)(void*, const char*, float*)>(pc::LAYER_COLOR)(obj(comp), name, c);
            *opacity = c[3];
        }
        return true;
    }
    void set_pos(int l, const float pos[3]) override {
        if (handle(l)) fn<void (*)(void*, const float*)>(pc::LAYER_POSITION)(obj(l), pos);
    }
    void sprite(uint32_t id, uint32_t color, uint32_t align, const float pos[3]) override {
        alignas(16) uint8_t a[0x160];
        std::memset(a, 0, sizeof a);
        fn<void* (*)(void*)>(pc::SPR_INIT)(a);
        fn<void (*)(void*)>(pc::SPR_RESET)(a);
        std::memcpy(a + 4, &id, 4);
        std::memcpy(a + 8, &color, 4);
        std::memcpy(a + 0xc, &align, 4);
        const int32_t prio = 0xb, res = 0xe;
        std::memcpy(a + 0x1c, &prio, 4);
        std::memcpy(a + 0x20, &res, 4);
        std::memcpy(a + 0x24, &res, 4);
        std::memcpy(a + 0x34, pos, 12);
        fn<void (*)(void*)>(pc::SPR_DRAW)(a);
        fn<void (*)(void*)>(pc::SPR_RELEASE)(a + 0x158);
    }
    void sound(sw::Sound s) override {
        switch (s) {
            case sw::S_SELECT: fn<void (*)()>(pc::SE_SELECT)(); break;
            case sw::S_CANCEL: fn<void (*)()>(pc::SE_CANCEL)(); break;
            case sw::S_ENTER: fn<void (*)()>(pc::SE_ENTER)(); break;
            case sw::S_DIALOG_OPEN:
            case sw::S_DIALOG_CLOSE:
                fn<void (*)(int, const char*, float)>(pc::SE_NAMED)(
                    1, reinterpret_cast<const char*>(s == sw::S_DIALOG_OPEN ? pc::SE_DIALOG_OPEN : pc::SE_DIALOG_CLOSE),
                    at<float>(pc::SE_VOLUME));
                break;
        }
    }
    bool tap(int id) override { return tap_id(id); }
    bool repeat(int id) override { return repeat_id(id); }
    void callback(int id) override;
    int style() override { return at<int32_t>(pc::OPTIONS + 0x28); }
};

PcEngine g_engine;
sw::Screen g_screen(g_engine);

uintptr_t owner() { return at<uintptr_t>(pc::KC_OWNER); }
bool kc_up() { return at<uintptr_t>(pc::KC_CALLBACK) == pc::OWNER_CALLBACK_FN && owner() != 0; }

void hide_pc_layers() {
    if (g_hidden) return;
    int n = 0;
    for (const auto& r : pc::KC_LAYERS)
        for (int k = 0; k < r.count; k++, n++) {
            uint32_t h = at<uint32_t>(r.first + k * pc::LAYER_SIZE + pc::LAYER_HANDLE);
            g_pc_visible[n] = h && (fn<uint8_t (*)(uint32_t)>(pc::AET_GET_VISIBLE)(h) & 1);
            if (h) fn<void (*)(uint32_t, bool)>(pc::AET_SET_VISIBLE)(h, false);
        }
    g_hidden = true;
}

void restore_pc_layers() {
    if (!g_hidden) return;
    int n = 0;
    for (const auto& r : pc::KC_LAYERS)
        for (int k = 0; k < r.count; k++, n++) {
            uint32_t h = at<uint32_t>(r.first + k * pc::LAYER_SIZE + pc::LAYER_HANDLE);
            if (h && g_pc_visible[n]) fn<void (*)(uint32_t, bool)>(pc::AET_SET_VISIBLE)(h, true);
        }
    g_hidden = false;
}

void construct() {
    if (g_constructed) return;
    for (auto& l : g_layers) fn<void* (*)(void*)>(pc::LAYER_CTOR)(l.b);
    g_constructed = true;
}

void close_screen(bool restore) {
    if (g_screen.active()) g_screen.exit();
    if (restore) restore_pc_layers();
    else g_hidden = false;
}

void end_session(const char* why) {
    close_screen(false);
    g_session = false;
    g_waiting_dialog = false;
    g_dialog_kind = -1;
    config::log("key config left (%s)", why);
}

void commit(const char* why) {
    uint8_t cur[model::PHYS];
    config::current(cur);
    if (std::memcmp(cur, g_edit, model::PHYS) == 0) {
        config::log("%s: map unchanged", why);
        return;
    }
    config::log("%s: storing the edited map", why);
    config::store(g_edit);
}

// FUN_14060b9b0's Back rule over one bank.
bool bank_ok(uintptr_t bank) {
    auto u = [&](int s) { return at<uint32_t>(bank + 4 * s) == 0xffff; };
    for (int g = 0; g < 4; g++)
        if (u(2 * g) && u(2 * g + 1)) return false;
    if (u(8) && u(9) && u(10) && u(11)) return false;
    if (u(12) && u(13) && u(14) && u(15)) return false;
    return true;
}

// Complete also stores the PC banks (the Keyboard tab's edits); FUN_14060b9b0's error popup if not.
bool complete_ok(void*) {
    if (bank_ok(pc::KC_PAD_BANK) && bank_ok(pc::KC_KEY_BANK)) return true;
    at<int32_t>(pc::KC_POPUP) = 1;
    at<uint8_t>(pc::KC_POPUP_CLOSING) = 0;
    fn<void (*)(void*, const char*, int, int, int)>(pc::LAYER_CREATE)(
        reinterpret_cast<void*>(pc::KC_POPUP_LAYER), reinterpret_cast<const char*>(pc::STR_SUB_BASE_BG_03), 0x14, 1,
        pc::SCENE);
    fn<void (*)(void*)>(pc::LAYER_SHOW)(reinterpret_cast<void*>(pc::KC_POPUP_LAYER));
    g_engine.sound(sw::S_DIALOG_OPEN);
    config::log("complete: PC key banks incomplete, error popup");
    return false;
}

void PcEngine::callback(int id) {
    if (!kc_up()) {
        config::log("callback %d skipped: Key Config owner not as expected", id);
        return;
    }
    auto cb = fn<void (*)(uintptr_t, int)>(at<uintptr_t>(pc::KC_CALLBACK));
    uintptr_t o = owner();
    if (id == 0 || id == 2) {
        uintptr_t c = at<uintptr_t>(o + 0x1b0);
        if (c && at<uintptr_t>(c + 0x10) == pc::OWNER_DIALOG_FN) {
            at<uintptr_t>(c + 0x10) = reinterpret_cast<uintptr_t>(&dialog_result);
            g_dialog_kind = id;
        } else {
            config::log("dialog callback not as expected; dialog %d runs the PC's own result", id);
        }
        g_waiting_dialog = true;
        g_dialog_done = false;
        config::log("dialog %d (%s)", id, id == 0 ? "restore defaults" : "discard changes");
        cb(o, id);
    } else if (id == 1) {
        commit("complete");
        fn<void (*)()>(pc::KC_STORE)();
        close_screen(false);
        g_session = false;
        config::log("key config left (complete)");
        cb(o, 1);
    }
}

void dialog_result(uintptr_t o, int r) {
    uintptr_t c = at<uintptr_t>(o + 0x1b0);
    if (c) at<uintptr_t>(c + 0x10) = pc::OWNER_DIALOG_FN;
    int kind = g_dialog_kind;
    g_dialog_kind = -1;
    g_dialog_done = true;
    config::log("dialog %d result %d", kind, r);
    if (kind == 0 && r == 0) {
        std::memcpy(g_edit, model::PAD_DEFAULT, model::PHYS);
        at<int32_t>(o + 0x10) = 1;
        fn<void (*)()>(pc::SE_ENTER)();
        return;
    }
    if (kind == 2 && r == 1) std::memcpy(g_edit, g_backup, model::PHYS);
    fn<void (*)(uintptr_t, int)>(pc::OWNER_DIALOG_FN)(o, r);
}

void start_session() {
    construct();
    config::current(g_backup);
    std::memcpy(g_edit, g_backup, model::PHYS);
    g_session = true;
    g_waiting_dialog = false;
    g_dialog_kind = -1;
    config::log("key config entered: %s", model::describe(g_edit).c_str());
}

void sync() {
    if (!g_session) start_session();
    int32_t tab = at<int32_t>(pc::KC_TAB);
    int32_t popup = at<int32_t>(pc::KC_POPUP);
    if (tab != 0) {
        if (g_screen.active()) close_screen(true);
        return;
    }
    if (!g_screen.active() && popup == 0) {
        hide_pc_layers();
        g_screen.complete_ok = &complete_ok;
        g_screen.init(g_edit);
    }
}

void input_hook() {
    auto original = fn<void (*)()>(pc::KC_INPUT);
    uint32_t gap = g_frame - g_last_input;
    g_last_input = g_frame;
    if (!g_enabled || !kc_up()) return original();
    sync();
    if (g_waiting_dialog) {
        if (!g_dialog_done && gap <= 1) return;
        g_waiting_dialog = false;
        if (g_screen.active()) g_screen.resume();
    }
    if (g_screen.active()) {
        if (at<int32_t>(pc::KC_POPUP) != 0) {
            original();
        } else if (g_screen.state() == 1 && !g_screen.warning_open() && (tap_id(0xb) || tap_id(0xc))) {
            close_screen(true);
            original();
            return;
        } else {
            g_screen.input();
        }
        if (g_screen.active()) g_screen.tick();
        return;
    }
    uintptr_t before = at<uintptr_t>(pc::KC_CALLBACK);
    original();
    if (before && !at<uintptr_t>(pc::KC_CALLBACK)) {
        int m[6];
        if (sw::missing(g_edit, m) == 0) commit("back");
        else config::log("back: edited map lacks a required function, not stored");
        end_session("back");
    }
}

void draw_hook() {
    auto original = fn<void (*)(void*)>(pc::KC_DRAW);
    g_last_draw = g_frame;
    if (!g_enabled || !kc_up()) return original(reinterpret_cast<void*>(pc::KC_OWNER));
    sync();
    if (g_screen.active()) g_screen.draw();
    else original(reinterpret_cast<void*>(pc::KC_OWNER));
}

const uint8_t INPUT_THUNK[16] = {0xe9, 0x1b, 0x9a, 0xff, 0xff, 0xcc, 0xcc, 0xcc,
                                 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc};
const uint8_t DRAW_THUNK[16] = {0x48, 0x8d, 0x0d, 0x09, 0xfb, 0x5e, 0x0c, 0xe9,
                                0x84, 0xa7, 0xff, 0xff, 0xcc, 0xcc, 0xcc, 0xcc};
const uint8_t OWNER_THUNK[5] = {0xe9, 0xfb, 0xd3, 0xf9, 0xff};
const uint8_t INPUT_PROLOGUE[9] = {0x4c, 0x8b, 0xdc, 0x53, 0x57, 0x48, 0x83, 0xec, 0x58};
const uint8_t DRAW_PROLOGUE[15] = {0x48, 0x8b, 0xc4, 0x48, 0x89, 0x58, 0x08, 0x48,
                                   0x89, 0x70, 0x10, 0x48, 0x89, 0x78, 0x18};
const uint8_t CALLBACK_PROLOGUE[13] = {0x40, 0x53, 0x48, 0x83, 0xec, 0x20, 0x48, 0x8b, 0xd9, 0x85, 0xd2, 0x74, 0x2a};
const uint8_t DIALOG_PROLOGUE[17] = {0x40, 0x53, 0x48, 0x83, 0xec, 0x20, 0x48, 0x8b, 0xd9,
                                     0x85, 0xd2, 0x0f, 0x84, 0xa3, 0x00, 0x00, 0x00};

}  // namespace

bool install() {
    struct Check {
        uintptr_t at;
        const uint8_t* bytes;
        size_t n;
        const char* what;
    } checks[] = {
        {pc::KC_INPUT_THUNK, INPUT_THUNK, sizeof INPUT_THUNK, "input thunk 0x140611f90"},
        {pc::KC_DRAW_THUNK, DRAW_THUNK, sizeof DRAW_THUNK, "draw thunk 0x140611fa0"},
        {pc::OWNER_INPUT_THUNK, OWNER_THUNK, sizeof OWNER_THUNK, "owner thunk 0x140674b90"},
        {pc::OWNER_DRAW_THUNK, OWNER_THUNK, sizeof OWNER_THUNK, "owner thunk 0x140674ba0"},
        {pc::KC_INPUT, INPUT_PROLOGUE, sizeof INPUT_PROLOGUE, "FUN_14060b9b0"},
        {pc::KC_DRAW, DRAW_PROLOGUE, sizeof DRAW_PROLOGUE, "FUN_14060c730"},
        {pc::OWNER_CALLBACK_FN, CALLBACK_PROLOGUE, sizeof CALLBACK_PROLOGUE, "FUN_140674810"},
        {pc::OWNER_DIALOG_FN, DIALOG_PROLOGUE, sizeof DIALOG_PROLOGUE, "FUN_1406746c0"},
    };
    for (const Check& c : checks)
        if (!hook::bytes_equal(c.at, c.bytes, c.n)) {
            config::log("controller screen off: %s differs (other exe version?)", c.what);
            return false;
        }
    if (!hook::patch_thunk(pc::KC_INPUT_THUNK, INPUT_THUNK, sizeof INPUT_THUNK,
                           reinterpret_cast<uintptr_t>(&input_hook)) ||
        !hook::patch_thunk(pc::KC_DRAW_THUNK, DRAW_THUNK, sizeof DRAW_THUNK, reinterpret_cast<uintptr_t>(&draw_hook))) {
        config::log("controller screen off: thunk patch failed");
        return false;
    }
    g_enabled = true;
    return true;
}

void frame() {
    g_frame++;
    if (!g_enabled || !g_session) return;
    if (!kc_up() || g_frame - g_last_draw > 3) end_session(kc_up() ? "no draw" : "owner exit");
}

}  // namespace keycfg
