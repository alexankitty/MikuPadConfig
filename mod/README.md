# MikuPadConfig

A [DivaModLoader](https://github.com/blueskythlikesclouds/DivaModLoader) mod (DivaModLoader by
Skyth) for Hatsune Miku: Project DIVA Mega Mix+ on PC. In the rhythm game, controllers use the
Switch version's per-button binding: each physical input does one function (a note, a slide, or a
multi-press). The keyboard keeps the game's own Key Config. Part of the
[miku](../../README.md) project; source in `crates/diva-padcfg`.

## Install

1. Copy this folder (`config.toml`, `diva_padcfg.dll`) to the game's `mods/` folder.
2. Add `"MikuPadConfig"` to `priority` in the game's own `config.toml` (DivaModLoader loads only
   the mods listed there).

`tools/refcap/install-padcfg.sh` builds the DLL and copies it there (an existing `config.toml` in
the game's mod folder is kept).

## Settings

The `[pad]` table in `config.toml` maps each input to a function. Inputs go by position: `face_right`,
`face_down`, `face_up` and `face_left` are B / A / Y / X on an Xbox pad and Circle / Cross /
Triangle / Square on a PlayStation pad. `l` / `r` / `zl` / `zr` are LB / RB / LT / RT (L1 / R1 /
L2 / R2). The sticks have up / right / down / left each. Inputs left out keep the Switch defaults
shown in the shipped file. The file is read again within a second of being saved, also during a
song. `MikuPadConfig.log` next to the DLL lists the map in use and any entries it ignored.

The game's own Controller tab in Key Config has no effect in songs while the mod is on. Its
settings stay in the save, so removing the mod brings them back. The mod writes nothing to the save.
In-game editing is not there yet: the PC game ships the old binding screen's art but no code for
it.

## How it works

One hook on the play input function (`FUN_140274230`, the per-button slot mask). Pad inputs are
hidden from the game's own binding table during that call, and the configured slots of the held
pad inputs are added back. Menus, the per-song key configs, and arcade controllers are untouched.
The right stick's down direction is read from the axes on Steam Input controllers, because there the
game's own bit for it reports the right stick's right instead. Details: `docs/RE/keyconfig.md`
(MikuPadConfig) in the miku repository.
