# OutRunners — decompilation

**100% decompiled.** Sega's 1992 arcade game *OutRunners* (System Multi 32: V70 + Z80) as native, portable C, verified
frame by frame against the original in state, picture and sound.

![Every function of the game and its sound program, by file, sized by its code](docs/treemap.png)

It is not an emulator: the program is decompiled one function at a time into C that reads as if written by hand. The
method and the decompiler are shared with [segasonic-decomp](https://github.com/cheviman/segasonic-decomp) through
[arcade-decomp](https://github.com/cheviman/arcade-decomp). No game data is in the repository: you bring your own ROM
set (MAME's `orunners`), as with [n64decomp/sm64](https://github.com/n64decomp/sm64).

## Status

| | |
|---|---|
| Functions decompiled, named and clean | 763 of 763 |
| Bytes of the program ROMs accounted for | 1,310,720 of 1,310,720 |
| Scenarios identical to the original (state, picture, sound) | 17 of 17 |
| Board, CPU or MAME left in the game's C | none |

The board's RAM test (`src/arcade/`) is kept as the original: it tests chips a port does not have. Video and sound go
through layers (`runtime/include/video/layer.h`, `runtime/include/sound/layer.h`), so each port writes its own
back-end.

How it is verified, the assets and the tools: [docs/details.md](docs/details.md). The work, pass by pass:
[docs/history.md](docs/history.md).

## Building

You need Python 3.10+, CMake 3.20+, a C11 compiler and SDL2 2.30+ (on Windows, `SDL2-devel-2.32.10-VC.zip` unpacked
in `build/downloads/sdl2/`).

```bash
git clone --recursive https://github.com/cheviman/outrunners-decomp
```

Put your `orunners.zip` in `rom/`, then:

```bash
python tools/verify_rom.py
```

```bash
cmake -S . -B build/cmake
```

```bash
cmake --build build/cmake --config Release
```

```bash
build/bin/orunners
```

The build extracts the assets from your ROM set into `build/bin/assets`. Arrows: wheel, gas and brake; Q/A: gears;
5/6: coins; 1/2: start; F2: test; Escape: quit. A game controller per player works too.

## Legal

BSD 3-Clause (`LICENSE`). The runtime follows MAME's System 32/Multi 32 driver, and `tools/sound_reference/` MAME's
MultiPCM and ymfm's YM3438, both BSD 3-Clause (terms in `tools/core/system32/reference/`). The window port links SDL2
(zlib). OutRunners is a trademark of SEGA; this project is not affiliated with or endorsed by SEGA.
