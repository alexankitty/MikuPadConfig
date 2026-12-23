// 1.0.6 old-style Key Config screen (FUN_0083c380 / FUN_00843040 / FUN_008432c0 / FUN_00843700 /
// FUN_00843a00), engine calls behind `Engine`; docs/RE/keyconfig.md#old-style-screen-in-mikupadconfig.
#pragma once
#include <cstdint>

#include "model.h"

namespace sw {

// Layer objects (the 1.0.6 object's handles +0x140 .. +0x1b8).
enum Layer {
    L_MENU,     // sub_menu_keyconfig
    L_CTRL02,   // ctrl_02
    L_CTRL,     // config_ctrl
    L_CURSOR,   // config_ctrl_cursor
    L_LIST,     // config_list
    L_LISTCUR,  // config_list_cursor01 / 02
    L_TXT,      // config_txt01 / 02
    L_WARN,     // config_warning
    L_SEL0,     // per position (+0x148)
    L_NONE0 = L_SEL0 + 15,  // config_list_none (+0x188)
    L_COUNT = L_NONE0 + 6,
};

// FUN_0083c3e0: cursor positions in order (+0xb0).
struct PicEntry {
    int key;
    const char* sel;        // node +0x28
    const char* eff;        // +0x40, in sub_menu_keyconfig (menu) / ctrl_02 (buttons)
    const char* cursor_ph;  // +0x70, in config_ctrl
    const char* func_ph;    // +0x88, in config_ctrl
    int prio;
    uint32_t align;
    int left, right;  // +0xa8 / +0xac
    int phys;         // +0xb0
};
constexpr int PICTURE_N = 15;
extern const PicEntry PICTURE[PICTURE_N];

// Future Tone's DualShock 4, aet_ps4_custom (FT FUN_004f8460); docs/RE/keyconfig.md#ps4-controller-in-mikupadconfig.
struct Ps4Entry {
    const char* cursor_ph;
    const char* glow_ph;
    uint32_t glow;
};
extern const Ps4Entry PS4_PICTURE[PICTURE_N];
constexpr uint32_t PS4_LINE = 0xbf23;
constexpr const char* PS4_LINE_PH = "p_cnt_img_line_c";
bool ps4_layer(int layer);
constexpr int RETURN_POS = 2;  // +0xa8

// FUN_0083e230: list order (+0xe0).
struct ListEntry {
    int key;
    const char* cursor_layer;
    const char* ph;
    bool in_list;  // comp config_list, else config_ctrl
    uint8_t func;
    int up, down;
};
constexpr int LIST_N = 18;
extern const ListEntry LIST[LIST_N];
// Half a cell of the first row / of config_list, Joy-Con art and PS4 art.
extern const float LIST_CELL[2][2][2];

// FUN_0083ded0: display-only stick positions.
struct StickEntry {
    const char* ph;
    uint32_t align;
    uint8_t func;
};
extern const StickEntry STICKS[4];

// FUN_0083f2f0: required single icons (keys 0x13 .. 0x18).
struct Required {
    const char* ph;
    int icon;
};
extern const Required REQUIRED[6];

// FUN_0083f740: icon sprites per melody icon style (FUN_001c6330 +0x28), "+" joiners by count.
extern const uint32_t ICON_SPRITES[9][8];
extern const uint32_t PLUS_SPRITES[3];
constexpr float ICON_SPACING = 60.0f;  // DAT_00c0f06c
constexpr int ICON_PRIO = 0xb, GLOW_PRIO = 8;

// MM+ PC placement of the 1.0.6 layout; docs/RE/keyconfig.md#old-style-screen-in-mikupadconfig.
constexpr float LAYOUT_SCALE = 0.86f;
constexpr float LAYOUT_POS[3] = {960.0f * (1.0f - LAYOUT_SCALE), 64.0f, 0.0f};
constexpr float LAYOUT_TOP = 68.0f, LAYOUT_BOTTOM = 988.0f;
constexpr float LAYOUT_DROP[2] = {102.0f, 84.0f};
constexpr int SLIDE_FRAMES = 10;
float layout_drop(bool ps4, int slide);

// FUN_00845be0: icons of a function; -1 for none.
int icons(uint8_t func, int out[4]);
// FUN_00845f90: REQUIRED indices with no input on that single function.
int missing(const uint8_t pad[model::PHYS], int out[6]);

enum Sound { S_SELECT, S_CANCEL, S_ENTER, S_DIALOG_OPEN, S_DIALOG_CLOSE };

struct Engine {
    virtual ~Engine() = default;
    virtual void create(int layer, const char* name, int prio, int mode) = 0;
    virtual void replay(int layer, int mode) = 0;
    virtual void show(int layer) = 0;
    virtual void hide(int layer) = 0;
    virtual void visible(int layer, bool on) = 0;
    virtual void free(int layer) = 0;
    virtual bool ended(int layer) = 0;
    virtual bool placeholder(int comp, const char* name, float pos[3], float* opacity) = 0;
    virtual void set_pos(int layer, const float pos[3]) = 0;
    virtual void drop(float) {}
    virtual void sprite(uint32_t id, uint32_t color, uint32_t align, const float pos[3], float scale, int prio) = 0;
    virtual void sound(Sound s) = 0;
    virtual bool tap(int id) = 0;
    virtual bool repeat(int id) = 0;
    virtual void callback(int id) = 0;
    virtual int style() = 0;
    virtual float scale() { return 1.0f; }
    virtual float point_scale(int, const char*) { return 1.0f; }
    virtual bool click() { return false; }
    virtual bool inside(int, const char*, const float* = nullptr) { return false; }
};

// Input ids (MM+ PC FUN_14060b9b0's).
enum Input { IN_UP = 3, IN_DOWN = 4, IN_LEFT = 5, IN_RIGHT = 6, IN_BACK = 9, IN_OK = 10 };

class Screen {
public:
    explicit Screen(Engine& e) : e_(e) {}

