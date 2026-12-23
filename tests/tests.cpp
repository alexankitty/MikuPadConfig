// Host tests for the platform-independent parts (model, config, the 1.0.6 screen logic);
// docs/RE/keyconfig.md#mikupadconfig.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <initializer_list>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "../src/model.h"
#include "../src/ps4art.h"
#include "../src/screen.h"

static int g_fail = 0;
#define CHECK(c)                                                         \
    do {                                                                 \
        if (!(c)) {                                                      \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);     \
            g_fail++;                                                    \
        }                                                                \
    } while (0)

using namespace model;

static const uint8_t COMBOS[11] = {3, 5, 9, 6, 10, 12, 7, 11, 13, 14, 15};
static uint8_t group_mask(int g) { return g <= 3 ? uint8_t(1 << g) : g >= 6 ? COMBOS[g - 6] : 0; }

static void button_lists_follow_the_slot_groups() {
    const int note[4] = {3, 2, 0, 1};
    for (int b = 0; b < 4; b++) {
        uint8_t bit = group_mask(note[b]);
        for (int s = 0; s < SLOTS; s++) {
            bool want = (group_mask(SLOT_GROUP[s]) & bit) != 0;
            CHECK(((button_mask(b) >> s) & 1) == want);
        }
    }
    CHECK(button_mask(4) == 0xf00);
    CHECK(button_mask(7) == 0xf000);
    CHECK(button_mask(8) == 0);
}

static void default_slots_are_distinct_per_group() {
    uint8_t s[PHYS];
    assign_slots(PAD_DEFAULT, s);
    CHECK(s[0] == 8 && s[2] == 9 && s[7] == 10 && s[11] == 11);
    CHECK(s[1] == 12 && s[3] == 13 && s[5] == 14 && s[9] == 15);
    CHECK(s[12] == 0 && s[18] == 1);
    CHECK(s[4] == NO_SLOT);
    uint8_t all[PHYS];
    std::memcpy(all, PAD_DEFAULT, PHYS);
    all[0] = 18;
    all[1] = 8;
    all[2] = 8;
    all[3] = 8;
    assign_slots(all, s);
    CHECK(s[0] == 36 && s[1] == 16 && s[2] == 17 && s[3] == 16);
}

// PC FUN_140274520's edge per slot for button b, with the hook's fresh_slots clearing.
struct Edge {
    const uint8_t* slots;
    uint32_t b;
    uint64_t prev = 0;
    uint32_t prev_held = 0;
    bool fix = true;
    uint64_t held_mask = 0;
    uint64_t step(uint32_t held) {
        uint64_t cur = slots_held(slots, held) & button_mask(b);
        if (fix) prev &= ~(fresh_slots(slots, held, prev_held) & button_mask(b));
        uint64_t tap = cur & ~prev;
        prev = cur;
        prev_held = held;
        held_mask = cur;
        return tap;
    }
};

static uint32_t in(std::initializer_list<int> ps) {
    uint32_t m = 0;
    for (int p : ps) m |= 1u << p;
    return m;
}

