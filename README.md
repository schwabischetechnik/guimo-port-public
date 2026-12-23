# Guimo for PS Vita

This fork adds a **PS Vita version** of the 1997 DOS game Guimo to the Linux port described below.

![Guimo on the PS Vita, Forest Village (Vita3K emulator)](screenshots/vita_forest_village.png)

**[Download guimo.vpk](https://github.com/schwabischetechnik/guimo-port-public/releases)** · **[Installation, controls, building](VITA.md)** · **[Deutsche Anleitung](VITA.de.md)**

- **You need your own game data** (`GUIMO.JBC`, `GUIMO.DNA`); it is not included.
- **Not yet tested on real hardware**, only in the Vita3K emulator. If you try it on a Vita, please [report how it runs](https://github.com/schwabischetechnik/guimo-port-public/issues).

Credit for the decompilation and the Linux port goes to [experimentos-aleatorios](https://github.com/experimentos-aleatorios/guimo-port-public). Guimo is (c) 1997 Jack in the Box Computing. This is an unofficial project.

---

The original README of the Linux port follows.

# Guimo Native Linux Port

Native 32-bit Linux (SDL2) port of the 1997 MS-DOS game **Guimo**, compiled directly from the [guimo-decomp-public](https://github.com/experimentos-aleatorios/guimo-decomp-public) decompilation sources.

This repository includes the SDL2 HAL, DJGPP compatibility layer, native overrides, and optional high-resolution true-color replacement assets (`assets/hires/`). Original game data files (`guimo.jbc`, `guimo.dna`) are **not** included — supply your own copy of the game data to play.

## Screenshots & Comparisons

### Classic 320×200 VGA vs. Hi-Res Mode (`--hi-res`)

![Classic 320x200 VGA vs. Hi-Res Stage Gameplay](screenshots/compare_stages.png)

### Close-Up Comparisons — Environments, Tiles & Parallax Art

![Close-Up Comparisons — Environments, Tiles & Parallax Art](screenshots/closeup_environments.png)

### Close-Up Comparisons — Title Art, Menus & Super-Res Font

![Close-Up Comparisons — Title Art, Menus & Super-Res Font](screenshots/closeup_art_and_hud.png)

### Title Screen, Character Art & Stage Select

![Title Screen, Character Art & Stage Select Comparison](screenshots/compare_title_menus.png)

### High-Resolution Gameplay Gallery (`--hi-res --scale 4`)

| Deekore Ruins | Forest Village |
| :---: | :---: |
| ![Deekore Ruins Hi-Res](screenshots/hires_deekore_ruins.png) | ![Forest Village Hi-Res](screenshots/hires_forest_village.png) |

| Ghost Castle | Orongo Falls |
| :---: | :---: |
| ![Ghost Castle Hi-Res](screenshots/hires_ghost_castle.png) | ![Orongo Falls Hi-Res](screenshots/hires_orongo_falls.png) |

<details>
<summary>More stages — Star Gate (1280×800 Hi-Res)</summary>

![Star Gate Hi-Res](screenshots/hires_stargate.png)

</details>

## Repository Layout

- `src/hal/` — SDL2 video/audio/input/hi-res HAL (`hal_sdl2.c`) and input recorder (`hal_rec.c`).
- `include/` — Engine and HAL headers.
- `m32/compat/` — 32-bit DJGPP/DOS compatibility shim, entry point, and headers.
- `m32/data/` — Static `.data`/`.rodata`/vtable definitions for native linking.
- `m32/overrides/` — Native-port overrides for decompiled game units that require platform adaptations or enhancements.
- `build/` — Symbol-alias and trampoline generator (`build/gen_syms.py`).
- `assets/hires/` — Optional high-resolution true-color replacement backgrounds, tiles, menus, and font sheets (`--hi-res`).
- `screenshots/` — Promotional hi-res gameplay captures and Classic vs. Hi-Res comparisons.
- `Makefile` — Top-level build targets.

## Prerequisites (Linux)

- 32-bit GCC / G++ (`gcc-multilib`, `g++-multilib` on x86_64 Linux)
- 32-bit SDL2 runtime & headers (`libsdl2-dev` + `libsdl2-2.0-0:i386` / `/usr/lib/i386-linux-gnu/libSDL2-2.0.so.0`)
- `python3`, `make`, `binutils` (`ar`, `nm`)
- A checkout of `guimo-decomp-public` placed alongside this repository (`../guimo-decomp-public`), or specified via `UPSTREAM_DIR=/path/to/guimo-decomp-public`

## Building

```sh
# Release build -> m32/build/guimo
make -j$(nproc)

# Sanitizer debug build (ASan + UBSan) -> m32/build/guimo_san
make san -j$(nproc)

# Custom decomp path
UPSTREAM_DIR=/path/to/guimo-decomp-public make -j$(nproc)

# Clean build artifacts
make clean
```

## Running

Place your copy of `guimo.jbc` in the working directory (or pass `--assets /path/to/dir`), then run:

```sh
# Classic 320x200 VGA look (4x window scale)
./m32/build/guimo --play --scale 4

# With high-resolution true-color replacement assets
./m32/build/guimo --play --hi-res --scale 4

# Fullscreen widescreen overscan + hi-res assets + smooth VSync
./m32/build/guimo --play --hi-res --overscan --smooth
```

### Common Command-Line Options

- `--play` — Launch the full game (requires `guimo.jbc`).
- `--hi-res` — Enable high-resolution replacement backgrounds, tiles, and UI (`assets/hires/`).
- `--hi-res-dir DIR` — Load hi-res replacement assets from a custom directory.
- `--overscan` — Start fullscreen and render map tiles/actors beyond the classic 320×192 viewport.
- `--assets DIR` — Directory containing `guimo.jbc`.
- `--scale N` — Window integer scale factor (`1..6`).
- `--smooth` — Smooth 1:1 monitor-locked VSync with fixed-timestep render interpolation.
- `--no-vsync` — Disable hardware VSync.
- `--fps-overlay` — Display FPS counter.
- `--record FILE` / `--replay FILE` — Record or replay deterministic input traces.
- `--headless` / `--smoke` — Run headless / boot smoke test.
- `--help` — Print all supported options.
