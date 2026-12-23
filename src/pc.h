// MM+ PC 1.0.x (TimeDateStamp 0x635b31ab) addresses; docs/RE/keyconfig.md#mikupadconfig.
#pragma once
#include <cstdint>

namespace pc {

constexpr uintptr_t IMAGE_BASE = 0x140000000;
constexpr uint32_t TIME_DATE_STAMP = 0x635b31ab;
constexpr uint32_t SIZE_OF_IMAGE = 0x23e73000;

// Play input: FUN_140274230 (play, input, b), FUN_14027c1e0 (slide repeat map, slot).
constexpr uintptr_t PLAY_INPUT = 0x140274230;
constexpr uintptr_t SLIDE_HELD = 0x14027c1e0;
// Pad manager (FUN_1402b3ca0): +8 Steam Input, +0x18 XInput, +0x28 DirectInput.
constexpr uintptr_t PADS = 0x1411481f0;

// Key Config (FUN_14060b9b0 input, FUN_14060c730 draw) through the owner's thunks.
constexpr uintptr_t KC_INPUT_THUNK = 0x140611f90;
constexpr uintptr_t KC_DRAW_THUNK = 0x140611fa0;
constexpr uintptr_t OWNER_INPUT_THUNK = 0x140674b90;
constexpr uintptr_t OWNER_DRAW_THUNK = 0x140674ba0;
constexpr uintptr_t KC_INPUT = 0x14060b9b0;
constexpr uintptr_t KC_DRAW = 0x14060c730;
constexpr uintptr_t KC_OWNER = 0x14cc01ab0;     // owner object
constexpr uintptr_t KC_CALLBACK = 0x14cc01ab8;  // FUN_140674810 while Key Config is up
constexpr uintptr_t OWNER_CALLBACK_FN = 0x140674810;
constexpr uintptr_t OWNER_DIALOG_FN = 0x1406746c0;  // owner [+0x1b0] +0x10
constexpr uintptr_t KC_TAB = 0x14cc07418;        // 0 Controller, 1 Keyboard
constexpr uintptr_t KC_CURSOR = 0x14cc0741c;
constexpr uintptr_t KC_POPUP = 0x14cc07420;      // 0 list, 1 error, 2 capture, 3 conflict
constexpr uintptr_t KC_POPUP_CLOSING = 0x14cc07424;
constexpr uintptr_t KC_POPUP_LAYER = 0x14cc07428;
constexpr uintptr_t KC_PAD_BANK = 0x14cc07f78;
constexpr uintptr_t KC_KEY_BANK = 0x14cc08010;
constexpr uintptr_t KC_STORE = 0x140610e70;      // banks -> save

// Layer objects (0x1f8): FUN_14065f660 ctor, FUN_14065f820 create (obj, name, prio, mode, scene),
// FUN_14065f8e0 show, FUN_14065f910 hide, FUN_14065f8d0 visible, FUN_140660330 replay (mode),
// FUN_1406603c0 free, FUN_140660430 ended, FUN_14065fbc0 placeholder position,
// FUN_14065fe60 placeholder colour, FUN_14065fcc0 position, FUN_14065ff80 scale; handle +0x160.
constexpr uintptr_t LAYER_CTOR = 0x14065f660;
constexpr uintptr_t LAYER_CREATE = 0x14065f820;
constexpr uintptr_t LAYER_SHOW = 0x14065f8e0;
constexpr uintptr_t LAYER_HIDE = 0x14065f910;
constexpr uintptr_t LAYER_VISIBLE = 0x14065f8d0;
constexpr uintptr_t LAYER_REPLAY = 0x140660330;
constexpr uintptr_t LAYER_FREE = 0x1406603c0;
constexpr uintptr_t LAYER_ENDED = 0x140660430;
constexpr uintptr_t LAYER_PLACEHOLDER = 0x14065fbc0;
constexpr uintptr_t LAYER_COLOR = 0x14065fe60;
constexpr uintptr_t LAYER_POSITION = 0x14065fcc0;
constexpr uintptr_t LAYER_SCALE = 0x14065ff80;
constexpr size_t LAYER_SIZE = 0x1f8;
constexpr size_t LAYER_HANDLE = 0x160;
// AET manager by handle: FUN_1402ca390 set visible, FUN_1402ca4f0 get visible.
constexpr uintptr_t AET_SET_VISIBLE = 0x1402ca390;
constexpr uintptr_t AET_GET_VISIBLE = 0x1402ca4f0;
constexpr int SCENE = 0x522;

// AET / sprite sets: FUN_1402c9fa0 (set, path) / FUN_1405b4770 (set, name range) load, FUN_1402ca020 / FUN_1405b4810 loading,
// FUN_1402ca040 / FUN_1405b48b0 unload; database entries FUN_140294450 / FUN_140294590 / FUN_1405bc600.
constexpr uintptr_t AET_LOAD = 0x1402c9fa0;
constexpr uintptr_t AET_LOADING = 0x1402ca020;
constexpr uintptr_t AET_UNLOAD = 0x1402ca040;
constexpr uintptr_t AET_SET_INFO = 0x140294450;
constexpr uintptr_t AET_SCENE_INFO = 0x140294590;
constexpr uintptr_t SPR_LOAD = 0x1405b4770;
constexpr uintptr_t SPR_LOADING = 0x1405b4810;
constexpr uintptr_t SPR_UNLOAD = 0x1405b48b0;
constexpr uintptr_t SPR_SET_INFO = 0x1405bc600;
constexpr uint32_t PS4_AET_SET = 0x4da, PS4_SCENE = 0x4fb, PS4_SPR_SET = 0xec8;
// Input object +0x2e8 last device, +0x2d0 connected pad; FUN_1402acaa0 their glyph family.
constexpr uintptr_t PAD_FAMILY = 0x1402acaa0;
constexpr uintptr_t INPUT_LAST = 0x2e8, INPUT_CONNECTED = 0x2d0;
constexpr int FAMILY_SWITCH = 2, FAMILY_KEYBOARD = 4;

// Sprites: SprArgs 0x160 (FUN_1405b78d0 / FUN_1405b7930 init, FUN_1405b49c0 draw, FUN_1402bc7a0
// releases +0x158; +0x34 position, +0x40 scale), as FUN_14066f8f0.
constexpr uintptr_t SPR_INIT = 0x1405b78d0;
constexpr uintptr_t SPR_RESET = 0x1405b7930;
constexpr uintptr_t SPR_DRAW = 0x1405b49c0;
constexpr uintptr_t SPR_RELEASE = 0x1402bc7a0;

// Input: FUN_1402ac970 (index), FUN_1402ab260 tap, FUN_1402ab270 repeat.
constexpr uintptr_t INPUT_GET = 0x1402ac970;
constexpr uintptr_t INPUT_TAP = 0x1402ab260;
constexpr uintptr_t INPUT_REPEAT = 0x1402ab270;
constexpr uintptr_t MOUSE_TAP = 0x1402aaf80;
constexpr uintptr_t INPUT_VALUE = 0x1402ab2a0;
constexpr int MOUSE_LEFT = 0x91;
constexpr int MOUSE_X = 8;
constexpr int MOUSE_Y = 9;
constexpr uintptr_t RES_CURRENT = 0x1402c8380;
constexpr uintptr_t RES_CONVERT = 0x1402c8630;
constexpr int LAYOUT_RES = 0xe;
constexpr uintptr_t LAYER_HIT = 0x140660490;
constexpr uintptr_t KC_TABS_SHOW = 0x14060ff10;
constexpr uintptr_t SE_TAB = 0x1401b3a10;

constexpr uintptr_t MAP_NEW = 0x1409777d0;
constexpr uintptr_t MAP_DELETE = 0x140167020;
constexpr uintptr_t MAP_ERASE = 0x1401ac240;
constexpr uintptr_t STRING_FREE = 0x14014bcd0;
constexpr uintptr_t LAYOUT_FILL = 0x1402ca670;
constexpr uintptr_t LAYOUT_FIND = 0x1402ca780;
constexpr size_t LAYOUT_NODE = 0xb0;
constexpr size_t RECORD_POS = 0x40;
constexpr size_t RECORD_SIZE = 0x58;

// Sounds: FUN_1401a7f60 select, FUN_1401a7f20 cancel, FUN_1401a7f00 enter, FUN_1405aa550 named.
constexpr uintptr_t SE_SELECT = 0x1401a7f60;
constexpr uintptr_t SE_CANCEL = 0x1401a7f20;
constexpr uintptr_t SE_ENTER = 0x1401a7f00;
constexpr uintptr_t SE_NAMED = 0x1405aa550;
constexpr uintptr_t SE_DIALOG_OPEN = 0x140c7fb78;
constexpr uintptr_t SE_DIALOG_CLOSE = 0x140c80300;
constexpr uintptr_t SE_VOLUME = 0x140cccff8;
constexpr uintptr_t STR_SUB_BASE_BG_03 = 0x140cbdd80;

// Options (FUN_1401d6520): +0x28 melody icon style.
constexpr uintptr_t OPTIONS = 0x1412b634c;

// FUN_14060fe30's layers (the PC Key Config's) but the tab heading.
struct LayerRange {
    uintptr_t first;
    int count;
};
constexpr LayerRange KC_LAYERS[] = {
    {0x14cc07d68, 1}, {0x14cc07000, 1}, {0x14cc04b08, 17}, {0x14cc02990, 17}, {0x14cc02780, 1},
    {0x14cc02498, 1},
};
// Tab heading (FUN_14060e400): ranking_sort_category_c, tab_01 / 02, tab_01_sel / 02_sel
// (visibility FUN_14060ff10); caps FUN_14060c730 0x14060de80..0x14060e30b through FUN_14060a840.
constexpr uintptr_t KC_HEAD_LAYER = 0x14cc01ac0;
constexpr uintptr_t KC_TAB_LAYERS = 0x14cc01cb8;
constexpr uintptr_t KC_TAB_SEL_LAYERS = 0x14cc020a8;
constexpr uintptr_t KEY_GLYPH = 0x14060a840;

template <typename T>
inline T& at(uintptr_t a) {
    return *reinterpret_cast<T*>(a);
}
template <typename F>
inline F fn(uintptr_t a) {
    return reinterpret_cast<F>(a);
}

}  // namespace pc