static void each_input_press_is_a_tap() {
    // L / R / ZL / ZR on cross / square / triangle / circle (user report 2026-11-15).
    uint8_t pad[PHYS];
    std::memcpy(pad, PAD_DEFAULT, PHYS);
    pad[0] = 2, pad[1] = 1, pad[2] = 0, pad[3] = 3;
    uint8_t s[PHYS];
    assign_slots(pad, s);
    const int L = 0, ZR = 3, B = 17, A = 16, DDOWN = 13;
    CHECK(s[L] == s[B]);  // a third input on a two-slot group shares a slot
    Edge cross{s, 1};
    CHECK(cross.step(in({B})) != 0);
    CHECK(cross.step(in({B})) == 0);
    CHECK(cross.step(in({B, L})) != 0);  // second press while the first is held
    CHECK(cross.step(in({B, L})) == 0 && cross.held_mask != 0);
    CHECK(cross.step(in({L})) == 0 && cross.held_mask != 0);  // release one: still held
    CHECK(cross.step(in({L, B})) != 0);                        // re-press
    CHECK(cross.step(0) == 0 && cross.held_mask == 0);
    CHECK(cross.step(in({L, B, DDOWN})) != 0);  // all at once
    CHECK(cross.step(in({L, DDOWN})) == 0);
    CHECK(cross.step(in({L, DDOWN, B})) != 0);
    Edge old{s, 1};
    old.fix = false;
    old.step(in({B}));
    CHECK(old.step(in({B, L})) == 0);  // without the hook's clearing: no tap
    Edge circle{s, 0};
    circle.step(in({A}));
    CHECK(circle.step(in({A, ZR})) != 0);

    // A multi-press function: ZR on cross + circle reaches both buttons.
    pad[3] = 13;
    assign_slots(pad, s);
    Edge c2{s, 1}, o2{s, 0};
    c2.step(in({B}));
    o2.step(in({B}));
    CHECK(c2.step(in({B, ZR})) != 0);
    CHECK(o2.step(in({B, ZR})) != 0);
    CHECK(c2.step(in({ZR})) == 0 && c2.held_mask != 0);

    // A fifth input on slide L shares slot 8 with L.
    std::memcpy(pad, PAD_DEFAULT, PHYS);
    pad[14] = 4;
    assign_slots(pad, s);
    CHECK(s[14] == s[0]);
    Edge slide{s, 4};
    CHECK(slide.step(in({0})) != 0);
    CHECK(slide.step(in({0, 14})) != 0);
    CHECK(slide.step(in({14})) == 0 && slide.held_mask != 0);
}

static void held_maps_through_the_buttons() {
    uint8_t pad[PHYS];
    std::memset(pad, NONE, PHYS);
    pad[17] = 3;
    pad[16] = 10;
    uint8_t slots[PHYS];
    assign_slots(pad, slots);
    uint64_t down[3] = {};
    down[0] |= 1ull << 10;
    uint32_t held = held_inputs(down, false);
    CHECK(held == 1u << 17);
    uint64_t m = slots_held(slots, held);
    CHECK((m & button_mask(0)) == 1ull << 6);
    CHECK((m & button_mask(2)) == 0);
    down[0] |= 1ull << 9;
    m = slots_held(slots, held_inputs(down, false));
    CHECK((m & button_mask(2)) == 1ull << 20);
    CHECK((m & button_mask(0)) == (1ull << 6 | 1ull << 20));
}

static void right_stick_down_ignores_id_157() {
    uint64_t down[3] = {};
    down[2] |= 1ull << (157 - 128);
    CHECK(held_inputs(down, false) == 0);
    CHECK(held_inputs(down, true) == 1u << RSTICK_DOWN);
    down[2] = 1ull << (152 - 128);
    CHECK(held_inputs(down, false) == 1u << 4);
}

static void pad_ids_skip_the_keyboard() {
    CHECK(PAD_IDS[0] == 0x3fff8);
    CHECK(PAD_IDS[1] == 0);
    CHECK(PAD_IDS[2] == 0x3ffull << 24);
    for (int p = 0; p < PHYS; p++) CHECK((PAD_IDS[PHYS_ID[p] / 64] >> (PHYS_ID[p] % 64)) & 1);
}

