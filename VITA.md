# Guimo for PS Vita

PS Vita target for [guimo-port-public](https://github.com/experimentos-aleatorios/guimo-port-public),
based on the decompilation in [guimo-decomp-public](https://github.com/experimentos-aleatorios/guimo-decomp-public).
All credit for the decompilation and the Linux port goes to those projects; the game is
(c) 1997 Jack in the Box Computing. **No game data is included** - you need your own copy.

Status: tested in the Vita3K emulator, not yet on real hardware. Stages were not played to
their regular end and boss fights are untested.

## Install
1. Install `guimo.vpk` with VitaShell.
2. Copy `GUIMO.JBC` and `GUIMO.DNA` from your copy of the game to `ux0:data/guimo/`.

## Controls
| Button | Stage | Menus |
|---|---|---|
| D-pad / left stick | move, jump, duck | select |
| Cross | jump | confirm / yes |
| Square, R | fire | confirm |
| Circle | change weapon | back / no |
| Triangle | Eggy | - |
| L | shield | - |
| Select (hold) | map | - |
| Start | pause | - |
| Start + Select | leave stage | - |

The default is a full-screen 960x544 view. For the original 4:3 view create
`ux0:data/guimo/guimo.cfg` containing `--scale 1`.

## Build
With [VitaSDK](https://vitasdk.org/) (including SDL2) and `guimo-decomp-public` cloned next to this repository:

    make -f Makefile.vita -j8        # -> build-vita/guimo.vpk

`make -f Makefile.vita TARGET=armlinux SDL_STUB=<stub.o>` builds a headless ARM Linux binary for
comparing frame checksums with the x86 build under qemu-arm.

## Changes to the port
- ARM support: x86 register pins removed, call argument order pinned (`arg_order.h`), linker trampolines.
- Support for v2.1 game data: `.MAT` maps are converted to `.MAO`, missing `ARROWS` / `DRIBB` assets are skipped.
- Vita front end (`vita/`): pad mapping, start-up checks, LiveArea; the HAL uses the SDL2 renderer.
