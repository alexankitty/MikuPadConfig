# MikuPadConfig

A [DivaModLoader](https://github.com/blueskythlikesclouds/DivaModLoader) mod (DivaModLoader by
Skyth) for Hatsune Miku: Project DIVA Mega Mix+ on PC. In the rhythm game, controllers use the
Switch version's per-button binding: each physical input does one function (a note, a slide, or a
multi-press). The keyboard keeps the game's own Key Config. The Switch's controller binding screen
is back in the game: Customization -> Game/Control Config -> Key Config, Controller tab. Part of
the miku project, with a repository of its own, MikuPadConfig (C++, built with MinGW-w64;
no hooking library). `THIRD_PARTY.txt` holds the notices of the MinGW-w64 runtime built into the
DLL.

## Install

1. Put this `MikuPadConfig` folder in the game's `mods/` folder.
2. Add `"MikuPadConfig"` to `priority` in the game's own `config.toml` (DivaModLoader loads only
   the mods listed there).

To update, replace every file except `config.toml`: it holds your own button map.

## PS4 controller picture (optional)

The screen can show a PS4 controller instead of the Joy-Con grip. Its art is not in this mod or in
Mega Mix+: it comes from your own copy of Project DIVA Future Tone for the PS4. Copy these two files,
as they are, from the same folder of the game:

| From Future Tone | To |
|---|---|
| `rom_ps4_fix_en/rom/2d/aet_ps4_custom.bin` | `mods/MikuPadConfig/rom/2d/aet_ps4_custom.bin` |
| `rom_ps4_fix_en/rom/2d/spr_ps4_custom.farc` | `mods/MikuPadConfig/rom/2d/spr_ps4_custom.farc` |

Make the folders `rom` and `2d` yourself. `rom_ps4_fix_en` has the help texts in English;
`rom_ps4_fix` has the same two files in Japanese, as does Future Tone DX. Nothing needs converting,
and no other file is needed.

The PS4 controller then shows with every controller but a Nintendo one, and with none connected. When
the game sees a Nintendo controller (the last one used, or the connected one while you are on the
keyboard), the Joy-Con grip shows. With a file missing, cut short or swapped for another, the Joy-Con
grip shows as before, and `MikuPadConfig.log` says which file. If you replace a file, restart the game. Delete the `rom` folder to go back.

## In the game

Key Config's Controller tab shows the Switch screen with the PC game's leftover art: a controller
picture with each button's function, a menu (Initialize, Complete, Return) and the function list.

* Up / Down step through the positions, Left / Right jump across the picture. OK on a button
  opens the list; pick a function with OK (Back leaves the list unchanged).
* The mouse works as on the Keyboard tab: a click on another item (a button on the picture,
  Initialize, Complete, Return, or a function in the open list) moves the cursor there, and a click
  on the item under the cursor picks it as OK does. A click closes the "not configured" warning.
  A click on the Keyboard tab heading or on the tab keys beside it opens the Keyboard tab.
* Complete saves the map and leaves Key Config. Every note (Triangle, Square, Cross, Circle) and
  both slides need a button with that single function, otherwise a warning shows and nothing is
  saved.
* Initialize asks, then puts the Switch defaults on the screen (saved with Complete). Return (or
  Back on the picture) asks, then leaves without saving.
* The Controller / Keyboard tabs stay at the top with their LB / RB (L1 / R1, Q / E) keys, and
  the Switch screen is drawn a little smaller (86 %) so it fits between them and the
  "Key Config" title / key help at the bottom. It sits centered there, and moves up while the
  function list is open to make room for it.
* LB / RB (L1 / R1, Q / E) switch to the Keyboard tab and back, as before. Leaving with Back on the
  Keyboard tab saves the controller map too.
* The picture is the Switch's Joy-Con grip, or a PS4 controller (above): buttons go by position (its X is the top face button,
  Y the left one, A the right one, B the bottom one; Xbox Y / X / B / A, PlayStation Triangle /
  Square / Circle / Cross). The sticks are shown but only set in `config.toml`.
* The game's own key help at the bottom (Revert to Default, Delete) stays; those keys do nothing
  on this screen.

The screen writes the `[pad]` lines of `config.toml` (other lines and comments stay) and the new
map works at once, also in the next song.

## Settings

The `[pad]` table in `config.toml` maps each input to a function. Inputs go by position: `face_right`,
`face_down`, `face_up` and `face_left` are B / A / Y / X on an Xbox pad and Circle / Cross /
Triangle / Square on a PlayStation pad. `l` / `r` / `zl` / `zr` are LB / RB / LT / RT (L1 / R1 /
L2 / R2). The sticks have up / right / down / left each. Inputs left out keep the Switch defaults
shown in the shipped file. The file is read again within a second of being saved, also during a
song. `MikuPadConfig.log` next to the DLL lists the map in use, any entries it ignored and what
the screen did.

The game's own controller settings stay in the save (the mod writes nothing to the save), so
removing the mod brings them back.

## How it works

One hook on the play input function (`FUN_140274230`, the per-button slot mask). Pad inputs are
hidden from the game's own binding table during that call, and the configured slots of the held
pad inputs are added back. Every button press counts as a new tap, also while another button
on the same note is held (as on the Switch). Menus, the per-song key configs, and arcade controllers are untouched.
The right stick's down direction is read from the axes on Steam Input controllers, because there the
game's own bit for it reports the right stick's right instead. The screen replaces Key Config's
input and draw calls (two jump thunks) while the Controller tab shows, and uses the game's own
dialogs for Initialize / Return. The mod checks the game's build first and hooks nothing on any
other version (see the log). Details: `docs/RE/keyconfig.md` in the MikuPadConfig
repository.
