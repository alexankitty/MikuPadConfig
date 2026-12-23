# MikuPadConfig

A [DivaModLoader](https://github.com/blueskythlikesclouds/DivaModLoader) mod for Hatsune Miku: Project DIVA Mega Mix+ on PC. Replaces the new, limited controller config screen with the old style controller binding interface seen in MM/FT.

<img width="2560" height="1440" alt="Screenshot_20261223_123230" src="https://github.com/user-attachments/assets/b80d215a-aa1d-483d-bac8-6991f5c7bbe9" />
<img width="2560" height="1440" alt="Screenshot_20261223_123203" src="https://github.com/user-attachments/assets/7aa3a1a2-d5e0-4e85-8ea0-991a41c6a9dc" />


## PS4 controller picture (optional)

<img width="2560" height="1440" alt="Screenshot_20261223_123145" src="https://github.com/user-attachments/assets/b9852040-8da3-4be8-a30e-a969d90034e9" />

The mod will show a nintendo controller by default as MM+ still ships the art for it. If you want to display a more accurate controller, you will need to get the PS4 FutureTone assets from a dump of the game and add them to the mod folder shown below.

| From Future Tone | To |
|---|---|
| `rom_ps4_fix_en/rom/2d/aet_ps4_custom.bin` | `mods/MikuPadConfig/rom/2d/aet_ps4_custom.bin` |
| `rom_ps4_fix_en/rom/2d/spr_ps4_custom.farc` | `mods/MikuPadConfig/rom/2d/spr_ps4_custom.farc` |

Nintendo controllers will still display the Nintendo style screen.

## Build

```sh
make -j 16          # build/diva_padcfg.dll
make test           # host tests
tools/release.sh    # dist/MikuPadConfig-<version>.zip for players
```

Needed: mingw-w64 GCC (`x86_64-w64-mingw32-g++`), the system `g++`, `make` and `python3`; `wine` for verifying the DLL loads. (Note: Primarily developed under Linux, some tooling may need to be changed to build for Windows.)

## Credits and licence

MIT ([LICENSE](LICENSE)). [DivaModLoader](https://github.com/blueskythlikesclouds/DivaModLoader) is by Skyth. The DLL links the runtimes of
[GCC](https://gcc.gnu.org) and [MinGW-w64](https://www.mingw-w64.org) statically; their notices are in [mod/THIRD_PARTY.txt](mod/THIRD_PARTY.txt).
