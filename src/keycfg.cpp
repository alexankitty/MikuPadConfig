// The 1.0.6 old-style screen in MM+ PC's Key Config Controller tab: FUN_14060b9b0 / FUN_14060c730
// thunks (0x140611f90 / 0x140611fa0) replaced, owner callback FUN_140674810 (1.0.6 0x00854780),
// dialog result FUN_1406746c0 (1.0.6 FUN_00854230); docs/RE/keyconfig.md#old-style-screen-in-mikupadconfig.
#include "keycfg.h"

#include <windows.h>

#include <cmath>
#include <cstddef>
#include <cstring>

#include "config.h"
#include "hook.h"
#include "model.h"
#include "pc.h"
#include "ps4.h"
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

bool g_mouse = false;
bool g_click = false;
float g_raw[2] = {};
float g_point[2] = {};
float g_caps[2][4] = {};
bool g_cap_on[2] = {};

void read_click() {
    g_click = false;
    void* in = input_obj();
    if (!g_mouse || !in || !(fn<uint8_t (*)(void*, int)>(pc::MOUSE_TAP)(in, pc::MOUSE_LEFT) & 1)) return;
    auto value = fn<int32_t (*)(void*, int)>(pc::INPUT_VALUE);
    g_raw[0] = float(value(in, pc::MOUSE_X));
    g_raw[1] = float(value(in, pc::MOUSE_Y));
    int32_t res = *fn<int32_t* (*)()>(pc::RES_CURRENT)();
    fn<void (*)(float*, int, const float*, int)>(pc::RES_CONVERT)(g_point, pc::LAYOUT_RES, g_raw, res);
    g_click = true;
}

bool layer_rect(void* o, const char* name, float out[5]) {
    struct Map {
        uint8_t* head;
        uint64_t size;
    } m{};
    m.head = fn<uint8_t* (*)(size_t)>(pc::MAP_NEW)(pc::LAYOUT_NODE);
    if (!m.head) return false;
    for (int k = 0; k < 3; k++) reinterpret_cast<uint8_t**>(m.head)[k] = m.head;
    *reinterpret_cast<uint16_t*>(m.head + 0x18) = 0x101;
    fn<void (*)(Map*, uint32_t)>(pc::LAYOUT_FILL)(&m, *reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(o) + pc::LAYER_HANDLE));
    const uint8_t* r = fn<const uint8_t* (*)(Map*, const char*)>(pc::LAYOUT_FIND)(&m, name);
    const bool found = r != nullptr;
    if (found) {
        float mat[16], pos[2], size[2];
        std::memcpy(mat, r, sizeof mat);
        std::memcpy(pos, r + pc::RECORD_POS, sizeof pos);
        std::memcpy(size, r + pc::RECORD_SIZE, sizeof size);
        float sx = std::hypot(mat[0], mat[1]), sy = std::hypot(mat[4], mat[5]);
        if (!(sx > 0.0f)) sx = 1.0f;
        if (!(sy > 0.0f)) sy = 1.0f;
        out[0] = pos[0];
        out[1] = pos[1];
        out[2] = std::fabs(size[0]) * sx * 0.5f;
        out[3] = std::fabs(size[1]) * sy * 0.5f;
        out[4] = sx;
    }
    uint8_t* node = reinterpret_cast<uint8_t**>(m.head)[1];
    while (!node[0x19]) {
        fn<void (*)(Map*, Map*, uint8_t*)>(pc::MAP_ERASE)(&m, &m, reinterpret_cast<uint8_t**>(node)[2]);
        uint8_t* next = reinterpret_cast<uint8_t**>(node)[0];
        fn<void (*)(void*)>(pc::STRING_FREE)(node + 0x20);
        fn<void (*)(void*, size_t)>(pc::MAP_DELETE)(node, pc::LAYOUT_NODE);
        node = next;
    }
    fn<void (*)(void*, size_t)>(pc::MAP_DELETE)(m.head, pc::LAYOUT_NODE);
    return found;
}

