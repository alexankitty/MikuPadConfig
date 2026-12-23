# MikuPadConfig

A [DivaModLoader](https://github.com/blueskythlikesclouds/DivaModLoader) mod for Hatsune Miku: Project DIVA Mega Mix+ on PC. It brings back the Switch
version's controller binding, one function per button, with its screen in Key Config. What it does and how to install it: [mod/README.md](mod/README.md).

## PS4 controller picture (optional)

Key Config can show a PS4 controller instead of the Joy-Con grip. The art is not included: copy these two files, unchanged, from your own copy of
Project DIVA Future Tone for the PS4 into the installed mod's folder, making the `rom` and `2d` folders yourself.

| From Future Tone | To |
|---|---|
| `rom_ps4_fix_en/rom/2d/aet_ps4_custom.bin` | `mods/MikuPadConfig/rom/2d/aet_ps4_custom.bin` |
| `rom_ps4_fix_en/rom/2d/spr_ps4_custom.farc` | `mods/MikuPadConfig/rom/2d/spr_ps4_custom.farc` |

It shows with every controller but a Nintendo one. With a file missing, the Joy-Con grip stays. More in
[mod/README.md](mod/README.md#ps4-controller-picture-optional).

## Build

```sh
make -j 16          # build/diva_padcfg.dll
make test           # host tests
tools/release.sh    # dist/MikuPadConfig-<version>.zip for players
```

Needed: mingw-w64 GCC (`x86_64-w64-mingw32-g++`), the system `g++`, `make` and `python3`; `wine` lets the release script check that the DLL loads.

| path | contents |
|---|---|
| `src/`, `tests/` | the DLL and its host tests |
| `mod/` | the mod folder as the game takes it, without the DLL |
| `docs/` | [how the game's Key Config works and how the mod hooks it](docs/RE/keyconfig.md) |
| `tools/release.sh` | builds, tests and packs the mod (`--help` lists its options) |

The mod was part of the miku engine repository, PDAHF39s, until 2026-12-23.

## Credits and licence

MIT ([LICENSE](LICENSE)). [DivaModLoader](https://github.com/blueskythlikesclouds/DivaModLoader) is by Skyth. The DLL links the runtimes of
[GCC](https://gcc.gnu.org) and [MinGW-w64](https://www.mingw-w64.org) statically; their notices are in [mod/THIRD_PARTY.txt](mod/THIRD_PARTY.txt).