static std::string read(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

static void config_parses(const char* shipped_path) {
    Settings c;
    std::string err;
    CHECK(parse_config("log_input = true\n[pad]\nface_down = \"circle\"\nzz = \"cross\"\n", c, err));
    CHECK(c.pad[17] == 3);
    CHECK(c.pad[16] == PAD_DEFAULT[16]);
    CHECK(c.rejected.size() == 1);
    CHECK(c.log_input);
    CHECK(parse_config("", c, err));
    CHECK(std::memcmp(c.pad, PAD_DEFAULT, PHYS) == 0);
    CHECK(!parse_config("[pad", c, err));
    CHECK(!parse_config("[pad]\nl = \"all\"\nl = \"none\"\n", c, err));
    CHECK(parse_config("[pad]\nl = 'all' # literal\nr = 3\n", c, err));
    CHECK(c.pad[0] == 18 && c.rejected.size() == 1 && c.rejected[0] == "pad.r = 3");
    std::string shipped = read(shipped_path);
    CHECK(!shipped.empty());
    CHECK(parse_config(shipped, c, err));
    CHECK(c.rejected.empty());
    CHECK(std::memcmp(c.pad, PAD_DEFAULT, PHYS) == 0);
    CHECK(!c.log_input);
}

static void config_toml_edge_cases() {
    Settings c;
    std::string err;
    for (const char* bad : {"[pad]\nl = \"\\uZZZZ\"\n", "[pad]\nl = \"x\\u\"\n", "[pad]\nl = \"x\\u12\"\n",
                            "[pad]\nl = \"\\U00110000\"\n", "[pad]\nl = \"\\uD800\"\n", "[pad]\nl = \"\\q\"\n",
                            "[pad]\nl = \"\\", "[pad]\nl = \"\\\n", "[pad]\nl = \"\"\"a\\ b\"\"\"\n"}) {
        err.clear();
        CHECK(!parse_config(bad, c, err) && !err.empty());
    }
    CHECK(parse_config("\xef\xbb\xbf[pad]\nl = \"all\"\n", c, err) && c.pad[0] == 18);
    CHECK(parse_config("\xef\xbb\xbf# c\r\n[pad]\r\nl = \"all\"\r\n", c, err) && c.pad[0] == 18);
    CHECK(parse_config("a = \"\\b\\f\\e\\x41\\u00e9\\U0001F600\"\n[pad]\nl = \"\\u0061ll\"\n", c, err) && c.pad[0] == 18);
    CHECK(parse_config("d = 1979-05-27 07:32:00Z\nd2 = 1979-05-27T07:32:00\nd3 = 1979-05-27\nt = 07:32\n", c, err));
    CHECK(parse_config("s = \"\"\"a\"\"\"\"\"\ns2 = '''b'''''\ns3 = \"\"\"x \\\n   y\"\"\"\n[pad]\nl = 'all'\n", c, err) &&
          c.pad[0] == 18);
    CHECK(parse_config("t = {\n  a = 1, # c\n  b = [1, 2],\n}\n[pad]\nl = \"all\"\n", c, err) && c.pad[0] == 18);
    std::string with_bom = "\xef\xbb\xbf[pad]\nl = \"none\"\n";
    uint8_t pad[PHYS];
    std::memcpy(pad, PAD_DEFAULT, PHYS);
    pad[0] = 18;
    std::string r = rewrite_pad(with_bom, pad);
    CHECK(r.compare(0, 3, "\xef\xbb\xbf") == 0);
    CHECK(r.find("[pad]") == 3 && r.find("[pad]", 4) == std::string::npos);
    CHECK(parse_config(r, c, err) && std::memcmp(c.pad, pad, PHYS) == 0);
}

static void rewrite_keeps_other_lines(const char* shipped_path) {
    std::string shipped = read(shipped_path);
    uint8_t pad[PHYS];
    std::memcpy(pad, PAD_DEFAULT, PHYS);
    pad[19] = 4;   // face_left -> slide_l
    pad[0] = 18;   // l -> all
    std::string out = rewrite_pad(shipped, pad);
    Settings c;
    std::string err;
    CHECK(parse_config(out, c, err));
    CHECK(std::memcmp(c.pad, pad, PHYS) == 0);
    // Only the two changed lines differ.
    std::vector<std::string> a, b;
    std::stringstream sa(shipped), sb(out);
    for (std::string l; std::getline(sa, l);) a.push_back(l);
    for (std::string l; std::getline(sb, l);) b.push_back(l);
    CHECK(a.size() == b.size());
    int diff = 0;
    for (size_t i = 0; i < a.size() && i < b.size(); i++) diff += a[i] != b[i];
    CHECK(diff == 2);
    CHECK(out.find("face_left = \"slide_l\"") != std::string::npos);
    // Same map back: byte for byte.
    CHECK(rewrite_pad(shipped, PAD_DEFAULT) == shipped);
    // Comments and log_input kept, missing inputs appended to [pad], other tables untouched.
    std::string t = "log_input = true # note\n[pad]\nl = \"none\" # mine\n\n[other]\nx = 1\n";
    std::string r = rewrite_pad(t, pad);
    CHECK(r.find("log_input = true # note") == 0);
    CHECK(r.find("l = \"all\" # mine") != std::string::npos);
    CHECK(r.find("[other]\nx = 1\n") != std::string::npos);
    CHECK(parse_config(r, c, err) && std::memcmp(c.pad, pad, PHYS) == 0 && c.log_input);
    CHECK(r.find("face_left = \"slide_l\"") < r.find("[other]"));
    // No [pad] yet.
    r = rewrite_pad("log_input = false\n", pad);
    CHECK(parse_config(r, c, err) && std::memcmp(c.pad, pad, PHYS) == 0);
    // CRLF kept.
    r = rewrite_pad("[pad]\r\nl = \"none\"\r\n", pad);
    CHECK(r.find("l = \"all\"\r\n") == 0 + std::string("[pad]\r\n").size());
}

static void icons_and_required() {
    int ic[4];
    CHECK(sw::icons(0, ic) == 1 && ic[0] == 2);
    CHECK(sw::icons(5, ic) == 1 && ic[0] == 7);
    CHECK(sw::icons(6, ic) == -1 && sw::icons(7, ic) == -1 && sw::icons(19, ic) == -1);
    CHECK(sw::icons(9, ic) == 2 && ic[0] == 2 && ic[1] == 1);
    CHECK(sw::icons(17, ic) == 3 && ic[0] == 3 && ic[1] == 1 && ic[2] == 0);
    CHECK(sw::icons(18, ic) == 4);
    int m[6];
    CHECK(sw::missing(PAD_DEFAULT, m) == 0);
    uint8_t pad[PHYS];
    std::memset(pad, NONE, PHYS);
    CHECK(sw::missing(pad, m) == 6);
    // Combos and the stick slide functions do not count.
    pad[0] = 18;
    pad[1] = 6;
    pad[2] = 7;
    CHECK(sw::missing(pad, m) == 6);
    std::memcpy(pad, PAD_DEFAULT, PHYS);
    pad[15] = 2;  // dpad_right circle -> cross
    pad[16] = 2;  // face_right circle -> cross
    CHECK(sw::missing(pad, m) == 1 && m[0] == 3);
    // Positions edit the 1.0.6 inputs by position; every button once.
    std::set<int> phys;
    for (const sw::PicEntry& p : sw::PICTURE)
        if (p.key > 2) phys.insert(p.phys);
    CHECK(phys.size() == 12 && !phys.count(4) && !phys.count(11));
    // The list covers functions 0..5, 8..19 once each.
    std::set<int> funcs;
    for (const sw::ListEntry& l : sw::LIST) funcs.insert(l.func);
    CHECK(funcs.size() == 18 && !funcs.count(6) && !funcs.count(7) && funcs.count(19));
    for (int i = 0; i < sw::LIST_N; i++) {
        CHECK(sw::LIST[sw::LIST[i].down].up == i);
    }
}

struct Fake : sw::Engine {
    std::set<int> taps, repeats;
    std::vector<int> callbacks;
    std::vector<sw::Sound> sounds;
    std::map<int, std::string> created;
    std::set<int> ended_layers;
    int sprites = 0;
    float layout = 1.0f;
    std::vector<float> sprite_x;
    std::vector<uint32_t> sprite_ids;
    std::map<int, int> modes;
    float point = 1.0f, last_scale = 0.0f;
    void create(int l, const char* n, int, int mode) override {
        created[l] = n;
        modes[l] = mode;
    }
    void replay(int, int) override {}
    void show(int) override {}
    void hide(int) override {}
    void visible(int, bool) override {}
    void free(int l) override { created.erase(l); }
    bool ended(int l) override { return ended_layers.count(l) > 0; }
    bool placeholder(int comp, const char*, float pos[3], float* op) override {
        pos[0] = pos[1] = pos[2] = 0;
        if (op) *op = 1;
        return created.count(comp) > 0;
    }
    void set_pos(int, const float*) override {}
    float dropped = -1.0f;
    void drop(float y) override { dropped = y; }
    void sprite(uint32_t id, uint32_t, uint32_t, const float* p, float scale, int) override {
        sprites++;
        sprite_ids.push_back(id);
        last_scale = scale;
        sprite_x.push_back(p[0]);
    }
    void sound(sw::Sound s) override { sounds.push_back(s); }
    bool tap(int id) override { return taps.count(id) > 0; }
    bool repeat(int id) override { return repeats.count(id) > 0; }
    void callback(int id) override { callbacks.push_back(id); }
    int style() override { return 0; }
    float scale() override { return layout; }
    float point_scale(int, const char*) override { return point; }
    bool clicking = false;
    int target_comp = -1;
    std::string target;
    bool click() override { return clicking; }
    bool inside(int comp, const char* name, const float*) override { return clicking && comp == target_comp && target == name; }
    void press(sw::Screen& s, int id, bool rep = true) {
        (rep ? repeats : taps).insert(id);
        s.input();
        s.tick();
        repeats.clear();
        taps.clear();
    }
    void click_at(sw::Screen& s, int comp, const char* name) {
        clicking = true;
        target_comp = comp;
        target = name;
        s.input();
        s.tick();
        clicking = false;
        target_comp = -1;
        target.clear();
    }
};

static void screen_navigation() {
    Fake e;
    sw::Screen s(e);
    uint8_t pad[PHYS];
    std::memcpy(pad, PAD_DEFAULT, PHYS);
    s.init(pad);
    CHECK(s.state() == 1 && s.cursor() == 0 && s.missing_count() == 0);
    e.press(s, sw::IN_UP);
    CHECK(s.cursor() == sw::PICTURE_N - 1);
    e.press(s, sw::IN_DOWN);
    CHECK(s.cursor() == 0);
    e.press(s, sw::IN_RIGHT);
    CHECK(s.cursor() == 5);  // Initialize -> D-pad up
    e.press(s, sw::IN_RIGHT);
    CHECK(s.cursor() == 11);  // D-pad up -> X
    e.press(s, sw::IN_LEFT);
    CHECK(s.cursor() == 5);
    e.press(s, sw::IN_LEFT);
    CHECK(s.cursor() == 1);  // -> Complete
    // Back: cursor to Return, callback 2.
    e.press(s, sw::IN_BACK, false);
    CHECK(s.cursor() == sw::RETURN_POS && e.callbacks.size() == 1 && e.callbacks[0] == 2);
    // Initialize: callback 0.
    e.press(s, sw::IN_UP);
    e.press(s, sw::IN_UP);
    CHECK(s.cursor() == 0);
    e.press(s, sw::IN_OK, false);
    CHECK(e.callbacks.back() == 0);
    s.resume();
    // Y (left face, phys 19) -> slide L through the list.
    while (s.cursor() != 12) e.press(s, sw::IN_DOWN);
    e.press(s, sw::IN_OK, false);
    CHECK(s.state() == 3 && s.list_cursor() == 0);
    e.ended_layers.insert(sw::L_LIST);
    s.tick();
    CHECK(s.state() == 4);
    e.ended_layers.clear();
    e.press(s, sw::IN_LEFT);
    CHECK(s.list_cursor() == sw::LIST_N - 1);
    e.press(s, sw::IN_RIGHT);
    e.press(s, sw::IN_RIGHT);
    e.press(s, sw::IN_RIGHT);
    e.press(s, sw::IN_RIGHT);
    e.press(s, sw::IN_RIGHT);
    CHECK(s.list_cursor() == 4 && sw::LIST[4].func == 4);
    e.press(s, sw::IN_UP);
    CHECK(s.list_cursor() == 16);
    e.press(s, sw::IN_DOWN);
    CHECK(s.list_cursor() == 4);
    e.press(s, sw::IN_OK, false);
    CHECK(pad[19] == 4 && s.state() == 5);
    e.ended_layers.insert(sw::L_LISTCUR);
    s.tick();
    CHECK(s.state() == 6);
    e.ended_layers.insert(sw::L_LIST);
    s.tick();
    CHECK(s.state() == 1);
    e.ended_layers.clear();
    // Square is now on D-pad left only; clear it: Complete opens the warning.
    while (s.cursor() != 6) e.press(s, sw::IN_DOWN);
    e.press(s, sw::IN_OK, false);
    e.ended_layers.insert(sw::L_LIST);
    s.tick();
    e.ended_layers.clear();
    for (int i = 0; i < 17; i++) e.press(s, sw::IN_RIGHT);
    CHECK(s.list_cursor() == 17 && sw::LIST[17].func == NONE);
    e.press(s, sw::IN_OK, false);
    CHECK(pad[14] == NONE && s.missing_count() == 1);
    e.ended_layers = {sw::L_LISTCUR, sw::L_LIST};
    s.tick();
    s.tick();
    e.ended_layers.clear();
    CHECK(s.state() == 1);
    while (s.cursor() != 1) e.press(s, sw::IN_UP);
    size_t cbs = e.callbacks.size();
    e.press(s, sw::IN_OK, false);
    CHECK(s.warning_open() && e.callbacks.size() == cbs && s.state() == 1);
    e.press(s, sw::IN_DOWN);
    CHECK(s.cursor() == 1);  // input held by the warning
    e.press(s, sw::IN_OK, false);
    e.ended_layers.insert(sw::L_WARN);
    s.tick();
    e.ended_layers.clear();
    CHECK(!s.warning_open());
    // Back in the list closes it without a change.
    pad[14] = 1;
    s.init(pad);
    CHECK(s.missing_count() == 0);
    while (s.cursor() != 3) e.press(s, sw::IN_DOWN);
    e.press(s, sw::IN_OK, false);
    e.ended_layers.insert(sw::L_LIST);
    s.tick();
    e.ended_layers.clear();
    e.press(s, sw::IN_RIGHT);
    e.press(s, sw::IN_BACK, false);
    CHECK(s.state() == 6 && pad[2] == PAD_DEFAULT[2]);
    e.ended_layers.insert(sw::L_LIST);
    s.tick();
    e.ended_layers.clear();
    // Complete with nothing missing: callback 1 once the menu item's layer ends.
    while (s.cursor() != 1) e.press(s, sw::IN_UP);
    e.press(s, sw::IN_OK, false);
    CHECK(s.state() == 2);
    e.ended_layers.insert(sw::L_SEL0 + 1);
    s.tick();
    CHECK(e.callbacks.back() == 1);
    // Draw: icons for the picture, the sticks and the list.
    e.sprites = 0;
    s.draw();
    CHECK(e.sprites > 12);
    s.exit();
    CHECK(!s.active() && e.created.empty());
}

// docs/RE/keyconfig.md#old-style-screen-in-mikupadconfig.
static void layout_clears_the_pc_heading_and_banner() {
    const float top = sw::LAYOUT_POS[1] + sw::LAYOUT_SCALE * sw::LAYOUT_TOP;
    const float bottom = sw::LAYOUT_POS[1] + sw::LAYOUT_SCALE * sw::LAYOUT_BOTTOM;
    CHECK(top >= 120.0f && bottom <= 916.0f);
    CHECK(std::fabs(sw::LAYOUT_POS[0] + sw::LAYOUT_SCALE * 960.0f - 960.0f) < 0.01f);
    Fake e;
    e.layout = 0.5f;
    sw::Screen s(e);
    uint8_t pad[PHYS];
    std::memcpy(pad, PAD_DEFAULT, PHYS);
    s.init(pad);
    while (s.cursor() != 3) e.press(s, sw::IN_DOWN);
    e.press(s, sw::IN_OK, false);
    e.sprite_x.clear();
    s.draw();
    bool pair = false;
    for (size_t i = 0; i + 2 < e.sprite_x.size(); i++)
        pair |= e.sprite_x[i] == -15.0f && e.sprite_x[i + 1] == 15.0f && e.sprite_x[i + 2] == 0.0f;
    CHECK(pair);
}

static void layout_is_centred_until_the_list_opens() {
    const float edges[2][2] = {{122.0f, 783.0f}, {151.0f, 790.0f}};
    for (bool ps4 : {false, true}) {
        const float drop = sw::LAYOUT_DROP[ps4];
        CHECK(std::fabs((edges[ps4][0] + edges[ps4][1]) / 2.0f + drop - (110.0f + 1000.0f) / 2.0f) <= 1.0f && edges[ps4][1] + drop < 921.0f);
        Fake e;
        sw::Screen s(e);
        uint8_t pad[PHYS];
        std::memcpy(pad, PAD_DEFAULT, PHYS);
        s.init(pad, ps4);
        CHECK(e.dropped == drop);
        while (s.cursor() != 3) e.press(s, sw::IN_DOWN);
        CHECK(e.dropped == drop);
        e.press(s, sw::IN_OK, false);
        CHECK(s.state() == 3 && e.dropped < drop && e.dropped > 0.0f);
        e.ended_layers.insert(sw::L_LIST);
        for (int i = 0; i < sw::SLIDE_FRAMES; i++) {
            const float before = e.dropped;
            s.tick();
            CHECK(e.dropped < before || e.dropped == 0.0f);
        }
        CHECK(s.state() == 4 && e.dropped == 0.0f);
        e.ended_layers.clear();
        e.press(s, sw::IN_BACK, false);
        CHECK(s.state() == 6 && e.dropped > 0.0f && e.dropped < drop);
        for (int i = 0; i < sw::SLIDE_FRAMES; i++) s.tick();
        CHECK(e.dropped == drop);
        s.exit();
        s.init(pad, ps4);
        CHECK(e.dropped == drop);
    }
}

static void screen_mouse() {
    Fake e;
    sw::Screen s(e);
    uint8_t pad[PHYS];
    std::memcpy(pad, PAD_DEFAULT, PHYS);
    s.init(pad);
    e.click_at(s, sw::L_CTRL, "p_config_ctrl_cursor03_c");
    CHECK(s.cursor() == 5 && s.state() == 1 && !e.sounds.empty() && e.sounds.back() == sw::S_SELECT);
    e.click_at(s, sw::L_CTRL, "p_config_ctrl_cursor03_c");
    CHECK(s.state() == 3 && s.list_cursor() == 0 && e.sounds.back() == sw::S_ENTER);
    e.ended_layers.insert(sw::L_LIST);
    s.tick();
    e.ended_layers.clear();
    CHECK(s.state() == 4);
    e.click_at(s, sw::L_CTRL, "p_config_ctrl_cursor03_c");
    CHECK(s.state() == 4 && s.list_cursor() == 0);
    e.click_at(s, sw::L_LIST, "p_config_list05_c");
    CHECK(s.state() == 4 && s.list_cursor() == 0);
    e.click_at(s, sw::L_CTRL, "p_config_list05_c");
    CHECK(s.state() == 4 && s.list_cursor() == 4 && e.sounds.back() == sw::S_SELECT);
    e.click_at(s, sw::L_LIST, "p_config_list10_c");
    CHECK(s.list_cursor() == 7);
    e.click_at(s, sw::L_CTRL, "p_config_list05_c");
    CHECK(s.list_cursor() == 4);
    e.click_at(s, sw::L_CTRL, "p_config_list05_c");
    CHECK(s.state() == 5 && pad[sw::PICTURE[5].phys] == sw::LIST[4].func);
    e.ended_layers = {sw::L_LISTCUR, sw::L_LIST};
    s.tick();
    s.tick();
    e.ended_layers.clear();
    CHECK(s.state() == 1);
    e.click_at(s, sw::L_CTRL, "p_sub_menu_keyconfig_01_c");
    CHECK(s.cursor() == 5);
    size_t cbs = e.callbacks.size();
    e.click_at(s, sw::L_MENU, "p_sub_menu_keyconfig_01_c");
    CHECK(s.cursor() == 0 && e.callbacks.size() == cbs);
    e.click_at(s, sw::L_MENU, "p_sub_menu_keyconfig_01_c");
    CHECK(e.callbacks.size() == cbs + 1 && e.callbacks.back() == 0);
    s.resume();
    pad[14] = NONE;
    pad[19] = NONE;
    s.init(pad);
    CHECK(s.missing_count() == 1);
    e.click_at(s, sw::L_MENU, "p_sub_menu_keyconfig_02_c");
    CHECK(s.cursor() == 1 && !s.warning_open());
    e.click_at(s, sw::L_MENU, "p_sub_menu_keyconfig_02_c");
    CHECK(s.warning_open() && s.state() == 1);
    e.click_at(s, sw::L_CTRL, "p_config_ctrl_cursor03_c");
    CHECK(s.cursor() == 1 && e.sounds.back() == sw::S_DIALOG_CLOSE);
    e.ended_layers.insert(sw::L_WARN);
    s.tick();
    e.ended_layers.clear();
    CHECK(!s.warning_open());
    e.click_at(s, sw::L_CTRL, "nothing_here");
    CHECK(s.cursor() == 1 && s.state() == 1 && !s.warning_open());
}

static void screen_ps4() {
    Fake e;
    e.point = 0.5f;
    sw::Screen s(e);
    uint8_t pad[PHYS];
    std::memcpy(pad, PAD_DEFAULT, PHYS);
    auto drawn = [&](uint32_t id) {
        e.sprite_ids.clear();
        s.draw();
        return std::count(e.sprite_ids.begin(), e.sprite_ids.end(), id) > 0;
    };
    s.init(pad);
    CHECK(!s.ps4() && !drawn(sw::PS4_LINE) && e.last_scale == 1.0f && e.modes[sw::L_CTRL] == 0);
    e.click_at(s, sw::L_CTRL, "p_config_ctrl_cursor14_c");
    CHECK(s.cursor() == 0);
    s.exit();
    s.init(pad, true);
    CHECK(s.ps4() && drawn(sw::PS4_LINE) && e.last_scale == 0.5f && e.modes[sw::L_CTRL] == 2 && e.modes[sw::L_CTRL02] == 2);
    std::set<std::string> cursors;
    for (int i = 3; i < sw::PICTURE_N; i++) {
        cursors.insert(sw::PS4_PICTURE[i].cursor_ph);
        e.click_at(s, sw::L_CTRL, sw::PS4_PICTURE[i].cursor_ph);
        CHECK(s.cursor() == i && s.state() == 1 && drawn(sw::PS4_PICTURE[i].glow));
    }
    CHECK(cursors.size() == 12 && s.cursor() == 14);
    CHECK(sw::ps4_layer(sw::L_CTRL) && sw::ps4_layer(sw::L_NONE0 + 5) && !sw::ps4_layer(sw::L_MENU) && !sw::ps4_layer(sw::L_SEL0) && !sw::ps4_layer(sw::L_WARN));
    s.exit();
    s.init(pad);
    CHECK(!s.ps4() && !drawn(sw::PS4_LINE));
}

static std::string file_text(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), {}};
}

