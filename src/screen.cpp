// 1.0.6 FUN_0083c3e0 / FUN_0083ded0 / FUN_0083e230 / FUN_0083f2f0 / FUN_0083f740 (tables),
// FUN_00845210 / FUN_00845ac0 / FUN_00845b00, FUN_00843040, FUN_008432c0, FUN_00843100,
// FUN_008431f0, FUN_00843700, FUN_00844500, FUN_00844af0, FUN_00844d10, FUN_00844e70,
// FUN_00845120, FUN_00845be0, FUN_00845f90, FUN_00843a30, FUN_008440f0;
// docs/RE/keyconfig.md#old-style-screen-in-mikupadconfig.
#include "screen.h"

namespace sw {

const PicEntry PICTURE[PICTURE_N] = {
    {0, "sub_menu_Initialize", "p_sub_menu_keyconfig_01_c", "", "", 0xc, 0, 0xb, 5, 0x14},
    {1, "sub_menu_comp", "p_sub_menu_keyconfig_02_c", "", "", 0xc, 0, 0xb, 5, 0x14},
    {2, "sub_menu_return", "p_sub_menu_keyconfig_03_c", "", "", 0xc, 0, 0xb, 5, 0x14},
    {0xb, "custom_cnt_l_sel", "p_cnt_eff_9_c", "p_config_ctrl_cursor01_c", "p_config_ctrl01_rc", 8, 0x800000, 1, 9, 2},
    {0xc, "custom_cnt_l_sel", "p_cnt_eff_9_c", "p_config_ctrl_cursor02_c", "p_config_ctrl02_rc", 8, 0x800000, 1, 10, 0},
    {3, "custom_cnt_up_sel", "p_cnt_eff_1_c", "p_config_ctrl_cursor03_c", "p_config_ctrl03_rc", 8, 0x800000, 1, 11, 12},
    {4, "custom_cnt_left_sel", "p_cnt_eff_2_c", "p_config_ctrl_cursor04_c", "p_config_ctrl04_rc", 8, 0x800000, 1, 12, 14},
    {5, "custom_cnt_down_sel", "p_cnt_eff_3_c", "p_config_ctrl_cursor05_c", "p_config_ctrl05_rc", 8, 0x800000, 1, 13, 13},
    {6, "custom_cnt_right_sel", "p_cnt_eff_4_c", "p_config_ctrl_cursor06_c", "p_config_ctrl06_rc", 8, 0x800000, 1, 14, 15},
    {0xd, "custom_cnt_r_sel", "p_cnt_eff_10_c", "p_config_ctrl_cursor07_c", "p_config_ctrl09_lc", 8, 0x200000, 3, 1, 3},
    {0xe, "custom_cnt_r_sel", "p_cnt_eff_10_c", "p_config_ctrl_cursor08_c", "p_config_ctrl10_lc", 8, 0x200000, 4, 1, 1},
    {7, "custom_cnt_x_sel", "p_cnt_eff_5_c", "p_config_ctrl_cursor09_c", "p_config_ctrl11_lc", 8, 0x200000, 5, 1, 0x12},
    {8, "custom_cnt_y_sel", "p_cnt_eff_6_c", "p_config_ctrl_cursor10_c", "p_config_ctrl12_lc", 8, 0x200000, 6, 1, 0x13},
    {9, "custom_cnt_b_sel", "p_cnt_eff_7_c", "p_config_ctrl_cursor11_c", "p_config_ctrl13_lc", 8, 0x200000, 7, 1, 0x11},
    {0xa, "custom_cnt_a_sel", "p_cnt_eff_8_c", "p_config_ctrl_cursor12_c", "p_config_ctrl14_lc", 8, 0x200000, 8, 1, 0x10},
};

const Ps4Entry PS4_PICTURE[PICTURE_N] = {
    {"", "", 0},
    {"", "", 0},
    {"", "", 0},
    {"p_config_ctrl_cursor01_c", "p_cnt_eff_14_c", 0xbf2d},
    {"p_config_ctrl_cursor02_c", "p_cnt_eff_13_c", 0xbf2c},
    {"p_config_ctrl_cursor03_c", "p_cnt_eff_5_c", 0xbf27},
    {"p_config_ctrl_cursor04_c", "p_cnt_eff_6_c", 0xbf28},
    {"p_config_ctrl_cursor05_c", "p_cnt_eff_7_c", 0xbf27},
    {"p_config_ctrl_cursor06_c", "p_cnt_eff_8_c", 0xbf28},
    {"p_config_ctrl_cursor09_c", "p_cnt_eff_16_c", 0xbf2d},
    {"p_config_ctrl_cursor10_c", "p_cnt_eff_15_c", 0xbf2c},
    {"p_config_ctrl_cursor11_c", "p_cnt_eff_1_c", 0xbf26},
    {"p_config_ctrl_cursor12_c", "p_cnt_eff_2_c", 0xbf26},
    {"p_config_ctrl_cursor13_c", "p_cnt_eff_3_c", 0xbf26},
    {"p_config_ctrl_cursor14_c", "p_cnt_eff_4_c", 0xbf26},
};

bool ps4_layer(int l) {
    return l == L_CTRL02 || l == L_CTRL || l == L_CURSOR || l == L_LIST || l == L_LISTCUR || l == L_TXT || (l >= L_NONE0 && l < L_COUNT);
}

const ListEntry LIST[LIST_N] = {
    {19, "config_list_cursor01", "p_config_list01_c", false, 0, 12, 6},
    {20, "config_list_cursor01", "p_config_list02_c", false, 1, 13, 7},
    {21, "config_list_cursor01", "p_config_list03_c", false, 2, 14, 8},
    {22, "config_list_cursor01", "p_config_list04_c", false, 3, 15, 9},
    {23, "config_list_cursor01", "p_config_list05_c", false, 4, 16, 10},
    {24, "config_list_cursor01", "p_config_list06_c", false, 5, 17, 11},
    {25, "config_list_cursor02", "p_config_list09_c", true, 8, 0, 12},
    {26, "config_list_cursor02", "p_config_list10_c", true, 9, 1, 13},
    {27, "config_list_cursor02", "p_config_list11_c", true, 10, 2, 14},
    {28, "config_list_cursor02", "p_config_list12_c", true, 11, 3, 15},
    {29, "config_list_cursor02", "p_config_list13_c", true, 12, 4, 16},
    {30, "config_list_cursor02", "p_config_list14_c", true, 13, 5, 17},
    {31, "config_list_cursor02", "p_config_list15_c", true, 14, 6, 0},
    {32, "config_list_cursor02", "p_config_list16_c", true, 15, 7, 1},
    {33, "config_list_cursor02", "p_config_list17_c", true, 16, 8, 2},
    {34, "config_list_cursor02", "p_config_list18_c", true, 17, 9, 3},
    {35, "config_list_cursor02", "p_config_list19_c", true, 18, 10, 4},
    {36, "config_list_cursor02", "p_config_list20_c", true, 19, 11, 5},
};

const float LIST_CELL[2][2][2] = {{{91.0f, 37.0f}, {131.0f, 36.0f}}, {{83.0f, 34.0f}, {137.0f, 34.0f}}};

const StickEntry STICKS[4] = {
    {"p_config_ctrl07_rc", 0x800000, 4},
    {"p_config_ctrl08_rc", 0x800000, 5},
    {"p_config_ctrl15_lc", 0x200000, 4},
    {"p_config_ctrl16_lc", 0x200000, 5},
};

const Required REQUIRED[6] = {
    {"p_config_list01_c", 2}, {"p_config_list02_c", 3}, {"p_config_list03_c", 1},
    {"p_config_list04_c", 0}, {"p_config_list05_c", 4}, {"p_config_list06_c", 7},
};

const uint32_t ICON_SPRITES[9][8] = {
    {0xd881, 0xd880, 0xd87e, 0xd87f, 0xd887, 0xd888, 0xd889, 0xd886},
    {0xd881, 0xd880, 0xd882, 0xd883, 0xd887, 0xd888, 0xd889, 0xd886},
    {0xd881, 0xd884, 0xd87e, 0xd883, 0xd887, 0xd888, 0xd889, 0xd886},
    {0xd885, 0xd880, 0xd882, 0xd87f, 0xd887, 0xd888, 0xd889, 0xd886},
    {0xd885, 0xd884, 0xd882, 0xd883, 0xd887, 0xd888, 0xd889, 0xd886},
    {0xd88d, 0xd88c, 0xd88a, 0xd88b, 0xd887, 0xd888, 0xd889, 0xd886},
    {0xd88d, 0xd88c, 0xd88e, 0xd88f, 0xd887, 0xd888, 0xd889, 0xd886},
    {0xd88d, 0xd890, 0xd88a, 0xd88f, 0xd887, 0xd888, 0xd889, 0xd886},
    {0xd891, 0xd88c, 0xd88e, 0xd88b, 0xd887, 0xd888, 0xd889, 0xd886},
};
const uint32_t PLUS_SPRITES[3] = {0xd892, 0xd893, 0xd894};

int icons(uint8_t func, int out[4]) {
    static const int8_t T[19][5] = {
        {1, 2}, {1, 3}, {1, 1}, {1, 0}, {1, 4}, {1, 7}, {0}, {0},
        {2, 2, 3}, {2, 2, 1}, {2, 2, 0}, {2, 3, 1}, {2, 3, 0}, {2, 1, 0},
        {3, 2, 3, 1}, {3, 2, 3, 0}, {3, 2, 1, 0}, {3, 3, 1, 0}, {4, 2, 3, 1, 0},
    };
    if (func >= 19 || T[func][0] == 0) return -1;
    for (int k = 0; k < T[func][0]; k++) out[k] = T[func][k + 1];
    return T[func][0];
}

int missing(const uint8_t pad[model::PHYS], int out[6]) {
    int n = 0;
    for (int r = 0; r < 6; r++) {
        bool found = false;
        for (int p = 0; p < model::PHYS && !found; p++) {
            int ic[4];
            found = icons(pad[p], ic) == 1 && ic[0] == REQUIRED[r].icon;
        }
        if (!found) out[n++] = r;
    }
    return n;
}

float layout_drop(bool ps4, int slide) {
    const float t = 1.0f - float(slide) / float(SLIDE_FRAMES);
    return LAYOUT_DROP[ps4] * t * t * (3.0f - 2.0f * t);
}

static bool special(int key) { return key >= 0 && key <= 2; }

void Screen::init(uint8_t* pad, bool ps4) {
    pad_ = pad;
    ps4_ = ps4;
    slide_ = 0;
    e_.drop(layout_drop(ps4_, slide_));
    e_.create(L_MENU, "sub_menu_keyconfig", 2, 0);
    e_.create(L_CTRL02, "ctrl_02", 6, ps4_ ? 2 : 0);
    e_.create(L_CTRL, "config_ctrl", 7, ps4_ ? 2 : 0);
    e_.create(L_CURSOR, "config_ctrl_cursor", 10, 0);
    for (int i = 0; i < PICTURE_N; i++) e_.create(L_SEL0 + i, PICTURE[i].sel, 8, 0);
    e_.create(L_LIST, "config_list", 7, 0);
    e_.create(L_LISTCUR, "config_list_cursor01", 10, 0);
    for (int k = 0; k < 6; k++) e_.free(L_NONE0 + k);
    e_.create(L_TXT, "config_txt01", 8, 0);
    cursor_ = 0;
    list_cursor_ = 0;
    state_ = 1;
    warn_ = 0;
    pic_mode_ = 0;
    list_mode_ = 0;
    picture(2);
    warnings(true);
    help(1);
    list_mode_ = 2;
}

void Screen::resume() {
    if (state_ == 1) {
        picture(2);
        warnings(true);
    }
}

void Screen::exit() {
    picture(0);
    if (list_mode_ != 0) list_mode_ = 0;
    e_.hide(L_LIST);
    e_.hide(L_LISTCUR);
    for (int k = 0; k < 6; k++) e_.hide(L_NONE0 + k);
    e_.hide(L_TXT);
    for (int l = 0; l < L_COUNT; l++) e_.free(l);
    pad_ = nullptr;
    state_ = 0;
    warn_ = 0;
}

void Screen::picture(int mode) {
    pic_mode_ = mode;
    e_.hide(L_CTRL02);
    e_.hide(L_CTRL);
    e_.hide(L_CURSOR);
    for (int i = 0; i < PICTURE_N; i++) e_.hide(L_SEL0 + i);
    if (mode == 0) return;
    for (int l : {L_CTRL02, L_CTRL}) {
        if (ps4_) e_.show(l);
        else e_.visible(l, true);
    }
    int menu_sel = mode != 3 ? 3 : 5;
    for (int i = 0; i < PICTURE_N; i++) {
        const PicEntry& p = PICTURE[i];
        if (!special(p.key)) continue;
        float pos[3];
        if (!e_.placeholder(L_MENU, p.eff, pos, nullptr)) continue;
        e_.create(L_SEL0 + i, p.sel, p.prio, i == cursor_ ? menu_sel : 1);
        e_.set_pos(L_SEL0 + i, pos);
        e_.show(L_SEL0 + i);
    }
    int cur_mode = mode == 3 ? 5 : mode == 2 ? 3 : 1;
    for (int i = 0; i < PICTURE_N; i++) {
        const PicEntry& p = PICTURE[i];
        if (special(p.key)) continue;
        if (i != cursor_) {
            e_.hide(L_SEL0 + i);
            continue;
        }
        float pos[3];
        if (ps4_) {
            e_.hide(L_SEL0 + i);
        } else {
            if (!e_.placeholder(L_CTRL02, p.eff, pos, nullptr)) continue;
            e_.create(L_SEL0 + i, p.sel, 0xc, 0);
            e_.set_pos(L_SEL0 + i, pos);
            e_.show(L_SEL0 + i);
        }
        if (cursor_ph(i)[0] && e_.placeholder(L_CTRL, cursor_ph(i), pos, nullptr)) {
            e_.create(L_CURSOR, "config_ctrl_cursor", 10, cur_mode);
            e_.set_pos(L_CURSOR, pos);
            e_.show(L_CURSOR);
        }
    }
}

void Screen::warnings(bool on) {
    for (int k = 0; k < 6; k++) e_.hide(L_NONE0 + k);
    if (!on) return;
    missing_n_ = missing(pad_, missing_);
    int n = 0;
    for (int k = 0; k < missing_n_; k++) {
        float pos[3], op = 1;
        if (!e_.placeholder(L_CTRL, REQUIRED[missing_[k]].ph, pos, &op)) continue;
        e_.create(L_NONE0 + n, "config_list_none", 10, 3);
        e_.set_pos(L_NONE0 + n, pos);
        e_.show(L_NONE0 + n);
        n++;
    }
}

void Screen::follow() {
    float pos[3];
    if (!special(PICTURE[cursor_].key) && e_.placeholder(L_CTRL, cursor_ph(cursor_), pos, nullptr)) e_.set_pos(L_CURSOR, pos);
    for (int k = 0; k < missing_n_; k++)
        if (e_.placeholder(L_CTRL, REQUIRED[missing_[k]].ph, pos, nullptr)) e_.set_pos(L_NONE0 + k, pos);
}

void Screen::slide() {
    const bool open = state_ >= 3 && state_ <= 5;
    const int to = open ? slide_ + 1 : slide_ - 1;
    if (to < 0 || to > SLIDE_FRAMES) return;
    slide_ = to;
    e_.drop(layout_drop(ps4_, slide_));
}

void Screen::help(int mode) {
    e_.hide(L_TXT);
    if (mode != 1 && mode != 2) return;
    e_.create(L_TXT, mode == 2 ? "config_txt02" : "config_txt01", 8, 1);
    e_.show(L_TXT);
}

void Screen::list(int mode) {
    static const int MARKER[4] = {1, 3, 0, 4};  // DAT_00bb5da0
    int prev = list_mode_;
    list_mode_ = mode;
    e_.hide(L_LIST);
    e_.hide(L_LISTCUR);
    if (mode == 0) return;
    if (mode != 3 && prev != mode)
        e_.create(L_LIST, "config_list", 7, mode >= 1 && mode <= 4 ? MARKER[mode - 1] : 0);
    e_.show(L_LIST);
    if (mode == 4) return;
    const ListEntry& l = LIST[list_cursor_];
    float pos[3];
    if (!e_.placeholder(l.in_list ? L_LIST : L_CTRL, l.ph, pos, nullptr)) return;
    e_.create(L_LISTCUR, l.cursor_layer, 10, mode == 2 ? 3 : mode == 3 ? 5 : 2);
    e_.set_pos(L_LISTCUR, pos);
    e_.show(L_LISTCUR);
}

void Screen::open_list() {
    if (state_ == 3) return;
    state_ = 3;
    list_cursor_ = 0;
    list(1);
    help(2);
}

void Screen::input() {
    if (!pad_) return;
    if (state_ == 4) list_input();
    else if (state_ == 1) picture_input();
}

int Screen::picture_hit() {
    if (!e_.click()) return -1;
    int hit = -1;
    for (int i = 0; i < PICTURE_N; i++) {
        const PicEntry& p = PICTURE[i];
        if (special(p.key) ? e_.inside(L_MENU, p.eff) : e_.inside(L_CTRL, cursor_ph(i))) hit = i;
    }
    return hit;
}

int Screen::list_hit() {
    if (!e_.click()) return -1;
    int hit = -1;
    for (int j = 0; j < LIST_N; j++)
        if (e_.inside(LIST[j].in_list ? L_LIST : L_CTRL, LIST[j].ph, LIST_CELL[ps4_][LIST[j].in_list])) hit = j;
    return hit;
}

void Screen::warning_input() {
    if (warn_ == 1 && (e_.tap(IN_OK) || e_.tap(IN_BACK) || e_.click())) {
        warn_ = 2;
        e_.replay(L_WARN, 4);
        e_.sound(S_DIALOG_CLOSE);
    }
}

void Screen::picture_input() {
    if (warn_) {
        warning_input();
        return;
    }
    const int n = PICTURE_N;
    const int hit = picture_hit();
    if (hit >= 0 && hit != cursor_) {
        cursor_ = hit;
        picture(2);
        e_.sound(S_SELECT);
        return;
    }
    if (e_.tap(IN_OK) || hit >= 0) {
        int key = PICTURE[cursor_].key;
        e_.sound(S_ENTER);
        if (key == 1) {
            if (missing_n_ == 0) {
                if (complete_ok && !complete_ok(complete_ctx)) return;
                if (state_ != 2) {
                    state_ = 2;
                    picture(3);
                }
            } else {
                picture(3);
                e_.create(L_WARN, "config_warning", 0x14, 1);
                e_.show(L_WARN);
                e_.sound(S_DIALOG_OPEN);
                warn_ = 1;
            }
            return;
        }
        picture(3);
        if (special(key)) e_.callback(key);
        else open_list();
        return;
    }
    int moved = -1;
    if (e_.repeat(IN_UP)) moved = cursor_ < 1 ? n - 1 : cursor_ - 1;
    else if (e_.repeat(IN_DOWN)) moved = cursor_ + 1 < n ? cursor_ + 1 : 0;
    else if (e_.repeat(IN_LEFT)) moved = PICTURE[cursor_].left;
    else if (e_.repeat(IN_RIGHT)) moved = PICTURE[cursor_].right;
    else if (e_.tap(IN_BACK)) {
        cursor_ = RETURN_POS;
        e_.sound(S_CANCEL);
        picture(3);
        e_.callback(PICTURE[cursor_].key);
        return;
    } else {
        return;
    }
    if (moved < 0) moved = n - 1;
    if (moved >= n) moved = 0;
    cursor_ = moved;
    picture(2);
    e_.sound(S_SELECT);
}

void Screen::list_input() {
    const int n = LIST_N;
    const int hit = list_hit();
    if (hit >= 0 && hit != list_cursor_) {
        list_cursor_ = hit;
        e_.sound(S_SELECT);
        list(2);
        return;
    }
    if (e_.tap(IN_OK) || hit >= 0) {
        const PicEntry& p = PICTURE[cursor_];
        e_.sound(S_ENTER);
        if (p.phys < model::PHYS) pad_[p.phys] = LIST[list_cursor_].func;
        warnings(true);
        if (state_ != 5) {
            state_ = 5;
            list(3);
        }
        return;
    }
    int c;
    if (e_.repeat(IN_UP)) c = LIST[list_cursor_].up;
    else if (e_.repeat(IN_DOWN)) c = LIST[list_cursor_].down;
    else if (e_.repeat(IN_LEFT)) c = list_cursor_ < 1 ? n - 1 : list_cursor_ - 1;
    else if (e_.repeat(IN_RIGHT)) c = list_cursor_ + 1 < n ? list_cursor_ + 1 : 0;
    else {
        if (!e_.tap(IN_BACK)) return;
        e_.sound(S_CANCEL);
        if (state_ != 6) {
            state_ = 6;
            list(4);
            help(1);
        }
        return;
    }
    if (c < 0) c = n - 1;
    if (c >= n) c = 0;
    list_cursor_ = c;
    e_.sound(S_SELECT);
    list(2);
}

void Screen::tick() {
    if (!pad_) return;
    slide();
    if (ps4_) follow();
    switch (state_) {
        case 1:
            if (warn_ == 2 && e_.ended(L_WARN)) {
                e_.free(L_WARN);
                warn_ = 0;
                picture(2);
            }
            break;
        case 2:
            if (e_.ended(L_SEL0 + cursor_)) e_.callback(PICTURE[cursor_].key);
            break;
        case 3:
            if (e_.ended(L_LIST)) state_ = 4;
            break;
        case 5:
            if (e_.ended(L_LISTCUR) && state_ != 6) {
                state_ = 6;
                list(4);
                help(1);
            }
            break;
        case 6:
            if (e_.ended(L_LIST)) state_ = 1;
            break;
        default:
            break;
    }
}

void Screen::draw_glow(uint32_t id, const char* ph) {
    float pos[3], op = 1;
    if (id && e_.placeholder(L_CTRL02, ph, pos, &op)) e_.sprite(id, uint32_t(int(op * 255.0f)) << 24 | 0xffffff, 0x400000, pos, icon_scale(L_CTRL02, ph), GLOW_PRIO);
}

void Screen::draw_icons(uint8_t func, const float pos[3], float opacity, uint32_t align, bool centred, bool joiner, float scale) {
    int ic[4];
    int n = icons(func, ic);
    if (n < 1) return;
    int style = e_.style();
    if (style < 0 || style >= 9) style = 0;
    uint32_t color = uint32_t(int(opacity * 255.0f)) << 24 | 0xffffff;
    const float spacing = ICON_SPACING * e_.scale() * scale;
    float x = pos[0], step = n < 2 ? 0 : spacing;
    if (centred && n >= 2) x += float(n - 1) * spacing * -0.5f;
    else if (!centred && n >= 2 && align == 0x800000) x -= float(n - 1) * spacing;
    for (int k = 0; k < n; k++) {
        float p[3] = {x + step * float(k), pos[1], pos[2]};
        e_.sprite(ICON_SPRITES[style][ic[k]], color, align, p, scale, ICON_PRIO);
    }
    if (joiner && n > 1) e_.sprite(PLUS_SPRITES[n - 2], color, align, pos, scale, ICON_PRIO);
}

void Screen::draw() {
    if (!pad_) return;
    if (pic_mode_ != 0) {
        if (ps4_) {
            draw_glow(PS4_LINE, PS4_LINE_PH);
            draw_glow(PS4_PICTURE[cursor_].glow, PS4_PICTURE[cursor_].glow_ph);
        }
        for (int i = 0; i < PICTURE_N; i++) {
            const PicEntry& p = PICTURE[i];
            if (special(p.key) || p.phys >= model::PHYS) continue;
            float pos[3], op = 1;
            if (!e_.placeholder(L_CTRL, p.func_ph, pos, &op)) continue;
            draw_icons(pad_[p.phys], pos, op, p.align, false, true, icon_scale(L_CTRL, p.func_ph));
        }
        for (const StickEntry& s : STICKS) {
            float pos[3], op = 1;
            if (!e_.placeholder(L_CTRL, s.ph, pos, &op)) continue;
            int ic[4];
            if (icons(s.func, ic) != 1) continue;
            int style = e_.style();
            if (style < 0 || style >= 9) style = 0;
            e_.sprite(ICON_SPRITES[style][ic[0]], uint32_t(int(op * 255.0f)) << 24 | 0xffffff, s.align, pos, icon_scale(L_CTRL, s.ph), ICON_PRIO);
        }
    }
    if (list_mode_ != 0) {
        for (const ListEntry& l : LIST) {
            float pos[3], op = 1;
            if (!e_.placeholder(l.in_list ? L_LIST : L_CTRL, l.ph, pos, &op)) continue;
            draw_icons(l.func, pos, op, 0x400000, true, true, icon_scale(l.in_list ? L_LIST : L_CTRL, l.ph));
        }
    }
}

}  // namespace sw
