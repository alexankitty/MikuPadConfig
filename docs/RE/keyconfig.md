# Key Config and the mod

How the retail games work (Mega Mix+ PC's Key Config and play input, the Switch 1.0.6 controller screen, the saves) is in the port's
repository, `docs/RE/keyconfig.md`; "the port" below is that project. FUN_ and DAT_ addresses are the PC game's unless 1.0.6 is named.

<a id="mikupadconfig"></a>
## MikuPadConfig (PC mod)

The players' text: `mod/README.md`. In play, controllers
follow a 1.0.6 per-button map from the mod's config.toml (`[pad]`, the port's `[bindings.pad]`
names); the keyboard keeps the PC Key
Config. The map is edited on the 1.0.6 old-style screen, which the mod brings back in Key Config's
Controller tab (next section), or in the file, reloaded on change.

* config.toml is read as TOML 1.1 (a UTF-8 BOM, all escapes incl.
  `\b \f \e \xHH`, datetimes with a space, multi-line inline tables); a broken file is logged and
  the last map kept (parse errors never throw). Complete stores the map even unchanged when no map
  was loaded yet, so a broken file at startup does not leave the pad dead after Complete; the
  rewrite keeps a BOM.

* The exe is checked first: image base 0x140000000, PE TimeDateStamp 0x635b31ab, SizeOfImage
  0x23e73000; any other build hooks nothing (logged).
* Play hook, FUN_140274230 (prologue `48 89 5c 24 10 48 89 6c 24 20 56 57 41 56`, 14 bytes,
  checked). It clears the pad ids (3..17, 152..161) in input +0x30, calls the
  original (keyboard slots only), restores the set, then ORs in the slots of the held pad inputs
  that are in b's list, calling FUN_14027c1e0 for slide slots the keyboard did not already hold.
  Taps: FUN_140274520 derives each slot's tap from that slot alone (+0xa8 + 8b = ~(+0x68 + 8b) &
  (+0x28 + 8b), the previous mask at +0x68 + 8b), while 1.0.6 FUN_002b6d00 gives every physical
  input its own bit (table 0xc13498, third column: L 8, R 10, ZL 9, ZR 11, sticks 12..19, D-pad
  0 / 2 / 3 / 1, A / B / X / Y 5 / 6 / 4 / 7) and FUN_002b72a0 takes the same per-bit edge, so on
  the Switch every input's press is a tap and a note is held while any of its inputs is. The PC
  has two slots per note group (four per slide), so a third input on a note shares a slot with
  another (`assign_slots`), and pressing it while the other is held makes no new edge (L / R / ZL / ZR on the four notes:
  the face button and the shoulder on one note share a slot). The hook keeps each b's held inputs from its last call and clears, in the
  previous mask, the slots of inputs newly held since (`model::fresh_slots`), so the edge fires
  as on the Switch; the release mask is unchanged (the slot is still held).
  Per-song key configs and the arcade path stay as retail; menus never see the change.
* Slots: functions 0..3 -> groups 0..3, 4 / 6 -> slide L, 5 / 7 -> slide R, 8..18 -> groups
  6..16. Inputs bound to one group take its slots in turn (PHYS order), so two inputs stay two
  sources, as the Switch's per-input bits. The Switch defaults land on the PC's own default slots
  (slide L: L 8, ZL 9, left stick 10, right stick 11).
* Right stick down: id 157 when no Steam Input pad is present; otherwise per device, XInput /
  DirectInput bit 157, Steam Input RY > deadzone x 1000.
* The PC pad bank (DAT_14cc07f78) still exists and its Back check still runs; the Controller tab
  shows "No Settings" on every row when no pad is connected (+0x2d0 = +0x2e8 = 0xb: no glyph
  family), not unbound slots: the bank itself reads fully set.
  Key Config tab DAT_14cc07418: 0 Controller, 1 Keyboard.
* `log_input = true` logs each change of a button's pad slots and, every 600 frames, the hook's
  call count (`MikuPadConfig.log`).

### Old-style screen in MikuPadConfig

The port's Controller tab is the same screen; its table copy is `src/formats/padcfg_screen.cpp` there.

The PC client ships the 1.0.6 screen's art (`aet_nswgam_custom`: `config_ctrl`, `config_list`,
cursors, `config_list_none`, `config_txt01/02`, `config_warning`, `ctrl_02`, `custom_cnt_*_sel`,
`sub_menu_keyconfig`; `SPR_NSWGAM_CUSTOM_CONFIG_*` in every language) but none of its code. The
PC Key Config owner is a port of the 1.0.6 owner and keeps its contract:

