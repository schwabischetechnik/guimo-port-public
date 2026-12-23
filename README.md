# Guimo for PS Vita

This fork adds a **PS Vita version** of the 1997 DOS game Guimo to the [Linux port](https://github.com/experimentos-aleatorios/guimo-port-public) by experimentos-aleatorios.

![Guimo on the PS Vita, Forest Village (Vita3K emulator)](screenshots/vita_forest_village.png)

**[Download guimo.vpk](https://github.com/schwabischetechnik/guimo-port-public/releases)** · **[Installation, controls, building](VITA.md)** · **[Deutsche Anleitung](VITA.de.md)**

- **You need your own game data** (`GUIMO.JBC`, `GUIMO.DNA`); it is not included.
- **Not yet tested on real hardware**, only in the Vita3K emulator. If you try it on a Vita, please [report how it runs](https://github.com/schwabischetechnik/guimo-port-public/issues).

## Where the code comes from
This is a fork: the game code and the SDL2 port are the work of
[experimentos-aleatorios](https://github.com/experimentos-aleatorios/guimo-port-public), based on their
[decompilation](https://github.com/experimentos-aleatorios/guimo-decomp-public). This fork adds the Vita
front end (`vita/`, `Makefile.vita`), fixes for ARM, and support for v2.1 game data.

For the Linux version, its options and the hi-res mode, see the
[original README](https://github.com/experimentos-aleatorios/guimo-port-public#readme).

Guimo is (c) 1997 Jack in the Box Computing. This is an unofficial project.