bool point_in(const float r[4]) {
    return std::fabs(g_point[0] - r[0]) <= r[2] && std::fabs(g_point[1] - r[1]) <= r[3];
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

// FUN_14065fcc0 / FUN_14065ff80, FUN_1402928c0; docs/RE/keyconfig.md#old-style-screen-in-mikupadconfig.
const char* const PROBE = "p_config_ctrl01_rc";
int g_layout_moves = -1;
void to_screen(float p[3]) {
    for (int k = 0; k < 2; k++) p[k] = sw::LAYOUT_POS[k] + sw::LAYOUT_SCALE * p[k];
}
float g_drop = 0.0f;
float g_at[sw::L_COUNT][3] = {};
void place(int l, const float pos[3]) {
    const float scale[3] = {sw::LAYOUT_SCALE, sw::LAYOUT_SCALE, 1.0f};
    const float at[3] = {pos[0], pos[1] + g_drop, pos[2]};
    std::memmove(g_at[l], pos, sizeof g_at[l]);
    fn<void (*)(void*, const float*)>(pc::LAYER_POSITION)(obj(l), at);
    fn<void (*)(void*, const float*)>(pc::LAYER_SCALE)(obj(l), scale);
}
bool shifted(int l) {
    return l == sw::L_MENU || l == sw::L_CTRL02 || l == sw::L_CTRL || l == sw::L_LIST || l == sw::L_TXT;
}

// FUN_14065fbc0 / FUN_14065fe60.
bool layer_placeholder(void* o, const char* name, float pos[3], float* opacity) {
    float p[3] = {NAN, NAN, NAN};
    fn<void (*)(void*, const char*, float*)>(pc::LAYER_PLACEHOLDER)(o, name, p);
    if (std::isnan(p[0])) return false;
    std::memcpy(pos, p, sizeof p);
    if (opacity) {
        float c[4] = {1, 1, 1, 1};
        fn<void (*)(void*, const char*, float*)>(pc::LAYER_COLOR)(o, name, c);
        *opacity = c[3];
    }
    return true;
}

// FUN_14060a840's argument as FUN_14060c730 builds it at 0x14060dec7..0x14060e0b1.
struct GlyphArgs {
    float pos[3];
    float scale[3];
    float opacity;
    int32_t prio;
    uint32_t key_caps[3];
    uint32_t zero2c;
    uint32_t zero30;
    uint32_t family[4];  // xb, ps, sw, st
    uint32_t pad44;
    const int32_t* ids_begin;
    const int32_t* ids_end;
    const int32_t* ids_cap;
    uint32_t key_color;
    uint32_t zero64;
    uint32_t zero68;
    float minus_one;
};
static_assert(sizeof(GlyphArgs) == 0x70 && offsetof(GlyphArgs, family) == 0x34 &&
                  offsetof(GlyphArgs, ids_begin) == 0x48 && offsetof(GlyphArgs, key_color) == 0x60,
              "FUN_14060a840 argument layout");

void cap(const float pos[3], float opacity, const int32_t* id, const uint32_t family[4], float rect[4]) {
    GlyphArgs a{};
    std::memcpy(a.pos, pos, sizeof a.pos);
    a.scale[0] = a.scale[1] = a.scale[2] = 1.0f;
    a.opacity = opacity;
    a.prio = 9;
    a.key_caps[0] = 0xe7de;
    a.key_caps[1] = 0xe7df;
    a.key_caps[2] = 0xe7e0;
    std::memcpy(a.family, family, sizeof a.family);
    a.ids_begin = id;
    a.ids_end = a.ids_cap = id + 1;
    a.key_color = 0xff747474;
    a.minus_one = -1.0f;
    float size[4] = {};
    fn<float* (*)(float*, GlyphArgs*)>(pc::KEY_GLYPH)(size, &a);
    rect[0] = pos[0];
    rect[1] = pos[1];
    rect[2] = std::fabs(size[0]) * 0.5f;
    rect[3] = std::fabs(size[1]) * 0.5f;
}

// FUN_14060c730 0x14060de80..0x14060e30b: the tab keys (0xb left of tab 1, 0xc at the header's
// key_help_pc_icon_01), mirrored about the two tabs.
void draw_tab_keys() {
    static const int32_t LEFT = 0xb, RIGHT = 0xc;
    static const uint32_t LEFT_FAMILY[4] = {0xe7dc, 0xe7d6, 0xe7da, 0xe7d8};
    static const uint32_t RIGHT_FAMILY[4] = {0xe7dd, 0xe7d7, 0xe7db, 0xe7d9};
    void* head = reinterpret_cast<void*>(pc::KC_HEAD_LAYER);
    g_cap_on[0] = g_cap_on[1] = false;
    if (!at<uint32_t>(pc::KC_HEAD_LAYER + pc::LAYER_HANDLE)) return;
    float icon[3], t1[3], t2[3], op = 1;
    if (!layer_placeholder(head, "key_help_pc_icon_01", icon, &op)) return;
    if (layer_placeholder(head, "p_tab_01_sel_c", t1, nullptr) &&
        layer_placeholder(head, "p_tab_02_sel_c", t2, nullptr)) {
        float left[3] = {t1[0] + t2[0] - icon[0], t1[1] + t2[1] - icon[1], t1[2] + t2[2] - icon[2]};
        cap(left, op, &LEFT, LEFT_FAMILY, g_caps[0]);
        g_cap_on[0] = true;
    }
    cap(icon, op, &RIGHT, RIGHT_FAMILY, g_caps[1]);
    g_cap_on[1] = true;
}

bool keyboard_click() {
    if (!g_click) return false;
    for (int k = 0; k < 2; k++)
        if (g_cap_on[k] && point_in(g_caps[k])) return true;
    const uintptr_t tab = pc::KC_TAB_LAYERS + pc::LAYER_SIZE;
    return at<uint32_t>(tab + pc::LAYER_HANDLE) &&
           (fn<uint8_t (*)(void*, const float*)>(pc::LAYER_HIT)(reinterpret_cast<void*>(tab), g_raw) & 1);
}

// FUN_14060ff10 with the Controller tab.
void show_heading() {
    for (int i = 0; i < 2; i++) {
        uintptr_t tab = pc::KC_TAB_LAYERS + i * pc::LAYER_SIZE, sel = pc::KC_TAB_SEL_LAYERS + i * pc::LAYER_SIZE;
        if (at<uint32_t>(tab + pc::LAYER_HANDLE))
            fn<void (*)(void*, bool)>(pc::LAYER_VISIBLE)(reinterpret_cast<void*>(tab), i != 0);
        if (at<uint32_t>(sel + pc::LAYER_HANDLE))
            fn<void (*)(void*, bool)>(pc::LAYER_VISIBLE)(reinterpret_cast<void*>(sel), i == 0);
    }
}

struct PcEngine : sw::Engine {
    bool ps4 = false;
    void create(int l, const char* name, int prio, int mode) override {
        free(l);
        fn<void (*)(void*, const char*, int, int, int)>(pc::LAYER_CREATE)(obj(l), name, prio, mode, ps4 && sw::ps4_layer(l) ? int(pc::PS4_SCENE) : pc::SCENE);
        if (!shifted(l) || !handle(l)) return;
        float before[3], after[3];
        bool probe = l == sw::L_CTRL && g_layout_moves < 0 && layer_placeholder(obj(l), PROBE, before, nullptr);
        place(l, sw::LAYOUT_POS);
        if (probe && layer_placeholder(obj(l), PROBE, after, nullptr)) {
            float moved[3] = {before[0], before[1], before[2]};
            to_screen(moved);
            moved[1] += g_drop;
            g_layout_moves = std::fabs(after[1] - moved[1]) < std::fabs(after[1] - before[1]);
            config::log("controller screen at (%.1f, %.1f) scale %.2f (placeholders %s the layer transform: "
                        "%.1f -> %.1f)",
                        sw::LAYOUT_POS[0], sw::LAYOUT_POS[1] + g_drop, sw::LAYOUT_SCALE, g_layout_moves ? "follow" : "ignore",
                        before[1], after[1]);
        }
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
        if (!handle(comp) || !layer_placeholder(obj(comp), name, pos, opacity)) return false;
        if (shifted(comp) && !g_layout_moves) to_screen(pos);
        else if (shifted(comp)) pos[1] -= g_drop;
        return true;
    }
    void set_pos(int l, const float pos[3]) override {
        if (handle(l)) place(l, pos);
    }
    void drop(float y) override {
        g_drop = y;
        for (int l = 0; l < sw::L_COUNT; l++)
            if (l != sw::L_WARN && handle(l)) place(l, g_at[l]);
    }
    void sprite(uint32_t id, uint32_t color, uint32_t align, const float pos[3], float k, int prio) override {
        alignas(16) uint8_t a[0x160];
        std::memset(a, 0, sizeof a);
        fn<void* (*)(void*)>(pc::SPR_INIT)(a);
        fn<void (*)(void*)>(pc::SPR_RESET)(a);
        std::memcpy(a + 4, &id, 4);
        std::memcpy(a + 8, &color, 4);
        std::memcpy(a + 0xc, &align, 4);
        const int32_t res = 0xe;
        std::memcpy(a + 0x1c, &prio, 4);
        std::memcpy(a + 0x20, &res, 4);
        std::memcpy(a + 0x24, &res, 4);
        const float at[3] = {pos[0], pos[1] + g_drop, pos[2]};
        std::memcpy(a + 0x34, at, 12);
        const float scale[2] = {sw::LAYOUT_SCALE * k, sw::LAYOUT_SCALE * k};
        std::memcpy(a + 0x40, scale, 8);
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
    float scale() override { return sw::LAYOUT_SCALE; }
    float point_scale(int comp, const char* name) override {
        float r[5];
        if (!handle(comp) || !layer_rect(obj(comp), name, r)) return 1.0f;
        return shifted(comp) && g_layout_moves ? r[4] / sw::LAYOUT_SCALE : r[4];
    }
    bool click() override { return g_click; }
    bool inside(int comp, const char* name, const float* half) override {
        float r[5];
        if (!g_click || !handle(comp) || !layer_rect(obj(comp), name, r)) return false;
        if (half) std::memcpy(r + 2, half, 2 * sizeof(float));
        if (shifted(comp) && !g_layout_moves) {
            to_screen(r);
            r[1] += g_drop;
            r[2] *= sw::LAYOUT_SCALE;
            r[3] *= sw::LAYOUT_SCALE;
        }
        return point_in(r);
    }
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
    ps4::leave();
    config::log("key config left (%s)", why);
}

void commit(const char* why) {
    uint8_t cur[model::PHYS];
    config::current(cur);
    if (config::loaded() && std::memcmp(cur, g_edit, model::PHYS) == 0) {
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

// FUN_14060b9b0's bank check and error popup.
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
        ps4::leave();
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

void open_screen(bool ps4) {
    g_engine.ps4 = ps4;
    g_screen.complete_ok = &complete_ok;
    g_screen.init(g_edit, ps4);
    float pos[3];
    if (ps4 && !g_engine.placeholder(sw::L_CTRL, PROBE, pos, nullptr)) {
        g_screen.exit();
        ps4::drop("the game did not open its art");
        return open_screen(false);
    }
    config::log("controller picture: %s", ps4 ? "PS4 controller" : "Joy-Con grip");
}

void start_session() {
    construct();
    config::current(g_backup);
    std::memcpy(g_edit, g_backup, model::PHYS);
    g_session = true;
    g_waiting_dialog = false;
    g_dialog_kind = -1;
    ps4::enter();
    config::log("key config entered: %s", model::describe(g_edit).c_str());
}

bool sync() {
    if (!g_session) start_session();
    ps4::poll();
    int32_t tab = at<int32_t>(pc::KC_TAB);
    int32_t popup = at<int32_t>(pc::KC_POPUP);
    if (tab != 0) {
        if (g_screen.active()) close_screen(true);
        return false;
    }
    if (g_screen.active() || popup != 0) return false;
    hide_pc_layers();
    show_heading();
    if (ps4::wanted() && ps4::loading()) return true;
    open_screen(ps4::wanted() && ps4::ready());
    return false;
}

void input_hook() {
    auto original = fn<void (*)()>(pc::KC_INPUT);
    uint32_t gap = g_frame - g_last_input;
    g_last_input = g_frame;
    if (!g_enabled || !kc_up()) return original();
    if (sync()) return;
    if (g_waiting_dialog) {
        if (!g_dialog_done && gap <= 1) return;
        g_waiting_dialog = false;
        if (g_screen.active()) g_screen.resume();
    }
    if (g_screen.active()) {
        read_click();
        const bool idle = g_screen.state() == 1 && !g_screen.warning_open();
        if (at<int32_t>(pc::KC_POPUP) != 0) {
            original();
        } else if (idle && (tap_id(0xb) || tap_id(0xc))) {
            close_screen(true);
            original();
            return;
        } else if (idle && keyboard_click()) {
            close_screen(true);
            at<int32_t>(pc::KC_TAB) = 1;
            fn<void (*)()>(pc::KC_TABS_SHOW)();
            fn<void (*)()>(pc::SE_TAB)();
            config::log("keyboard tab by mouse");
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
    const bool waiting = sync();
    if (waiting) {
        draw_tab_keys();
    } else if (g_screen.active()) {
        g_screen.draw();
        draw_tab_keys();
    } else original(reinterpret_cast<void*>(pc::KC_OWNER));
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
const uint8_t GLYPH_PROLOGUE[19] = {0x48, 0x8b, 0xc4, 0x48, 0x89, 0x58, 0x18, 0x48, 0x89, 0x70,
                                    0x20, 0x55, 0x57, 0x41, 0x54, 0x41, 0x56, 0x41, 0x57};
const uint8_t DIALOG_PROLOGUE[17] = {0x40, 0x53, 0x48, 0x83, 0xec, 0x20, 0x48, 0x8b, 0xd9,
                                     0x85, 0xd2, 0x0f, 0x84, 0xa3, 0x00, 0x00, 0x00};
const uint8_t MOUSE_TAP_PROLOGUE[10] = {0x4c, 0x63, 0xc2, 0x49, 0x81, 0xf8, 0xa2, 0x00, 0x00, 0x00};
const uint8_t INPUT_VALUE_PROLOGUE[8] = {0x83, 0xfa, 0x18, 0x73, 0x0b, 0x48, 0x63, 0xc2};
const uint8_t LAYER_HIT_PROLOGUE[10] = {0x48, 0x89, 0x5c, 0x24, 0x18, 0x57, 0x48, 0x83, 0xec, 0x60};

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
        {pc::KEY_GLYPH, GLYPH_PROLOGUE, sizeof GLYPH_PROLOGUE, "FUN_14060a840"},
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
    g_mouse = hook::shipped_or_hooked(pc::MOUSE_TAP, MOUSE_TAP_PROLOGUE, sizeof MOUSE_TAP_PROLOGUE) &&
              hook::shipped_or_hooked(pc::INPUT_VALUE, INPUT_VALUE_PROLOGUE, sizeof INPUT_VALUE_PROLOGUE) &&
              hook::shipped_or_hooked(pc::LAYER_HIT, LAYER_HIT_PROLOGUE, sizeof LAYER_HIT_PROLOGUE);
    if (!g_mouse) config::log("controller screen mouse off: mouse input code differs (other exe version?)");
    return true;
}

void frame() {
    g_frame++;
    if (g_enabled) ps4::frame();
    if (!g_enabled || !g_session) return;
    if (!kc_up() || g_frame - g_last_draw > 3) end_session(kc_up() ? "no draw" : "owner exit");
}

}  // namespace keycfg