    // FUN_00845210 (init) / FUN_00845ac0 (resume) / FUN_00845b00(0) (exit).
    void init(uint8_t* pad, bool ps4 = false);
    void resume();
    void exit();
    // FUN_008432a0 then FUN_00843040.
    void input();
    void tick();
    // FUN_00843a00.
    void draw();

    // MM+ PC FUN_14060b9b0's bank check.
    bool (*complete_ok)(void*) = nullptr;
    void* complete_ctx = nullptr;

    int state() const { return state_; }
    int cursor() const { return cursor_; }
    int list_cursor() const { return list_cursor_; }
    bool warning_open() const { return warn_ != 0; }
    int missing_count() const { return missing_n_; }
    bool active() const { return pad_ != nullptr; }
    bool ps4() const { return ps4_; }
    const char* cursor_ph(int i) const { return ps4_ ? PS4_PICTURE[i].cursor_ph : PICTURE[i].cursor_ph; }

private:
    void picture(int mode);   // FUN_00844500
    void warnings(bool on);   // FUN_00844af0
    void help(int mode);      // FUN_00844d10
    void list(int mode);      // FUN_00844e70
    void picture_input();     // FUN_008432c0
    void list_input();        // FUN_00843700
    void open_list();
    void warning_input();
    int picture_hit();
    int list_hit();
    void follow();
    void slide();
    void draw_glow(uint32_t id, const char* ph);
    float icon_scale(int comp, const char* ph) { return ps4_ ? e_.point_scale(comp, ph) : 1.0f; }
    void draw_icons(uint8_t func, const float pos[3], float opacity, uint32_t align, bool centred, bool joiner, float scale);

    Engine& e_;
    uint8_t* pad_ = nullptr;
    bool ps4_ = false;
    int state_ = 0;
    int pic_mode_ = 0;
    int list_mode_ = 0;
    int cursor_ = 0;
    int list_cursor_ = 0;
    int warn_ = 0;
    int slide_ = 0;
    int missing_[6] = {};
    int missing_n_ = 0;
};

}  // namespace sw