static void ps4_files() {
    auto farc = [](const std::string& name) {
        std::string f = "FArc" + std::string("\0\0\0\0\0\0\0\x10", 8) + name + std::string("\0\0\0\0\x40\0\0\0\x20", 9);
        f[7] = char(f.size() - 8);
        f.resize(0x60);
        return f;
    };
    const std::string good = farc("spr_ps4_custom.bin");
    CHECK(ps4art::farc_ok(good) && !ps4art::farc_ok(good.substr(0, 0x5f)) && !ps4art::farc_ok(farc("spr_ps4_cmn.bin")));
    CHECK(!ps4art::farc_ok("") && !ps4art::farc_ok(std::string(0x60, '\0')) && !ps4art::aet_ok("") && !ps4art::aet_ok(std::string(0x60, '\x10')));
    const std::string dump = "/mnt/storage/mikudata/PS4/Project DIVA Future Tone/rom_ps4_fix/rom/2d/", aet = file_text(dump + "aet_ps4_custom.bin"), spr = file_text(dump + "spr_ps4_custom.farc");
    if (aet.empty() || spr.empty()) return;
    CHECK(ps4art::aet_ok(aet) && !ps4art::aet_ok(aet.substr(0, aet.size() / 2)) && !ps4art::aet_ok(spr));
    CHECK(ps4art::farc_ok(spr) && !ps4art::farc_ok(spr.substr(0, spr.size() / 2)) && !ps4art::farc_ok(aet));
}