* `_DAT_14cc01ab8` = FUN_140674810 (set by FUN_140611fe0) while Key Config is up: the same id
  0 / 1 / 2 callback as 1.0.6 0x00854780. Id 2 (dialog message 2, "return to the Game/Control
  Config without applying") has no PC caller; its text and choices exist (Yes (Discard Changes) /
  No).
* Owner `_DAT_14cc01ab0`, `[+0x1b0] + 0x10` = FUN_1406746c0: the 0 / 1 / 2 dialog result
  (1.0.6 FUN_00854230; backup 0x188 bytes at owner + 0x20). Enter FUN_1406747b0, exit
  FUN_1406747e0 (frees the Key Config layers, thunk_FUN_14060fe30).
* The owner's state-1 thunks 0x140674b90 / 0x140674ba0 jump to standalone thunks 0x140611f90
  (`e9` to FUN_14060b9b0, input) and 0x140611fa0 (`lea rcx, [0x14cc01ab0]; jmp FUN_14060c730`,
  draw), each padded with `cc` to 16 bytes, so each is replaced by `mov rax, hook; jmp rax`
  without a trampoline (FUN_14060b9b0 has a RIP-relative load in its first bytes).

The mod (`src/screen.cpp` the 1.0.6 logic, `src/keycfg.cpp` the PC side):

