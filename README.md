# OutRunners — decompilation

A decompilation of Sega's 1992 arcade game *OutRunners* (System Multi 32: a V70 main processor and a Z80 sound
processor) into native, portable C. It is not an emulator: the game's program is decompiled one function at a time
into C that reads as if it had been written by hand, and the result is verified frame by frame, in state, picture and
sound, against the original program.

The method is the one of [segasonic-decomp](https://github.com/cheviman/segasonic-decomp), and the decompiler and its
tools are shared with it in [arcade-decomp](https://github.com/cheviman/arcade-decomp).

This repository holds no game data. As with [n64decomp/sm64](https://github.com/n64decomp/sm64), you bring your own ROM
set (MAME's `orunners`), and the build verifies it, extracts the assets from it and builds your own executable.

## Status

The whole program is decompiled: every byte of the code ROMs is accounted for, every function has a name and a
comment, and every scenario runs identical to the original in state, picture and sound. The measures come from
`python tools/noise_report.py`, which counts in the C everything that still reads like a processor's or a board's
code rather than the game's own.

| Measure | Today |
|---|---|
| Clean functions: nothing of the board, the CPU or the decompiler left in them | 763 of 763 (100%) |
| Clean lines of code | 24,168 of 24,168 |
| Functions clean but for what the C keeps to do what the original does (`faithful`) | 763 of 763 |
| Partial writes of a variable left (`partial_writes`) | 0 |
| Sites of the board's memory model left (casts of work RAM addresses, address values, page links, pointer conversions) | 0 |
| Game functions out of the board's memory model | 718 of 718 |
| Sound program functions out of the sound board's memory model | 45 of 45 |
| Gotos, control flags, functions or memory named after an address, registers as names | 0 |
| Scenarios identical to the original, with video and sound | 17 of 17 |
| Addresses the scenarios execute that the static analysis finds without traces | 16,206 of 16,206 |
| Bytes of the program ROMs accounted for: code 80,765, described data 51,132, referenced data 1,178,471, fill 352 (`python tools/coverage.py`) | 1,310,720 of 1,310,720; none is unknown |

What is left, and why it stays:

- **Partial writes counted apart**, each with its reason in `tools/game_profile.py`: 14 values the original builds a
  bit or a byte at a time (a CRC, the EEPROM's and the A/D converter's serial bits, the random number generator), 4
  where its narrow arithmetic carries out of the part it writes, and 6 whose kept part the game's values never reach.
- **`src/arcade/`**: the board's RAM test (MEMORY TEST in the test mode) is the arcade's own code. It tests chips a
  port does not have, so it is kept as the original and left out of the measures.

The full history of the work, pass by pass, with the measures of each step, is in [docs/history.md](docs/history.md).

## How it is verified

**Scenarios.** `tests/controls/` holds 17 control scripts: the attract mode, a game until GAME OVER, races to all ten
goals of the map (the `race_*`, `route_*` and `two_players` scripts; `tools/make_routes.py` writes the routes), a name
typed into the entry, the settings saved and loaded again, and every page of the test mode with its 122 sounds. Each
script runs on the reference and on the decompiled game, and every frame is compared: the game's state, both screens'
pictures and the sound board's samples and memory.

The reference is the original program on MAME's V70 and Z80 cores against the board model in `runtime/` (`s32ref`,
built from `tools/core/system32/reference/`): the picture and the sound are compared with its, frame by frame. The
game keeps its state in its own structures, not as the board's bytes, so the state is compared with references made
from the game itself (`python tools/state_references.py`), once from a build whose state was checked against the
original's frame by frame, and again only when a change of the C changes the state on purpose.

```bash
python tools/check_scenarios.py --native-only --video --sound
```

`--native-only` reuses the reference's results already in `build/scenarios/` (a script without them runs on the
reference first); without it, the reference runs again and its results are written over. `python
tools/check_scenarios.py --reference-only` runs the reference alone. Names of scripts (`coin_start test_mode`) run only
those. The script ends with the static check: every address any scenario executed has to be among those the analysis
of `symbols.txt` finds with no traces.

**Sound.** The game's sound has nothing emulated: the sound program in C plays its notes through the sound layer on a
sampler written for the game, from the WAV files and tables of `assets/sound/`. `tools/check_sound.py` checks it in two
links: the sound program's C with the original's timing in it is the reference's sound, sample for sample; and the
game's own sound is what that C plays at the game's rates, every event at the same time.

```bash
python tools/decompile_sound.py --timed --out build/sound_timed
```

```bash
python tools/check_sound.py
```

(The first command writes the timed C, which the build then turns into `orunners_sound_reference`.)

**Other builds.** The same scenarios run on a big-endian build under `qemu-ppc` (`tools/big_endian_scenarios.py`,
`cmake/powerpc-linux-gnu.cmake`), with `-DORUNNERS_BYTE_ORDER_CHECK=ON` (the state in the V70's byte order on any
processor), with `-fsanitize=alignment` (`-DORUNNERS_ALIGNMENT_CHECK=ON`) and with AddressSanitizer
(`-DORUNNERS_ASAN=ON`). `python tools/decompile.py --checks` writes a build in which a jump through a table with an
index the table does not hold stops the game with the address the original would have jumped to.

**After a change.** `python tools/select_scenarios.py` says which scenarios a change has to run again: it compares
`src/` with the state last verified, function by function, and lists each scenario that executed a changed function,
with why. `--run` runs them, `--cover` the fewest that run every changed function, `--big-endian` the same for the
big-endian build, and `--save` records the state as verified after a full run.

**No ROM in the executables.** `python tools/rom_in_executables.py` looks for the ROM set's content in the built
executables: the game's hold none.

## Layout

```
src/                 the decompiled game, one file per subject, as the original's modules lay it out
  system/            boot and the main program, interrupts, inputs, coins, settings, the LCD, sound requests,
                     the test mode
  engine/            the object list and the sprites
  race/              the course, the player's car, the other cars, physics, hits, the HUD, the link board
  objects/           traffic, scenery, backgrounds, the road's surface, people, the car radio
  scenes/            attract mode, title, game modes, car select, route map, name entry, ranking
  video/             palettes, text, the tile pages' unpacking
  sound/             the sound program (the Z80's), decompiled the same way
  arcade/            the board's RAM test: the arcade's own, kept as the original, not translated
  world.c            what the game keeps beside its state: its objects' links and their accessors
  ram.h              the game's state: struct game and its structures
  game.h             the game's prototypes
  table.c            the registers the whole program shares and the reset entry
runtime/             what the game runs on: the asset loader, the tasks, the video and sound layers and their
                     PC back-ends, the board model the reference uses
ports/sdl2/          the window port (orunners)
ports/headless/      the headless game the scenarios run (orunners_game_headless)
tests/controls/      the scenarios' control scripts (format in runtime/include/s32/script.h)
tools/               the game's tools; tools/core/ is arcade-decomp (a git submodule)
symbols.txt          every function, table and variable of the program, with the evidence for each name
sound_symbols.txt    the same for the sound program
assets.json          where each asset is in the ROM set (positions only)
asset_links.txt      what each link of the program's data leads to, which the extractor writes into the assets
```

**Video and sound go through layers, so each port writes its own back-end.** The game draws by writing the records of
the video layer (`runtime/include/video/layer.h`): the sprite list's entries, the text layer's cells, the tiles' pixels
and pages, the scrolls and line tables. `runtime/src/video_layer.c` is the PC's back-end; a port gives the same records
to its own hardware. The sound program calls the sound layer (`runtime/include/sound/layer.h`), an event at a time
with musical values (the screen whose speakers play it, a sample, a pitch, a level); `runtime/src/sound_layer.c` plays
them on the game's sampler, and a port can give them to its own. `python tools/sound_events.py` writes, for each
scenario, the events a port's layer has to play.

## Getting started

Requirements: Python 3.10 or newer, CMake 3.20 or newer, and a C11 / C++17 compiler (Visual Studio Build Tools on
Windows, GCC or Clang on Linux, Xcode's command line tools on macOS). The C++ is the reference's. The
window port needs SDL2 2.30 or newer: on Windows its development package for Visual C++ (`SDL2-devel-2.32.10-VC.zip`)
unpacked in `build/downloads/sdl2/`, elsewhere the system's (`libsdl2-dev` on Debian and Ubuntu); or, with
`-DORUNNERS_STATIC_SDL2=ON`, SDL2 built from its source into the executable. On Linux and macOS, run the commands
below with `python3`.

Clone with the submodule (`git submodule update --init` in a clone made without it):

```bash
git clone --recursive https://github.com/cheviman/outrunners-decomp
```

1. Put your MAME `orunners.zip`, or the files inside it, in `rom/`, and check it (CRC32 and SHA-1 of every file):

   ```bash
   python tools/verify_rom.py
   ```

2. Build. The build extracts the assets from your ROM set into `build/bin/assets` and puts the executables in
   `build/bin/`:

   ```bash
   cmake -S . -B build/cmake
   ```

   ```bash
   cmake --build build/cmake --config Release
   ```

3. Play it in a window:

   ```bash
   build/bin/orunners
   ```

   Both screens side by side, the cabinet's two seats. Arrows: the wheel, gas and brake; Q and A: shift up and down;
   space: the DJ, `[` and `]`: the songs; 5 and 6: coins; 1 and 2: start; 9: service; F2: test; F11: full screen;
   Escape: quit. One game controller per player: the left stick steers, the triggers are the pedals, the shoulder
   buttons the gears. `--script FILE` plays a control script instead (`--fast` without waiting for the frames' time).

   The game keeps its settings (`orunners.eeprom`) and the bookkeeping and course records (`orunners.bookkeeping`)
   beside the executable on Windows, and in `~/.local/share/OutRunners` or `~/Library/Application Support/OutRunners`
   on Linux and macOS. It loads its assets from `assets` beside the executable (beside the .app on macOS), from that
   folder in the user's data folder, or from the current folder; `--assets FOLDER` picks another.

4. Verify it against the original (see "How it is verified"):

   ```bash
   python tools/check_scenarios.py --reference-only
   ```

   ```bash
   python tools/state_references.py
   ```

   ```bash
   python tools/check_scenarios.py --native-only --video --sound
   ```

   The first command writes the state references from your build, once; the second compares every frame's state with
   them, and the picture and the sound with the reference's.

To write the C again from the ROM and the symbols: `python tools/decompile.py` writes `src/`, and
`python tools/decompile_sound.py` writes `src/sound/` from `sound_symbols.txt`. The result is the C in the repository,
byte for byte.

## The assets

The ROM set never goes into the repository and no executable holds any of it: the build extracts the assets into
`build/bin/assets`, and the game loads them as files. `python extract_assets.py` does the same by hand, into `assets/`
(`--into FOLDER` for another, `--only TYPE` for one type, `--force` again, `--clean` to remove them, `--check` to build
the chips back from the assets and compare them with the ROM set). An asset is extracted again whenever a file its last
extraction read has changed, so the assets always match the symbols.

`assets.json` says where each asset is, and the files beside it say how the assets are cut and named, in positions,
numbers and names only: `tilesets.txt`, `sprite_sheets.txt`, `pcm_samples.txt`, `tile_palettes.json`,
`sprite_palettes.json`, `read_crossings.txt`. In the assets' folder:

- `tilesets/`: one tileset per subject (`road.png`, `courses/japan.png`), 8-bit indexed PNGs of 16x16 tiles.
- `sprites/`: one sheet per subject, one row per animation, with a JSON beside each saying where each piece goes.
- `sound/samples/`: the samples as 8-bit WAV files by what plays them (`engine/`, `speech/`, `drums/<song>/`...),
  with a `smpl` loop where they loop; `sounds.txt` beside them lists the 512 sounds the notes play.
- `sound/data/`: the music, the effects, the DJ's voices and the sound sets' commands as Standard MIDI Files, one tick
  per tick of the sound program; the sound program's tables as text.
- `data/`: the program's data as text files by subject, beside the C that reads them (`data/race/course.txt`), in one
  typed format (`tools/core/formats/typed.py`) that the game's loader reads as it is: a `layout` line names the
  columns, then one record per line; addresses are written as the names of what they point to.

## Tools

`tools/core/` is [arcade-decomp](https://github.com/cheviman/arcade-decomp), shared with segasonic-decomp: the V60/V70
and Z80 decoders and lifters, the static analysis, the decompiler, the checks and the data and asset formats.
`tools/game_profile.py` tells the core about OutRunners, and the scripts of the same names in `tools/` run the core's.
A change to the decompiler goes to arcade-decomp, is checked on OutRunners, and comes here as a newer commit of the
submodule.

| Tool | What it does |
|---|---|
| `verify_rom.py` | Checks the ROM set in `rom/` |
| `disassemble.py` | Recursive disassembly from `symbols.txt`, with no traces |
| `coverage.py` | Accounts for every byte of the code ROMs: code, data, or fill |
| `decompile.py`, `decompile_sound.py` | Write `src/` and `src/sound/` from the ROM and the symbols |
| `recompile.py` | The translation scaffold: the program translated one instruction at a time, the first step before the decompiler |
| `noise_report.py` | The measures of the status table |
| `check_structure.py` | Checks that the C's ifs, loops and switches do what the program's jumps do |
| `check_scenarios.py` | The scenarios against the reference (no `--help`: an unknown option starts the full run) |
| `check_sound.py`, `sound_events.py` | The sound against the original's; the sound layer's events |
| `select_scenarios.py` | The scenarios a change has to run again |
| `big_endian_scenarios.py`, `width_census.py`, `state_diff.py` | The big-endian build: its scenarios, the census of the original's access widths, a frame's state compared across byte orders |
| `memory_census.py`, `render_state.py` | Development aids: what each memory access of the C reaches; a state dump's text layer and tile pages as PNG |
| `rom_in_executables.py` | Checks that no executable holds the ROM set's content |
| `make_routes.py` | Writes the route scenarios |
| `orunners_rom.py`, `tilesets.py`, `sprite_sheets.py`, `pcm_samples.py`, `palette_census.py`, `read_crossings.py`, `formats/` | The ROM set and the assets' cuts and formats |

## Legal

- This project is licensed under the BSD 3-Clause License; see `LICENSE`.
- The board's runtime (`runtime/`) follows the behaviour of MAME's System 32 and Multi 32 driver, and
  `tools/sound_reference/` that of MAME's MultiPCM and ymfm's YM3438, BSD 3-Clause, whose terms are in
  `tools/core/system32/reference/mame/LICENSE` and `tools/core/system32/reference/ymfm/LICENSE`.
- The window port links SDL2 (zlib License); the packages the CI makes carry it inside the executable, with its terms
  and the ones above in `licenses/`.
- OutRunners is a trademark of SEGA. This project is not affiliated with or endorsed by SEGA.