static void complete_can_be_refused() {
    Fake e;
    sw::Screen s(e);
    uint8_t pad[PHYS];
    std::memcpy(pad, PAD_DEFAULT, PHYS);
    s.init(pad);
    s.complete_ok = [](void*) { return false; };
    e.press(s, sw::IN_DOWN);
    e.press(s, sw::IN_OK, false);
    CHECK(s.state() == 1 && !s.warning_open());
}

int main(int argc, char** argv) {
    const char* shipped = argc > 1 ? argv[1] : "mod/config.toml";
    button_lists_follow_the_slot_groups();
    default_slots_are_distinct_per_group();
    held_maps_through_the_buttons();
    each_input_press_is_a_tap();
    right_stick_down_ignores_id_157();
    pad_ids_skip_the_keyboard();
    config_parses(shipped);
    config_toml_edge_cases();
    rewrite_keeps_other_lines(shipped);
    icons_and_required();
    screen_navigation();
    layout_is_centred_until_the_list_opens();
    screen_mouse();
    screen_ps4();
    ps4_files();
    complete_can_be_refused();
    layout_clears_the_pc_heading_and_banner();
    if (g_fail) {
        std::printf("%d check(s) failed\n", g_fail);
        return 1;
    }
    std::printf("all tests passed\n");
    return 0;
}