* Hosted in the Controller tab (DAT_14cc07418 == 0, no PC popup, DAT_14cc07420 == 0): the PC
  Key Config layers (the ones FUN_14060fe30 frees) but the tab heading are hidden (FUN_1402ca390,
  visibility kept and put back) and the PC input / draw are not called. The heading stays so the
  Keyboard tab is visibly reachable (the 1.0.6 screen has no tabs): `ranking_sort_category_c` (0x14cc01ac0), `tab_01 / 02` (0x14cc01cb8),
  `tab_01_sel / 02_sel` (0x14cc020a8), visibility set as FUN_14060ff10 does for tab 0 when the
  screen opens; the tab keys are drawn as FUN_14060c730 does at 0x14060de80..0x14060e30b:
  FUN_14060a840 (argument 0x70 bytes: position, scale, opacity, prio 9, key cap pieces 0xe7de /
  0xe7df / 0xe7e0, per-family sprites xb / ps / sw / st 0xe7dc / 0xe7d6 / 0xe7da / 0xe7d8 for id
  0xb and 0xe7dd / 0xe7d7 / 0xe7db / 0xe7d9 for 0xc, a std::vector of the action id at +0x48, key
  text colour 0xff747474, -1.0 at +0x6c), so the glyph follows the last device (FUN_1402aaf20 /
  FUN_1402acaa0; Q / E caps on the keyboard). 0xc sits at the header's `key_help_pc_icon_01`, 0xb
  at `p_tab_01_sel_c + p_tab_02_sel_c - key_help_pc_icon_01`; opacity from the placeholder, scale
  1 (retail reads the placeholder matrix's diagonal, which the layer helpers do not return).
* Mouse (the PC Keyboard tab's rule, as the port's Controller tab): the
  left button is FUN_14060b9b0's tap of 0x91 (FUN_1402aaf80) at FUN_1402ab2a0(8 / 9),
  taken to the 1920 x 1080 layout space (res 0xe) by FUN_1402c8630 from FUN_1402c8380's mode. Item
  rectangles are the layout record's (FUN_1402ca670 / FUN_1402ca780, as FUN_14065fbc0 builds and frees
  the map: +0x40 centre, +0x58 size times the matrix's axis lengths, half each way as FUN_140660580),
  mapped through the 0.86 layout like the placeholders: `p_sub_menu_keyconfig_0N_c`,
  `p_config_ctrl_cursorNN_c` and the list's `p_config_listNN_c`. A click on another item moves the
  cursor (select sound), on the cursor's item decides as OK; a click closes `config_warning`. On the
  picture, a click on `tab_02` (FUN_140660490 on 0x14cc01cb8 + 0x1f8, as FUN_14060b9b0) or on a drawn
  tab key (FUN_14060a840's returned size about its position, the hotspots 11 / 12 FUN_140612000 holds
  on the PC's own tab) gives the Keyboard tab: DAT_14cc07418 = 1, FUN_14060ff10, FUN_1401b3a10. The
  mouse is off (logged) when FUN_1402aaf80, FUN_1402ab2a0 or FUN_140660490 differ from the shipped bytes and
  are not another mod's jump either. A memory dump can show
  `jmp 0x13e000040` at 0x1402aaf80, which is another mod's hook; the exe has
  `4c 63 c2 49 81 f8 a2 00 00 00` there. The list's points are 60 x 60 boxes in cells three to four times as wide, so the
  list takes whole cells (`LIST_CELL`). In the retail game the picture's
  rectangles match the drawn boxes (234 x 46 at 0.86), so the record's size is unscaled.
  The 1.0.6 layout spans y 68 (ZL / ZR box tops) to 988 (the open list's bottom row, x 178..1747,
  shadow included); the heading covers y 0..110 (the active tab's shadow to 118) and the PC title
  banner `Key Config` starts at y 921 for x >= 1350 (slanting down to the key help's top line at
  y 1000 by x 1250), so unmoved the list's bottom row runs under the banner. No translation fits 920 px
  into the 798 px between them, and the ZL / ZR / L / R boxes are art inside `config_ctrl`, so
  the whole 1.0.6 layout is scaled instead, keeping its look: `sub_menu_keyconfig`, `ctrl_02`,
  `config_ctrl`, `config_list` and `config_txt01 / 02` get position (134.4, 64) and scale 0.86
  (FUN_14065fcc0; FUN_14065ff80: object +0xa4, FUN_1402ca400 -> AET object vtable +0x40, the
  scale setter; the AET object draws trans + scale * (p - anchor) with anchor 0), i.e. screen = (134.4, 64) + 0.86 * p, about
  x 960: top y 122.5, bottom y 913.7. Every layer put at a placeholder (selection, cursors,
  `config_list_none`) gets the same scale, the icon sprites scale 0.86 (SprArgs +0x40 / +0x44, as
  FUN_14066f8f0 fills from the placeholder matrix) and the icon spacing 60 * 0.86. `config_warning`
  stays centred and unscaled. That height is only needed while the function list is open. With it closed the layout ends
  at the icon row (y 122..783 with the Joy-Con grip, 151..790 with the PS4 controller), so it sits `LAYOUT_DROP`
  (63 / 45 px) lower, centred between the tab bar (y 110) and the title banner (y 921), with
  75 / 86 px free on each side; centred on the footer line (y 1000) it looks too low, as the banner fills part of that space. It slides up over `SLIDE_FRAMES` (10, the length of `config_list`'s in and
  out) when the list opens and back down when it closes. FUN_1402928c0 lays placeholders out from the object's scene and frame
  without its transform, so the mod maps them itself; a probe on `p_config_ctrl01_rc` after the
  first placement logs whether they followed and then skips the mapping. LB / RB (ids 0xb / 0xc) on the picture
  give the tab back to the PC (its input runs and switches the tab). Key Config opens on the tab
  of the last device used (keyboard: Keyboard).
  In the retail game the placeholders ignore the layer transform (106.0 -> 106.0), so the mod's
  mapping is the one in use.
* Engine calls: layer objects (0x1f8, constructed with FUN_14065f660, kept in the mod) through
  FUN_14065f820 (obj, name, prio, mode, scene 0x522), FUN_14065f8e0 / FUN_14065f910 show /
  hide, FUN_14065f8d0 visible, FUN_140660330 replay, FUN_140660430 ended, FUN_1406603c0 free,
  FUN_14065fbc0 / FUN_14065fe60 placeholder position / opacity, FUN_14065fcc0 position; sprites
  as FUN_14066f8f0 (FUN_14097b0e0 + FUN_1405b78d0, +4 id, +8 colour, +0xc align, +0x1c prio,
  +0x20 / +0x24 resolution 0xe, +0x34 position, FUN_1405b49c0, FUN_1402bc7a0 on +0x158);
  input FUN_1402ac970(0) with taps FUN_1402ab260 and repeats FUN_1402ab270 (as FUN_14060b9b0's
  Up / Down); sounds FUN_1401a7f60 / FUN_1401a7f20 / FUN_1401a7f00, FUN_1405aa550(1,
  `se_ft_sys_dialog_open` / `_close`). Icon sprites 0xd87e..0xd894 have the same ids and names
  on the PC.
* Initialize / Return call `_DAT_14cc01ab8(owner, 0 / 2)`, so the PC owner shows its own yes / no
  dialog; the dialog result pointer is swapped for that one dialog: Initialize -> yes puts the
  1.0.6 defaults on the screen (+0x10 = 1, FUN_1401a7f00; the PC defaults, which also reset the
  keyboard bank, do not run: the bank read the same before and after); Return -> yes restores the
  session's backup, then the PC's own result leaves Key Config.
* Complete with a required function missing opens `config_warning` ("Some icons have not been
  configured.") and the missing icons show `config_list_none` ("Not Set"); with none missing
  (and the PC banks passing FUN_14060b9b0's Back rule, else its error popup), the map is stored
  (`config.toml` `[pad]` rewritten on a worker thread, the play hook uses it at once), the PC banks
  are stored (FUN_140610e70) and callback 1 leaves. The PC's own Back on the Keyboard tab also
  stores the edited map when nothing is missing.
* The picture is the Joy-Con grip (`config_ctrl`); buttons go by position. The four stick
  entries show slide L / R and are not selectable (1.0.6 likewise); sticks are set in the file.
* The PC footer (key help `R Revert to Default`, `T Delete`, owner layers) stays visible; its
  R / T do nothing on the screen.

### The Key Config session

The mod's session in `src/keycfg.cpp`:

* starts on the first hooked call after the owner set its callback (`_DAT_14cc01ab8` ==
  FUN_140674810): the backup and the edit are the map in use;
* the screen takes the Controller tab (tab 0, no PC popup): the PC Key Config's own layers (the
  ones FUN_14060fe30 frees) but the tab heading are hidden and their visibility restored when it
  leaves; the PC's draw and input functions are not called while it shows. The heading's tab keys
  are drawn through the PC's glyph helper, and the 1.0.6 layout is scaled 0.86 and placed at
  (134.4, 64) (`sw::LAYOUT_SCALE` / `LAYOUT_POS`: layers, placeholders, icon sprites and spacing) to
  sit between the heading and the title banner, `LAYOUT_DROP` lower while the function list is closed. LB / RB on the picture close it and run the
  PC input, which switches the tab;
* Initialize / Return call the owner callback with 0 / 2 (the PC's yes / no dialog, messages 1 /
  2), the dialog result function is swapped for that one call: Initialize -> yes puts the 1.0.6
  defaults in the edit (the PC defaults, which also reset the keyboard bank, are not run); Return
  -> yes restores the backup and runs the PC's own result (its save backup, leaving Key Config);
* Complete (nothing missing) also needs the PC banks' Back rule (else the PC's error popup); then
  the edit is stored (`config::store`), the PC banks too (FUN_140610e70), and the owner callback
  1 leaves Key Config;
* the session's start checks the player's PS4 files and starts loading them; the Controller tab shows its heading alone until
  they are in (8 to 30 frames in retail, at most 10 s, then the Joy-Con grip), and they are freed 30 frames after the session ends;
* the PC's own Back on the Keyboard tab (the owner callback cleared during the PC input) stores
  the edit when nothing is missing;
* the session ends when the owner callback is cleared or the draw hook stops for 3 frames; the
  mod's layers are freed then.

### PS4 controller in MikuPadConfig

The port's rule and mapping (its `docs/code/menus.md`, "PS4 controller"), in the retail game.

* Files: `aet_ps4_custom.bin` and `spr_ps4_custom.farc` from a Future Tone dump (`rom_ps4_fix_en/rom/2d` or `rom_ps4_fix/rom/2d`),
  copied unchanged to `mods/MikuPadConfig/rom/2d/`; `include = ["."]` makes that a game folder. MM+ PC's cpk lacks both, but its
  `aet_db` / `spr_db` (every language) list AET set 0x4da, scene 0x4fb and sprite set 0xec8 with FT's 482 ids, the AET
  format is the same, and its FARC reader takes FT's encrypted `FARC` (its own files use it), so nothing is converted and no database is shipped.
* Loading: FUN_1405b4770(set, name range) and FUN_1402c9fa0(set, `std::string*`, destroyed by the call), polled each frame with
  FUN_1405b4810 / FUN_1402ca020 (non-zero while busy; the polls do the parsing), freed with FUN_1402ca040 / FUN_1405b48b0. Entries
  are looked up first (FUN_140294450, FUN_140294590, FUN_1405bc600 return a shared default for an unknown id), as a mod can replace the databases.
* Checks before loading: both files there; every table and name of the AET inside the file, the nine layers and `PS4_CUSTOM_CNT_BASE`
  present; the FARC header (decrypted) has `spr_ps4_custom.bin` whole inside the file. Without them a cut FARC never finished loading and left the
  tab empty. Not caught: a file of the right size with wrong contents, which draws the icons without the controller. The game keeps
  a farc it has read until it closes, so a replaced file needs a restart.
* Pad: input +0x2e8 (last device), +0x2d0 (connected pad) when the keyboard was last, through FUN_1402acaa0; family 2 (Switch) keeps the
  Joy-Con grip, everything else, no pad included, takes the PS4 art. Read when the tab opens.
* Drawing: `ctrl_02`, `config_ctrl` (mode 2), `config_ctrl_cursor`, `config_list`, its cursors, `config_list_none` and `config_txt01 / 02` from scene
  0x4fb, the menu plates and the warning from 0x522; glow and line sprites 0xbf26..0xbf28, 0xbf2c, 0xbf2d, 0xbf23 (FT FUN_004f8460) at their
  `ctrl_02` points; icons scaled by each point's own scale. The points move down 100 px over the first frames, so the cursor and the "Not Set" marks follow them.
