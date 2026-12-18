# OutRunners — history of the decompilation

How the decompilation got where it is, pass by pass, condensed from the journal the README kept while the work went on.
Each entry gives the measures of its time; the measures of today are in the [README](../README.md#status).

The work went in two phases. The first decompiled the program: the board model and the reference, the scenarios, the
static analysis and the coverage of every byte, the translation scaffold, then the decompiler and its rounds of
cleaning toward C that reads as written by hand. The second took the C out of the board: the game's state from the
board's work RAM into the host's own structures and pointers, the program's data from ROM addresses into named tables
and assets, a big-endian build to prove the C does not lean on the processor, and video and sound through layers of
their own with nothing emulated.

## The measures when the journal was closed

### Clean C
- `clean` mode of `python tools/noise_report.py`: 763 of 835 functions (91.4%) and 27,503 of 27,698 lines (99.3%) hold nothing the table under "What is left, and why" counts.
- The rest is what the C has to keep: `R12` and `R14` where a value passes between object handlers; several fields moved in one access as the original's one instruction moves them; a byte or halfword changed with the rest kept; and the memory the memory test and the copy reach by address (`MEMORY_ROUTINES` in `tools/game_profile.py`, each with why).
- Without those (`faithful`), all 835 functions and 27,698 lines are clean — the goal before the ports.

### Native state
- Game state is reached as C reaches its own: structures, arrays and pointers (`game`, `object->...`, `screen`).
- Layout matches the board's work RAM, so each frame's state compares byte for byte.
- 669 of the game's 773 functions (86.5%) and 25,262 of 25,510 lines (99.0%) touch none of the board's memory model (addresses used as values, links within a 64 KB page, memory moved through its address).
- In the sound program, 60 of 62 (2,186 of 2,188 lines).

### Native sound
- The sound program in C plays notes on a sampler written for the game, from the WAV files and tables of `assets/sound/`.
- The arcade's sound hardware appears only in the tools that compare that sound.

## Phase 1: the decompilation

### ROM set verification
- MAME set `orunners`, World, verified by CRC32 and SHA-1 of every file.

### Multi 32 board model
- Board model in C (`runtime/`): memory map, interrupt controller and timers, the two I/O chips, EEPROM, the A/D converter of the wheels and pedals, and the link board with no other cabinet on the line.

### Reference run
- `s32ref` runs the original program on MAME's V70 core against that model, with MAME's Multi 32 video drawing both screens.
- It boots, runs the attract mode and plays a scripted game, the same frame by frame each run.
- Sound: the sound program on MAME's Z80, with ymfm's YM3438 (used only for its timer) and MAME's MultiPCM playing the music and effects (`s32ref --sound-wav`), the same sample for sample.

### Scenarios
- `tests/controls/`: the attract mode; a game until GAME OVER; races to all ten goals of the map, the race time held by a poke (`race_*`, `two_players`, and the `route_*` that `tools/make_routes.py` writes, turning the wheel before the forks a route takes); a name typed into the entry; every page of the test mode and its 122 sounds.
- Between them they execute 16,103 addresses (`python tools/check_scenarios.py --reference-only`).
- The game has no continue.

### Recursive disassembly
- `tools/disassemble.py`, from `symbols.txt`, without traces: the vectors, the tables of code addresses next to the jumps that read them, the object handlers (stored in field 4, from lists, tables of lists and the streams of objects along each stage's road, which fork with the route) and a timeline.
- 19,708 instructions in 640 functions, no invalid or overlapping paths, and all 16,103 addresses the scenarios execute among them.

### Coverage
- `tools/coverage.py`: every byte of the code chips is code, data the code or the tables `symbols.txt` describes point at, or fill; none is unknown.
- `s32ref --rom-reads FILE` lists what a run reads of the ROM as data, by instruction.
- 52 functions nothing calls are decompiled with the rest; they are in `symbols.txt` too (its last section).
- 1,039 bytes of code are left out of the C: the reset vector's jump and 14 places of dead code that jump or call into the middle of functions the game runs, whose C would cut them in two.

### Translation scaffold
- `tools/recompile.py`: the program translated into C one instruction at a time, 615 functions that the V60 runtime (`runtime/src/v60.c`) runs a frame at a time.
- `orunners_headless` matches the reference frame by frame in all 16 scenarios.
- The game runs two tasks, each on a stack of its own, and its VBLANK handler swaps them; their C runs on native stacks (`runtime/src/tasks.c`).

### Decompiler, first pass
- `tools/decompile.py`: the program decompiled into C, in `src/`: 671 functions with no goto, run a frame at a time by `runtime/src/game.c`.
- `orunners_game_headless` matches the reference frame by frame in all 16 scenarios.
- `tools/check_structure.py` finds the C's ifs, loops and switches doing what the program's jumps do in every function, even ones no scenario runs (and the sound program's 60, with `--sound`).
- The VBLANK handler asks the runtime to swap the tasks (`swap_tasks`), and a function that returns for its caller too says so (`left_caller`).
- Shared registers are globals, a copy per task: `current_object`, `player_car`, `screen` (named by `symbols.txt`), and `R12` and `R14`, scratch registers whose last value the next function may read: globals named after them only where a value crosses a function, locals with their own names elsewhere (716 uses of the globals, which `tools/noise_report.py` counts, 932 before; R27 and R28 are locals: 1,495 uses with them).
- Structures are typed (`tools/core/decompiler/pointers.py`, with `tools/game_profile.py`): the objects (0x100 bytes, 124 in the page of each screen's block), the screen's car (0x200 bytes at 1000 of the block), the course's ring of segments (128 of 0x20 bytes from 2000 of the block) and the block of the screen a task runs (`SCREEN_1`, `SCREEN_2`), read as `OBJECT(p)->field`, `CAR(p)->field`, `ROAD_SEGMENT(p)->field`, `SCREEN(p)->field`, each player's race record (`RACE(p)`, declared in `symbols.txt`) and the objects' area below each screen's block (`OBJECT_AREA(screen - 0x8000u)`): the lists of objects and their slots.
- What the code reaches by its own address reads as a field (`SCREEN(SCREEN_1)->game_mode`, `RACE(RACE_COPY_1)->entry_frames`), an object whose handler is set to a family's function as that family's, and arrays by element (`time_difficulty[1]`, `video_registers[16]`).
- The objects' code is named and commented, family by family, with each family's own fields: scenery and traffic, the player's car and the race display, the radio and its DJ, the title, attract and select screens, the route map, the name entry.
- So is the rest: the boot and the two tasks' frame loops, the game's modes and steps, the race's logic and the link between cabinets, the sprite lists and the board's services (sound requests, palettes, text, the EEPROM, coins and bookkeeping), the test mode and the interrupt hooks, with the work RAM variables and screen fields they use. Unreached code is named and commented too ("Unused:").
- The sound program is named in `sound_symbols.txt`: one driver for both screens, each with its page of commands, eight sequence players and a queue of MIDI messages, played on 24 sampled voices and six of a synthesizer (silent in the arcade: no request plays them), and the engine and tyre noise the game drives through the page (the game's side of the shared RAM has the same names).
- Every parameter, result and local is named by what it holds (`symbols.txt`'s param, result and local lines: 2,100 were named after a register and 565 values the decompiler works out once were numbered), and so are the values a string move fills with. Where a partial write chains two register values into one variable, its name says both (`model_then_animation`).
- Every variable has a name, and every field but 11 uses of fields still named after their offset (`tools/noise_report.py`, unk_fields; 79 before): the bytes of two families' arrays, cleared as a word, a halfword and two bytes (the car radio's `car_models`, the checkpoint board's `row_steps`: a family's field cannot be an array yet), and fields of objects of two families (the choice flags `car_select_entries_run` starts) or of any (`start_object_list`'s number in its list).

### Typed memory access

- Memory reached through pointers is now typed as structures: work RAM, program ROM, video RAM, sprite RAM, sound program RAM, locals, parameters, and fields.
- Examples: `mem_read16(projected_segment + 4u)` reads `PROJECTED_SEGMENT(projected_segment)->x`, `NAME(p)[i]` reads `OBJECT_WORDS(object_bytes)[1] = 0u`, `SCREEN(screen)->places[player]`.
- Board registers have names: `MACHINE_ID_TEXT_CELL`, `NBG0_SCROLL_X[layer]`, `io_read8(IO_1_CNT)`, `io_write16(board_records, ...)`: `board_registers`.
- Computed-address reads and writes dropped from 2,877 to 150 (`tools/noise_report.py`, `mem_access`).
- `tools/memory_census.py` reports what each access reaches over the scenarios (build with `ORUNNERS_MEMORY_CENSUS`).

### Game video and sound

- `runtime/src/video.c` draws both screens.
- The sound program is decompiled into C (`src/sound/`, `tools/decompile_sound.py` from `sound_symbols.txt`), runs at its own rates (`runtime/src/sound_schedule.c`), and plays events on the sampler (`runtime/src/sampler.c`).
- Sound events are defined in `sound/layer.h`: a note, its pitch, its level, the engine, the tyres.
- No processor or sound chip is in the game.
- `orunners_game_headless` matches the reference frame by frame in state and picture in all 17 scenarios (`python tools/check_scenarios.py --video --sound`).
- Sound is proved in two steps (`tools/check_sound.py`): with the original's timing on chip models (`tools/sound_reference/`, never linked into the game) it gives the reference's samples one for one; at the game's rates it gives the game's, one for one, with the same events.
- Excluded from comparisons: V70 and Z80 stacks (not kept in C memory) and test-mode RAM copies in sprite RAM (`runtime/include/s32/machine.h`).

### SDL2 window port

- Port in `ports/sdl2/`: both screens, sound, keyboard and game controllers.
- A control script played in the window gives the reference's frames (`coin_start`: state, picture and sound).

### Asset extraction

- `extract_assets.py` (driven by `assets.json`, positions only) produces named files in standard formats.
- Tiles: 37 tilesets by subject (`tilesets.txt`).
- Sprites: 264 sheets by subject (`cars/<car>/`, `scenery/<course>/`, `hud/`, `traffic/`...: `sprite_sheets.txt`).
- Samples: 219 WAV files by what plays them (`pcm_samples.txt`), with the 512 sounds they make as text.
- Music and sound effects: 324 MIDI files.
- Program and sound program tables: text records with field names and addresses written as the names of what they reach.
- `python extract_assets.py --check` rebuilds the 17 chips byte for byte.

### ROM-free loading

- The game loads the extracted files at start (`runtime/src/assets.c`, `assets_media.c`, `assets_midi.c`), each in its own memory block.
- No ROM image, no chip-sized region, no mirrors, banks or interleaving.
- Tables are read by name (`game_mode_jumps[mode]`, `game_tables` in `src/table.c`); addresses in variables reach data through the assets index (`data_at`).
- Video draws tiles from tilesets by number and sprites from sheets by place; the sampler plays WAV files; the sound program reads tables and rebuilds sequences from MIDI files.
- The loader reads the ROM's data byte for byte: 818 pieces for the program and 396 for the sound program.
- The 16 scenarios are identical in state, picture and sound.
- The reference and translation scaffold read the ROM set at start, as MAME does; the memory test's ROM part is the board's (`runtime/replaced.txt`).

### Named program ROM data

- Program ROM records are structures (`ROAD_ROW_RECORD(road_row_record)->animation`, `SPRITE_SIZE_STEP(size_step)->source_size`, `car_handlings[model]`).
- Lists are typed (`FLASHING_SCENERY_PALETTES(palettes)[0]`).
- Every table has a name; none is named after its address (709 uses before, `tools/noise_report.py`, `rom_names`).
- 26 ROM reads remain (598 before, `rom_reads`): 16 in `player_car_extend_course` and `player_car_build_segment` (course stream with variable-width operands), 9 in the input test's list (one pointer through two layouts), 1 in the road objects' stream after a fork.
- Every ROM address used as a value has a name (101 before), except 2 (`raw_rom_addresses`): jump targets in `car_radio_update` and `song_title_show`.
- Data text files go by subject, grouped with the C file that reads them most (`assets/data/race/course.txt` with `src/race/course.c`).

### Source layout by subject

- Files follow the original's modules (`symbols.txt` file lines): `src/system/` (main program, settings, inputs, coins, bookkeeping, sound requests, LCD, interrupts, test mode), `src/video/` (chips, unpacking, palettes, text), `src/engine/` (objects and sprites), `src/race/` (player car, physics, course, other cars, hits, race display, link between cabinets), `src/objects/` (scenery, traffic, race people, road surface, backgrounds, car radio), `src/scenes/` (game modes, attract mode, title, coin prompts, car select, ranking, name entry, route map), `src/sound/` (sound program: main loop, MIDI messages, FM voices, engine noise, sequences).
- Each file has its header and contents.

### Linux and macOS builds

- Builds with GCC and Clang as well as MSVC.
- GitHub Actions builds on every push for Linux, macOS (`.app` for Apple silicon and Intel), and Windows, with no ROM set and SDL2 inside the window port (`.github/workflows/build.yml`).
- On Linux (Ubuntu 24.04 on WSL, GCC 13 and Clang 18) the 16 scenarios were identical to the reference in state, picture and sound (with the earlier assets pack; not re-run since the switch to asset files).
- The macOS build has not been run on a Mac yet.

## Phase 1: the rounds toward C written by hand

### Round 1: jump tables, locals, and cross-function tracking

- Jump tables become switches with no `default:`. `--checks` builds a version that stops on an out-of-range index; the 16 scenarios still run.
- R12 and R14 become locals where their value stays within a function.
- Call arguments and return values are tracked bit by bit across functions (`knownbits.across`). A function returns no more than its callers read.
- A register handed back unchanged is no argument its caller has to work out.
- A pointer moved within its 256-byte page reads `IN_PAGE(queue_pointer, write_index)`.
- Partial writes: 439 → 245. Casts: 2,856 → 2,796.
- `tools/check_structure.py` finds every function's control flow as the program's jumps.

### Round 2: cross-function tracking and array access

- What a function reads to work out R12 and R14 is tracked the same way as return values (`draw_object`'s R0).
- Bits known zero start from all of them and are taken back until nothing changes, finding a value that goes round between calls (`insert_coin`'s credits).
- A bit tested by a constant reads that bit alone. Pointer output is worked out only as wide as callers read it.
- Stack slots are tracked a part at a time, as registers are.
- Memory accessed by a computed number reads as the arrays it is: `route_branches[forks_reached - 1]`, `checkpoint_orders[checkpoint_offset * 4u + pass_player]`, `RACE(RACE_COPY_1)[player].segment`, `ROAD_SEGMENT(screen + 0x2000u + offset)->half_width`, `row_steps[row_player]`.
- Partial writes: 245 → 180. Memory reached by address: 149 → 82. Casts: 2,796 → 2,749.
- The 16 scenarios identical in state, picture and sound. `tools/check_structure.py` reports 0 problems.

### Round 3: named tables and object fields

- Data walked through one pointer at several widths reads as the bytes of a named table (`COURSE_BYTES(course_place)[0]`, `AS16(INPUT_TEST_BYTES(item)[0])`).
- A fork's table of the road objects' streams becomes its own elements. No data is read through its ROM address any more (26 before).
- Object fields every family numbers alike have names of their own (`number`, `car`, `car_colour`). No field is named after its offset (5 before).
- What a search or string move leaves in a register points where `symbols.txt` says (`OBJECT_SLOT_FLAGS(free_flag)[0]`, `LCD_CHARACTERS(text_end)[0]`).
- A register can point at a variable (the test mode's R20 at `time_difficulty[stage_item - 1u]`).
- The screens' pages of the sound RAM are accessed by the screen's index. A word written at an element of an array of halfwords is `AS32` of it (`AS32(video_registers[32 + index * 2u])`).
- A switch case that goes on to the start of another falls through, as C cases do (`lap_timer_update`, no control flag left).
- Memory reached by address: 82 → 53.

### Round 4: state machine fall-through and push/pop tracking

- State machine cases that go on into another case are written as C cases that fall through, stop where another case starts, leave by break, or copy a small case they jump to (`song_title_show` has no control flag left, `player_car_move_view` 2 of 3, `car_radio_update` 5 of 7).
- Bits known zero go through what a function pushes and pops (the sound test's codes and the name entry's letters read as their tables, `sound_test_codes[sound_number]`).
- Memory reached by address: 53 → 48. Partial writes: 180 → 174. Casts: 2,747 → 2,732.

### Round 5: control flags

- State machine cases inside a loop are written the same way. A case that falls through takes their code where it is copied (`checkpoint_board_update`).
- A jump into a state's case right after storing its number is the switch running again: `state = 0xFu; continue;` (`route_map_update`, the car select's attendant).
- A switch in a loop whose cases go round again or leave it ends with a break (`init_screen`'s course walk).
- Where flags are still left, the head of a loop around another one, a small block several jump to, and a larger piece of a loop entered at two places are copied (`player_car_move_view`; `palette_fade_step` 3 of 9).
- The station's DJ, which four states of the radio jump to, is extracted as its own function (`car_radio_talk`, a `func` line, out of `car_radio_update`).
- Control flags: 15 functions and 59 flags → 10 and 38. ROM addresses printed as numbers: 4 → 0.

### Round 6: results written back

- A function that hands results back through pointers is also written with one way out at its end, which the C keeps when it writes results back before fewer returns, or as few in fewer lines (`playlist_command`'s commands are cases that break, `vector_angles` an if and an else).
- A call whose result is the function's own as it ends gets the caller's pointer: `*p_leftover = x; draw_object_at_scale(..., p_leftover, ...);` (the seven `draw_object_*` routines).
- A copy of a function's code keeps the variables of the base a field access adds up (`ROAD_SEGMENT(screen + 0x2000u + (ring_offset & 0xFFFu))`).
- Results written back before an early return: 64 → 13.

### Round 7: control flags and memory by address

- Ways of a case that goes on into the next one meet where that one starts (`race_background_update`, no flag left: `if (stage_background_change == 0u) { if (new_branch == 0u) break; new_branch = 0u; }`).
- The switch runs again for a state's case also where its block does something before it switches, where the state is stored with the fields after it in one word, and where other fields are stored after it (`player_car_update`, 1 flag of 3).
- A pointer the code keeps on the stack keeps its type (`CAR_SELECT_TILEMAP_SETUP(setup_bits - 0x1Cu)->video_register_bits`, the road surface's line scroll, the sound program's voices and sequence players).
- A typed local stays a variable where its one use is a memory access (`ROAD_SEGMENT(car_segment_record)->half_width`, `TEXT_LAYER_CELLS(cursor_cell)[0]`).
- The road rows' last sprites are `SPRITE_WORDS`. The board's memories read the work RAM or the program's chips where the game points there, as the bus does.
- A device's place moved by a constant, or with its low byte replaced, is still the device (the link board's flag, the input test's ports).
- Control flags: 10 functions and 38 flags → 9 and 35. Memory reached by address: 48 → 27.

### Round 8: partial value composition

- A part a write keeps of a register that holds the same constant on every way into the block is that constant (`unpack`'s offset back, `0xFFFF0000u | AS16(PACKED_BYTES(source)[0])`; the test mode's minus sign, `0x642Du`).
- A parameter `symbols.txt` says points at a structure is a pointer where the function only puts an address together from it (`sequence_player = IN_PAGE(player, 0x1Bu)`).
- A pointer moved to another place of its 256-byte page says so with `IN_PAGE` (the input test's ports of an I/O chip, `r12 = IN_PAGE(port_a, 0xAu)`; the test mode's settings walked by their places).
- A small tail written again where it is jumped to does not take the one way back with it (`player_car_drive` writes its results once, at its end).
- The objects' lists are cleared through a pointer to blocks of eight bytes (`OBJECT_LIST_BLOCK(list_block)->low`).
- The crash of the screen's car, state 5 of `player_car_update`, is extracted as its own function (`player_car_crash_step`, a `func` line). `player_car_update` has no flag left.
- Mixed partial writes: 37 → 28 lines, in 22 → 16 functions. Results written back before an early return: 13 → 9. Memory reached by address: 27 → 25. Control flags: 9 functions and 35 flags → 8 and 34.

### Round 9: control flags

- Control flags: 8 functions and 34 flags → 0.
- Register values traced from constants set by functions and callers, and from the program ROM's tables (`ranges.py`).
- A loop entered from several places gets a copy of the rest of the round those ways start (`palette_fade_step`: the scan for the first colour still fading goes on into the loop of steps at its red, green or blue).
- A loop whose ways out run through code of their own goes on where they meet.
- A test repeated with nothing changed goes straight to its side (`race_car_draw` tests the rival flag twice).
- A short way out several blocks lead to is written as a small loop where each is (`road_surface_lines`' step to the next segment and its copy of the points left).
- A function can return to its caller at an exit (`exit` lines: `second_task_frames`, both screens' frames, returns when the test mode starts, as C cannot break out of two loops).
- Pieces several ways run into become functions (`func` lines): `player_car_engine_wheelspin`, `_grip`, `_standing`, `_revs`; `race_car_draw_behind`, `race_car_draw_link`; `name_entry_read_wheel`, `name_entry_choose`, `name_entry_finish`, `name_entry_store_record`, `name_entry_draw_time`; `cut_open_hi_hat`, `take_voice`, `release_note` for each screen in the sound program.
- Results written back before an early return: 9 → 0.
- Mixed partial writes: 28 → 23 lines, in 16 → 12 functions.

### Round 10: mixed partial writes

- Mixed partial writes: 23 → 0 lines, in 12 → 0 functions.
- A partial write whose kept part something reads later changes one value in place: `random_number`'s state and its result, the turntable's leftover with the flags in its low byte, the riders' gestures `race_car_draw` puts in R12's low byte, the memory test's results in the low byte of its ROM check, `road_surface_halfway_lines`' stripe count with the last frame's segment in its low half, the sound program's register pairs (a count in B, a register in C).
- Not where the code reads memory through one of them: a pointer moved within its page is a pointer of its own (`IN_PAGE`, the input test's ports).
- Where the part written or the rest is zero, each of the original's steps is a line of its own (the A/D converter's bits shifted in one at a time, `read_switches_and_analog`; the EEPROM's, `eeprom_read_word`; a pair of x turned round, then its low half written, `road_row_pair_draw`).
- A call passes only the parts of a register its callee reads: `multiply_bytes` clears the low byte first, so its callers put the level in the high byte alone (`level_product = (uint32_t)note_level << 8`).
- Partial writes: 150 → 148. R12 and R14's uses: 717 → 720 (the riders' gestures, in R12 as the original keeps them).

### Round 11: memory reached by address outside the memory routines

- An index the code counts reads its table by name: `car_numbers[players_left - 1u]` (and the sound program's channel controls, by the channel's offset).
- An array of a structure read from so many elements before its start as one term of the index counts in counts from more than 0: `page_table[(page_set - 3u) * 5u + (near_scroll >> 9)]` (the road's page table, in `symbols.txt` the 15 words it is: five for each of page sets 3 to 5).
- A table read from its middle by a signed number starts at its real start: `steer_frames_by_steering[64 + steering]` (129 bytes from 00927C, a table's count in `symbols.txt` as a variable's: `table NAME[COUNT]`). Assets cut there too: assets taken out before it are cut another way, and the game stops when it loads them (`the assets have no table steer_frames_by_steering`; `python extract_assets.py --only program_data --force`).
- The program's data in `assets/data` take the file of the C that reads them; the loaders' lists (`src/table.c`, `src/sound/tables.c`) are left out: they name every table once, and had put 24 of them in a `table.txt` of their own.
- Memory reached by address: 25 → 21, the memory routines' alone. Faithful: 759 → 762 functions and 26,879 → 26,883 lines.

### After round 11: small things

- 44 `unk_` variables in the screens' blocks and the tables `rom_000001` and `rom_000002` are no longer declared or loaded.
- A function that returns a value and ends in a switch whose every case returns says nothing goes on past it (`unreachable()`), so no compiler warns.
- A place so many bytes from a pointer in its 64 KB page, added in 16 bits as the original does, is `PAGE_ADD` (the ring of the road's segments: partial writes 148 → 140).

### Round 12: R12 and R14 as globals only where they have to be

- What a function leaves in them is live where it ends as far as its callers read it, and where a boundary function ends (an object's handler, an interrupt, a task: the code that runs next reads what it leaves).
- A part of the global a function only takes through stays as it was.
- In functions that neither call through a memory slot, nor wait for an interrupt, nor only take a value through to the next handler, nor call one of those, they are registers like the rest: parameters and results named in `symbols.txt` (61 `param` lines: `last_piece`, `last_size_step`, `select_place`, `stripe`, `eeprom_port`...), and locals (`first_segment`, `handling`, `next_segment`).
- R12 and R14's uses: 720 → 347, in 104 → 74 functions.
- Partial writes: 140 → 132. Clean: 592 → 601 functions.

### Board's memory model counted

- `python tools/noise_report.py` counts structures reached by casting an address of the work RAM, variables at fixed addresses, addresses of work RAM, code and tables used as values, places worked out within a page, and memory moved, filled or searched through its address, which nothing counted before (106: `move_halfwords`, `move_string`, `set_bytes`...), with how much of the game's C touches none of it.
- No name made up of an address or an offset is left: 17 functions' comments gave fields by their offset (`the car object's unk_10`, its `timer`), `struct object` declared 64 such fields no code reads (now padding), and one place of screen 2's block went by a made-up name the meter did not see (`made_up_names` 86 → 0).

## Phase 2: the state in the host's memory

### Game state as one structure

- Introduced `struct game` in `src/ram.h`, laying out work RAM as the original had it.
- Named blocks: `object_area_1`, `screen_1`, `races`, `race_copies`, `object_area_2`, `screen_2`, `isdn_races`, `stacks`.
- Variables sit at their original offsets; `checkpoint_lamp[8]` and its byte names share a union.
- Code accesses the state through `game` (e.g. `game->game_frame_count++`).
- The runtime (`runtime/src/game.c`) keeps one world; the board reads the same bytes.
- Each frame's state compares byte for byte with the original.
- Array counts are in `symbols.txt` (e.g. `course_records[60]`).
- Each screen's block is 0x6000 bytes.
- 139 fixed-address variables (`ram_variables`) reduced to 0.

### State blocks accessed by name

- Fields of a screen's block, a race record, or a race copy are accessed by name (e.g. `game->screen_1.unpack_state`, `game->races[0].car_number`, `game->race_copies[player].model`).
- Race copies: eight, one per player, linked for multi-cabinet play via `link_receive_records`.
- 9,034 structures reached by casting an address (`ram_structures`) reduced to 8,920.
- 296 work-RAM addresses used as values reduced to 182.

### Pointers into the state (part one)

- Shared program pointers are now C pointers (`struct object *current_object`, `struct car *player_car`, `struct screen *screen`).
- Set from state blocks by name (`screen = &game->screen_1`, `player_car = &screen->car`).
- The runtime keeps a copy for each task.
- Structures inside a screen's block or object area are members (e.g. `views`, `car`, `road_segments`, `projected_segments`, `depth_layers`, `spare_object`, `object_lists`, `objects`).
- `address_of(screen)` gives an address; `pointer_to(address)` gives a pointer.
- `ram_outside` keeps addresses for memory outside the work RAM (sound board RAM, ROM texts).
- 8,920 structures reached by casting an address reduced to 2,121.
- 145 functions out of the memory model, then 235.

### Pointers into the state (part two)

- Function locals, parameters, and return values are C pointers where they point at the start of a structure (e.g. `struct object *object = NULL; ... object->flags`, `struct object *start_object(void)`).
- Callers holding an address pass `pointer_to(address)`.
- NULL checks replace comparisons with 0 (`object != NULL`).
- 2,121 structures reached by casting an address reduced to 1,173.
- Conversions: 413, then 706 (where new pointers meet remaining addresses: fields that keep one, page links, parameters of functions whose code reaches no field through them).

### Pointers into program ROM records

- ROM records are read in place via `const struct sprite_animation *sprite_animation`.
- `rom_pointer(address)` gives a pointer for a held address; `address_of` finds the address back.
- 1,283 table addresses (`table_addresses`) reduced to 1,163.
- Conversions: 706, then 822 (counting `rom_pointer` with them), most for fields or tables that keep a ROM address.

### Walking pointers over records

- A variable that walks its record (reads a field, moves to the next) is a pointer to the record it is in (e.g. `size_step->height` instead of `SPRITE_SIZE_STEP(size_step - 0x4u)->height`).
- Steps within a record advance naturally; moving to another record advances by records (`sprite_place++`, `race--`).
- 1,173 structures reached by casting an address reduced to 935.
- 1,163 tables reached through an address reduced to 779.
- Conversions: 822, then 900 (one where such a pointer gets its value in place of a cast at each field).
- 326 lines of C removed.

### Pointers to arrays of plain values

- Made from the table, variable, or field they start at (e.g. `stage_end_sound_cues`, `&game->memory_test_results[0]`, `&current_object->road_tiles_change.source_pages[0]`).
- A walking pointer can be read as the address of the field it points past (e.g. `address_of(&road_row_record->hit_box_along)`).
- 935 structures reached by casting an address reduced to 804.
- 779 tables reached through an address reduced to 566.
- Conversions: 900, then 1,060 (most for a pointer made from the address a field keeps, or given back to it).

### Access width census

- Measured with `python tools/width_census.py` from `s32ref --access-widths` over the 16 scenarios.
- The reference follows work RAM as a big-endian processor; the C keeps the V70's places and widths.
- Of 2,209 million reads, 257 places and widths read another value, in 128 functions (e.g. `flags` written a byte at a time and read with the next byte, palette colours written by halfwords and read by words).
- Program data read at more than one width: 4,867 places, in 10 functions (crash physics records, palette fade lists).
- 22 work-RAM accesses and 2,290 data accesses at an address out of line with their width, in 10 and 27 functions (unpacker's halfwords at odd addresses, road objects' records, course records).
- Excluded: stacks, memory test, copies (`WIDTH_ROUTINES` in `tools/game_profile.py`), and ROM sums.

### Board memory layout

- Each side keeps values in the host's order (`runtime/include/s32/machine.h`).
- Work RAM and shared sound RAM keep each value at the width programs reach it.
- Video RAM and sprite RAM keep 16-bit words (as MAME does); byte at an even address is the word's low one (`S32_BYTE_LANE`: 0 on little-endian, 1 on big-endian).
- A 32-bit access is the two words in order.
- Video reads them via `video_word`, `video_byte`; state hash takes words as the V70 holds them; game bytes go through `board_byte` (`BOARD8`, and byte views `UNPACKED_BYTES`).
- On a little-endian processor the result is byte-for-byte the V70's order; the 16 scenarios are identical in state, picture, and sound.
- Remaining big-endian issues: video's 32-bit-at-a-time reads, work RAM hash, and sound board RAM saved by the window port.

## Phase 2: other processors

### Wide access decomposition

- The decompiler now accesses each element of a multi-element access separately, matching the original hardware's byte-level behaviour regardless of processor endianness. This is done by `element_run` in `decompiler/cprint.py`, which `covering()` and `tiling()` use.
- Stores write each element's part individually (`SPRITE_WORDS(sprite_entry)[0] = (uint16_t)layer_head; SPRITE_WORDS(sprite_entry)[1] = (uint16_t)(layer_head >> 16u);`, and the other half 0 where the value is one halfword: `[0] = (uint16_t)(older_group + 0x300u); [1] = 0u;`), constants assign each element (`game->memory_test_results[4] = 1u;` four times), reads combine elements with shifts (`game->video_registers[8 + layer * 2u] | (uint32_t)game->video_registers[9 + layer * 2u] << 16u`, `course_place[0] | (uint32_t)course_place[1] << 8u`), and copies go element for element (`race_order = entrants[0]`...).
- 32-bit accesses to video memory are split into two 16-bit words, low first, matching how the chip reads them (`TEXT_LAYER_FONT_WORDS`, `TILE_PIXEL_WORDS`, `BITMAP_LAYER_WORDS`, `LINE_SELECTS`, `NBG0_SCROLL_X`...). At 31FF10 a layer's 16.16 scroll is the fraction's word, which the chip does not read. A 32-bit value goes as its two words (`NBG0_SCROLL_X[running_layer * 2u] = game->video_registers[8 + running_layer * 2u];` and the next).
- `wide_access` dropped from 204 to 38. Clean functions rose from 602 to 624 (81.9%). Line coverage rose from 97.7% to 98.3%.
- Uses of R12 rose from 347 to 349 (two stores of r12 into a sprite entry are now its two halves).
- Memory model casts increased where each element repeats the one its access goes through (`SCREEN(entry_place - 0x300u)->accepted_players[0]` to `[3]`, `INPUT_TEST_BYTES(item)[0] | ... INPUT_TEST_BYTES(item)[1] << 8u`): `ram_structures` 804 -> 813, `table_addresses` 566 -> 586, `page_links` 96 -> 97.
- The 16 scenarios remained identical in state, picture and sound.

### Big-endian build and host-order data

- `cmake/powerpc-linux-gnu.cmake` builds the headless game for 32-bit PowerPC Linux, run under `qemu-ppc`, with no warning.
- The loader places each value in the host's order at the width the asset gives it (`host_order` in `runtime/src/assets.c`). A 24-bit value and the byte after it are one 32-bit word, as the C reads `dj_messages` and `radio_songs`. The bus takes data bytes as the chips hold them (`data_byte_at`). String moves between host-order memories copy bytes as-is (`move_element` in `runtime/src/game.c`).
- On the PC the result is byte for byte identical. The 16 scenarios are identical.
- `ORUNNERS_DUMP_UNITS` and `width_census.py report` were used to compare the original's reads with the loader layout.
- 33 tables were read in parts of values their assets lay out (145,969 reads, in 44 functions). Three are now typed: `sprite_list_switch_records` (`struct sprite_list_switch`, by their fields), `background_packed_tile_pages` (bytes, which the unpacker reads), `boot_interrupt_control_bytes`.
- The extractor follows typed pointers (`pointed_segments` in `tools/core/formats/typed.py`): tables of addresses, arrays, and record fields are laid out as their target structure and their own pointers are followed recursively. `table NAME u32 STRUCT`, `elements NAME u32 STRUCT`, `field STRUCT OFFSET NAME u32 STRUCT`.
- A record takes its size (the fields that fit, where the piece ends first), an array of values and a record whose array goes on past it up to what comes next, a table of addresses ends where the first record it points at in its own piece starts. `car_handlings`' records by their fields, `steering` to `slide_factor`.
- An array of addresses past a record is followed up to its first mark (`sprite_animation`'s `frames`, each a `sprite_frame`, then 0, -1 or -2). A record followed by records of another structure says so (`field STRUCT OFFSET NAME STRUCT2[]`): a `palette_block_list`'s length, then its `palette_block_entry`s; a `palette_fade_list`'s, then its `palette_fade_entry`s, whose `from` and `to` are colours; a `road_palette_record`'s road fades, then the fades it starts. Records the formats that walk their own pieces read (`palette_cycle_record`, `sunset_fade_record`) have their pointers followed too.
- The assets build the ROM back byte for byte.
- Remaining data read across its values: 4,528 reads in 17 tables (crash physics, torque curves, roadside surfaces, a few palettes and texts).
- On PowerPC, `coin_start` runs 608 frames with sound samples identical. Picture matches up to frame 139, where work RAM diverges (mixer fade, some sprite and tilemap words written at one width and read at another).

### Per-value width fixes for big-endian

- `tools/state_diff.py` compares state on PowerPC vs PC over headless `--dump-frame` dumps. Each place `symbols.txt` names is compared at its width; unnamed bytes are compared as 32-bit words in either order.
- Fixed wide stores over unnamed bytes: `game_step` byte after (`game_mode_spare`), `brake` byte after (`controls_spare`), traffic and road crosser offset signs (`x_offset_sign`, `y_offset_sign`), drum time-out byte after (`drum_timeout_spare`). Brake lights are now a halfword.
- Fixed unions aliased differently on big-endian: `sprite_place`'s `size` and `place`, `coin_meter`'s `frames`, `screen_lamps`' `checkpoint_all` and `leader_all`, `road_segment`'s `width_code_and_event`, `tilemap_pages`' `pages`, `sprite_text_record`'s `place`, sound program's `position` and `playlist`. `colour_offset_select` (mixer register 3E) is now split by byte.
- Fixed views at wrong width: `mixer_register_copies` (halfwords), `scroll_targets[16]` (halfwords), `page_select`, sprite place blank words, palette list `length` and `length_high` (`upload_palette_list` reads both).
- Fixed program data read at wrong width: tile page lists (`background_tile_page_lists`), background setups (`background_setup`'s `tile_pages`, car select's, `car_presentation_backgrounds`, `name_entry_backgrounds`, `route_map_backgrounds`, `entry_countdown_backgrounds`), `lcd_text_characters`, transmission and car presentation palette lists, `stage_road_palette_record`, crash table after each crash physics record, and arrays reached by pointer (`u32 STRUCT[]`).
- Census: data read across values dropped from 4,528 reads in 17 tables to 1,169 in 7.
- Sound program emitter now splits stores over named fields (`SEQUENCE_PLAYER(player)->position_low = (uint8_t)position;` and the high byte). Z80 bus takes sound data as its chip holds it (`assets_sound_byte`, `s32_board.sound_byte_at`). Sound hash takes each sample low byte first.
- `wide_access` dropped from 38 to 8. Clean functions rose from 624 to 642 (84.3%).
- Memory model casts: `ram_structures` 813 -> 832, `table_addresses` 586 -> 595, `pointer_conversions` 1,060 -> 1,062, `page_links` 97 -> 102. Casts go through `TILEMAP_PAGES(...)->upper_pages` and `->lower_pages`, `PAGE_SELECT`, `SPRITE_PLACE`, `COIN_METER`. The code reads the course's entries a byte at a time (`COURSE_BYTES`, 6) and names the background tables it gave as numbers (4). In `road_row_draw`, the split stores made the decompiler copy the loop's step into the branch that skips an item rather than the end into the loop.
- On PowerPC, `coin_start` runs 2,401 frames. Sound is identical throughout. Picture matches up to frame 2,058 (previously 139 and 608). From frame 2,059, two clip entries and screen 2's tyre noise differ (written from data the work RAM does not keep).
- On the PC the 16 scenarios remain identical.

### Data typed and read at the correct width for `coin_start`

- `coin_start` is now identical on PowerPC across all 2,401 frames, picture and sound, with no change to the program's data.
- The census of data reads changed: 1,169 reads in 7 tables went to 0; bytes read wider went from 4,223 in 10 tables to 4,190 in 8.
- Frame 2,059's clip entries: draw modes 1 and 6 took the address of a ready sprite list entry from the object's fields 38–3B, which `crest_clip_update` writes as one word (`clip_entry`) but the C read as two halfwords (`animation | palette << 16`). On a big-endian processor the halves are in the other order. Each is now its own function with its own field (`current_object->draw_object_command.entry`).
- Hit boxes of road rows, flashing scenery, and the start gate are now typed as `hit_box u16[4]` (812 records). Previously two 32-bit words; the test that starts the object is now `(hit_box[0] | hit_box[1]) == 0u`.
- End-of-traffic-list data, endings' lists, and actors' scripts are now halfwords (`ending_actors`, `goal_actor_scripts`) instead of 32-bit words.
- `scene_palettes` entries are now `palette_block` (place, length, and colours laid out as their own piece).
- Test mode instructions and two settings' values are now texts (`test_mode_instructions_text`, `game_assignments_value_texts`).
- The extractor's pointer walk previously walked past list ends, taking a block's place and count for an address (`0x00012040`) and laying colours over other tables (`music_fade_addresses`' second entry, `demo_sounds`, the endings' lists, 92 bytes of `road_row_size_shift_lists`). It also left 22 palette lists and 185 runs of colours as bytes of a fade list. This is now fixed.
- The loader's layout compared value by value (`ORUNNERS_DUMP_UNITS`) changes nowhere else. The assets build the ROM back byte for byte.
- Cars' hit boxes are members of `struct screen` (`car_hit_boxes`, `player_car_hit_box`), compared by `state_diff.py` by their fields. At `coin_start`'s last frame the state on PowerPC matches the PC's, except the backup checksum at 701F00 (the next entry).
- On the PC the 16 scenarios are identical. `casts` 3,027 → 3,023.

### Big-endian width mismatches found by the first six scenarios

- Six scenarios (`coin_start`, `game_over`, `test_mode`, `two_players`, `name_entry`, `sound_test`: 127,066 of the 16's 563,396 frames) run 98.6% of the addresses the 16 run, the V70's, and the Z80's (their `executed.txt`). They take 20 minutes under qemu at 23 ms a frame (`coin_start` 68 seconds), picture and sound hashed every frame.
- Course fork: 32-bit addresses read from the course's stream are now assembled as bytes (`course_fork` `branch_courses`).
- Checkpoint board car images: a word (animation and palette) that the row's drawing read as two halfwords is now split as `(uint16_t)car_sprite[0]`, `car_sprite[0] >> 16u`.
- Road page table: words that `road_tiles_change_update` writes a byte at a time are now bytes, four assembled where `road_surface_update` takes a page word.
- Test mode texts and input test items: halfwords in a stream the C read a byte at a time. A new column type `b16` lays out a 16-bit value as its two bytes.
- Turntable scenery: last items of the groups' piece are now their own piece (`turntable_scenery_items`).
- Route map signals: a word whose low half had a second 16-bit name that the C cleared bits through. On a big-endian processor a union's narrower member is the other half. Now one name, the whole word (`screen->route_map_signals &= 0xFFFFFFF3u`).
- Master time difficulty: two bytes and a word in the race record, six bytes by another name over it. Now six bytes (`race->master_time_difficulty[5]`), found by reading values the scenarios leave as 0.
- Script `poke`: a byte poked into the high half of `time_left` on a big-endian processor lands in the other byte. A script's `poke` may now name the halfword its byte is one of (`poke 20FB6B 0A 20FB6A`).
- Census: texts' cells with bytes read wider went from 4,190 in 8 tables to 4,421 in 30 (the C reads each as its bytes). `casts` 3,023 → 3,038.
- With these fixes the six scenarios are identical on PowerPC, picture and sound, all frames. On the PC the 16 scenarios are identical, and the assets build the ROM back.

### All 16 scenarios identical on PowerPC

- The other ten scenarios (`attract`, `race_left`, `race_right`, `race_to_goal` and the six `route_*`: 436,330 frames, running the 1.4% of addresses the six do not) needed no further changes.
- All 16 scenarios are identical on PowerPC, picture and sound, all 563,396 frames. 25 minutes under qemu (`python tools/big_endian_scenarios.py`).
- `python tools/select_scenarios.py --big-endian` keeps that state as verified, so that a change runs again on PowerPC only the scenarios it can reach.

### Alignment-safe accesses

- A build with `-fsanitize=alignment` (`-DORUNNERS_ALIGNMENT_CHECK=ON`, GCC or Clang) runs the 16 scenarios with no report, picture and sound identical.
- The census finds 2,290 out-of-line accesses to the program's data in 27 functions, and 22 to the work RAM in 10. The C already read all but five places a byte at a time or as members of packed structures.
- Two lists of halfwords at an odd address in the middle of `road_object_streams`' piece: the first of `flashing_scenery_palettes` (021041) and the second of `aurora_animations` (02C481). The code reads them there whole. Marked `elements ... unaligned` in `symbols.txt`, read through a type of alignment 1 (`const unaligned_int16 *palettes`, `game/support.h`).
- Output test bits: `test1` and `not1` test and flip bits in the 32 bits from an output's byte (20E092 to 20E095). Now four bytes (`port_output_bits`), read and written in their order as the V70 does. The C took a word at an address out of line, which on a big-endian processor also tested and flipped a bit of another byte (`test_mode_output_test_toggle` too, which no scenario runs).
- `ram_structures` 832 → 835 and `casts` 3,038 → 3,048.

### Byte-order-safe state tracking

- A build with `-DORUNNERS_BYTE_ORDER_CHECK=ON` (GCC, `runtime/include/s32/byte_order.h`) tracks, for each byte of work RAM and sound board RAM, the place in the V70's memory of the byte it holds.
- Tracking hooks every read and write of the decompiled C (not ThreadSanitizer's library; AddressSanitizer's checks a place once in a block), plus the bus, string moves, and block moves.
- `S32_BYTE_ORDER_WATCH=ADDRESS` reports how each write over a byte placed it and from where.
- Found: the bookkeeping in sound board RAM (701F00–701FF9), which `bookkeeping_checksum` sums and `bookkeeping_copy` and the link move by halfwords, kept course records as bytes and times as words. On a big-endian processor the checksum came out wrong from frame 0 in every scenario.
- Found: a demo race's `racer_copy->segment` read two bytes of the course records the link setup left in the race copies the other way round (`attract`, from frame 1657).
- Fix: bookkeeping is now halfwords. A course record's model and first letter are the halves of one (`model_and_initial`, `name_rest`), a time is two of them, low one first (`BOOKKEEPING_TOTAL_TIME_HIGH`, `bookkeeping_count32`'s `value[2]`). Reads of the board's names are put together from them (`BOOKKEEPING_TOTAL_TIME | (uint32_t)BOOKKEEPING_TOTAL_TIME_HIGH << 16u`). The credits' `AS32` clears four halfwords by name (`wide_access` 8 → 6).
- The window port saves the EEPROM's words and the bookkeeping's halfwords low byte first, so that `orunners.eeprom` and `orunners.bookkeeping` are the same on a processor of either order.
- The memory test keeps work RAM and sound board RAM in sprite RAM while testing, a halfword at a time through the bus. Put back, every byte is where it was. While the copy is there the check hashes it as the V70's bytes (`s32_order_words`).
- On the PC the 16 scenarios are identical, the assets build the ROM back. `casts` 3,048 → 3,085 and `pointer_conversions` 1,062 → 1,067.
- Not reached by the scenarios: on the link, `link_copy_records_in` copies the other machines' race records a byte at a time, which a big-endian machine would read the other way round in their halfwords and words (the races between machines, the last entry).

## Phase 2: out of the board's memory model

### Big-endian support and PowerPC verification

- The state on PowerPC was verified across all 16 scenarios and all their frames.
- Fixed `two_players` sound board RAM at frame 636: `write_bookkeeping_credits` packs credits and coin units into one halfword; a read narrower than the preceding write now means a value assembled from parts.
- Fixed `test_mode` at frame 5102: a bus write over sprite RAM was incorrectly taken for the copy; `s32_order_bus_write` now takes the lanes it writes off the copy.
- Fixed `attract` frames 1657–1658: the link setup leaves course records in the race records; `network_check_result` moves the ten of them in by halfwords at +30. Record 4's model and first letter are the race's car chosen and model. The first letter on the PC, as on the V70, the record's model on a big-endian processor (FF, past `car_hit_box_sizes`: a box of nothing). The car chosen and its model are the halves of one halfword now (`car_choice_and_model`, read and written by its halves).
- On the PC and on PowerPC the 16 scenarios identical, state, picture and sound. The static analysis finds all 16,103 addresses. `casts` 3,085 → 3,094, `ram_structures` 835 → 836.

### Portability to big-endian processors (decided 05-11-2026)

- The C counts on a little-endian processor that takes any address, as the V70 does (`runtime/include/game/support.h` says so, and the build turns strict aliasing off).
- The board reads its memories in the V70's order, a byte at a time (the bus's `load16`, the video's `video_word` and `sprite_word`), where the game's C writes them in the host's (`BOARD8`, `BOARD16`, `BOARD32`: 32 uses).
- The loader puts the program's data into its pieces in the V70's order (`put` in `runtime/src/assets.c`), which the C reads in place in the host's (`data_at`, `rom_pointer`: 145 and 228 uses).
- Several fields are read or written in one access (`AS16`, `AS32`: the 204 of `wide_access`), whose halves a big-endian processor takes the other way round.
- The structures are packed at the V70's offsets (`#pragma pack(1)`), and some of what the code reads is at an address that is not a multiple of its width.
- Steps: counted what leans on the host (`width_census.py`), made the board's memories one order on both sides, broke the accesses of several elements as the elements, stopped the program's data being read across a value the loader lays out, put each value at its own width wherever the 16 scenarios reach it on PowerPC, checked nothing read at an address out of line with its type's alignment, and hashed the state in the V70's order on any processor.
- A big-endian build runs the 16 scenarios under QEMU with the state (in the V70's order), the picture and the sound identical.
- The task stacks are the port's: `runtime/src/tasks.c` takes fibers on Windows and ucontext elsewhere, and a machine with no system switches them its own way (`host/tasks.h`).

### Game variables in the host's memory

- The 63 variables the code reaches only by name (the tasks', the inputs', the LCD's, the link's, the test mode's, the coins') are fields of `struct world` (`world->game_frame_count`; `memory.HOST` in `tools/game_profile.py`, the core's), which the runtime keeps apart from the work RAM.
- `struct game` keeps their places, where the generated `world_project` puts them at the end of every frame for the state's hash, and `world_unproject` takes them back.
- While code reaches memory by its address (the memory test of the work RAM in place, with the interrupts off; `crc16`; `unrolled_copy`; the string moves) the runtime opens a window (`world_ram_begin`, `world_ram_end`) in which the work RAM holds them, and a frame that ends inside it hashes them as that code left them.
- Such a variable has no `NAME_ADDRESS`, so that a use of its address does not compile.
- The census picked 93 (`struct game`'s members that no constant and no `address_of` reaches); runs that reported every write over their places outside the window left 30 in the work RAM: the settings the EEPROM is read into, the screens' VBLANK counts, the analog inputs, the coin sounds and the tile banks, which the code writes by their address, and the seats' bookkeeping bytes, read as the halfword the backup keeps (the sound board's RAM said so at frame 2091).
- On the PC and on PowerPC the 16 scenarios identical, state, picture and sound. The static analysis finds all 16,103 addresses. `functions` 762 → 765.

### Game state as typed structures and pointers

- The EEPROM's settings page is `struct eeprom_contents` (magic, signature, settings, backup_settings) and `struct settings` (checksum, eeprom_write_count, flip_screen, ..., isdn_mode, time_difficulty, volume_ranges), reached by path (`game->eeprom.settings.isdn_mode`).
- The mixer register sets are `struct mixer_register_set` members of the screen (`screen->mixer_values.registers[(int32_t)first_layer]`).
- The race progress is `struct race_progress` as the screen's member `progress` (`memset(&screen->progress, 0, sizeof screen->progress)`), and the race state is `struct race_state` as the race's member `state` (`race->state.world_x`, `RACE(screen->race)->state.ready`).
- The coin meters are a typed block (`coin_meter->pulses_owed`).
- The core types a local from its definitions, a parameter the callee only passes on to a typed parameter when its callers agree, and a walked parameter whose every access after the move falls on a field (`memory.TYPED_POINTERS`). A copy from a named source is a `memcpy` or a structure's assignment where the two places are proven not to overlap, and a fill of one exact thing a `memset` (`memory.TYPED_MOVES`).
- `ram_structures` 836 → 825, `ram_addresses` 154 → 89, `table_addresses` 595 → 576, `ram_blocks` 106 → 93. `wide_access` 6 → 8, `pointer_conversions` 1067 → 1103, `casts` 3094 → 3096.
- On the PC and on PowerPC the 16 scenarios identical, state, picture and sound. The static analysis finds all 16,103 addresses.

### No code addresses and almost no program data addresses

- A function is kept as its number (`enum game_function`: `object->handler = FUNCTION_goal_update`, `call_function`), the interrupts' table too (`vector_table`).
- The tables and records of the program's data are read by name and by pointers of their kinds (`car_handling->steering[wheel >> 3]`, `entry->next` along a course).
- The loader (`runtime/src/assets.c`) makes their links pointers, and a function's address its number.
- The links the state holds are pointers in its host part (`host_of(object)->traffic.record`), which the generated `world_project` writes back as the addresses the original holds, for each frame's comparison.
- A copy out of the program's data takes its values from the table (`copy_table`, `game->eeprom = default_settings`).
- The sizes of the records of several kinds, the links that are numbers at other times, and where each link leads come from `symbols.txt`, and what does not fit them stops the decompiler.
- `code_addresses` 206 → 0, `table_addresses` 576 → 42 (40 of them the board's), `pointer_conversions` 1,103 → 770, `ram_structures` 825 → 710, `casts` 3,096 → 3,069, `context_registers` 349 → 336. `functions` 765 → 805.
- On the PC, with AddressSanitizer and on PowerPC, the 16 scenarios identical, state, picture and sound. The static analysis finds all 16,103 addresses.

### Host structures, device names, and sound with nothing emulated

- The places of the video's memories, the mixers and the link board as arrays and device places, the sound program's state and data as structures and links, the road's ring, the lists, the cars' riders and sprays, the texts and the lamps as arrays of their records, and the notes as events for a sampler.
- `ram_structures` 710 → 26, `pointer_conversions` 770 → 174, `page_links` 102 → 10, `ram_blocks` 88 → 17, `table_addresses` 42 → 2, `mem_access` 21 → 0, `context_registers` 336 → 180, `partial_writes` 130 → 67. `functions` 805 → 835.
- A scenario more, `settings_saved` (the settings saved, read again by a second run and reset).
- On the PC, with AddressSanitizer, with the alignment check and on PowerPC, the 17 scenarios identical, state, picture and sound. The static analysis finds all 16,206 addresses.

## Open when the journal was closed

The first of these is done since: no function of the game or of the sound program reaches the board's memory model
any more. The second is still open.

### The game's state out of the board's memory model (decided 28-10-2026)

- Game state lives in the board's work RAM: 128 KB at `200000`.
- State is laid out as `struct game` with variables like `game->game_frame_count`.
- Structures are reached by casting an address: `OBJECT`, `SCREEN`, `CAR`, `RACE` — 9,034 uses.
- Pointers are 32-bit addresses: `current_object`, `player_car`, `screen`; a screen's block at `208000` or `218000`.
- Links are an address's low halfword in its 64 KB page (`LINKED`: the objects' and depth lists).
- `python tools/noise_report.py` counts all of these.
- An object's handler and the program's data are no longer addresses in the C.
- In readable C, address-based access is noise; ports never go back to the board.
- Work RAM that moves: video RAM, sprite RAM, palettes, mixers, link board memory, sound board RAM — these are how the game talks to the board, replaced by the ports' video and sound separately.
- The game's state moves into the host's memory with real pointers and plain C variables, subsystem by subsystem.
- Until then the decompiler writes the C from the original's code and each frame's work RAM is compared against the original on MAME's V70 (`s32_state_hash`).
- Future goals: fields added to game structures, more than one world in a process (quick match server and client, replays), sizes that grow, other processors with no addresses to translate, a debugger that shows objects by their fields.
- Program data links are already pointers, except tile page lists: a page number in the top byte and its packed data's 24-bit address below.
- Saved data keeps its format with a reader of its own so old saves still open:
  - EEPROM: 64 words (settings and backup) — `orunners.eeprom`.
  - Bookkeeping and ten course records in sound board RAM from `701F00` (backup RAM, with checksum and copy) — `orunners.bookkeeping`.
  - Each value low byte first as the V70 holds it.
- Game behaviour stays the original's: engine's fixed limits (124 objects a screen, road's ring of 128 segments, 416 depth layers, sprite lists that fill up) are another change.

### Races between machines in the ports (decided 29-10-2026)

- The game links up to four cabinets of two seats each: eight players (`player_count` twice `machine_count`).
- Communication happens through the communication board at `800000`.
- One cabinet is the master (test mode's NETWORK ASSIGNMENTS: PRIVILEGE MODE, CABINET ID).
- `network_check` tests the board at boot.
- `link_take_master_settings` hands the master's settings and course records to the others.
- Every frame each machine sends its players' race records and takes the others' (`link_send_records`, `link_receive_records`); each screen draws the other cars from this.
- There is also an ISDN mode between two places (`isdn_count_players`: players on this side and the other).
- A cabinet alone runs STAND-ALONE.
- The runtime has the board as MAME has it with no other cabinet on the line (link stays offline); no scenario links two machines and none runs the ISDN mode.
- A port links machines with a board of its own in place of the communication board: each running game a cabinet, the board's memory carried over the network.
- First scenarios that link two machines, checked against the original, so the link's code is verified like the rest.
- More than one cabinet in one process needs the game's state out of the board's memory model (previous entry).

## What was left, and why, when the journal was closed

Counts come from `python tools/noise_report.py` (its line names in brackets), or from the C for the ones it does not count. Each entry does exactly what the original does.

- R12 and R14 named after the register (`context_registers`): 180 uses. Scratch registers whose last value the next handler reads: `race_cars_start` builds the car's address from R12's high half, which the handler before it left (the screen's page), and the road rows' and scenery's drawing keep the last size step's height in R14, skipping the reload when the step is the same. The C keeps them as globals, a copy per task, only where they have to be (74, 104 before the twelfth round): the boundary functions (an object's handler, an interrupt, a task), the two that call through a memory slot (`run_objects`, `test_mode_frame`), `wait_for_frame` (the vertical blank's interrupt writes R12), the ones a value only passes through to the next handler, and their callers. Elsewhere they are registers like the rest: named parameters and results (`race_car_put_sprite(..., &last_piece, ..., &last_size_step)`, `eeprom_read_word(command, eeprom_port, ...)`), and locals. A value stays a local where nothing reads it after the function (the hit boxes' `first_segment`); a halfword a function writes keeps the page above it. 932 uses before the eighth round, 720 before the twelfth. R27 and R28 are locals: `player_car_project_road` would read them before setting them only if its projection pattern skipped every segment, and it starts with a 1 (`symbols.txt`'s `unread` lines).

- Memory reached through a computed address (`mem_access`): 0. The routines that work on memory by its address, whatever is there (the memory test, `unrolled_copy`, what boot writes where the board maps nothing), say which device or memory they reach. 149 before the second round, 48 before the seventh, 20 before the state left the board's addresses.

- Several fields read or written at once, `AS16`/`AS32` (`wide_access`): 8. The original moves them in one instruction. Where an access runs from one array element into the next, or over named fields or the board's names (the bookkeeping's halfwords), the C moves each separately (the entries under "Status"; 204, then 38 and 8 before). What is left moves bytes as they are, which comes out the same on a processor of either order: a projected segment's width code, road event and depth layer copied onto the next one's (4), the seats' bookkeeping bytes read as the halfword the backup keeps (2), and a byte of the EEPROM's page at an offset the callers pass, where no array is (`AT8(game->eeprom, setting_offset)`: the coins for a credit and the first chute's multiplier, 2).

- Jumps through a table with an index it does not have (`invalid_jump`): 0. The C's switch has the cases the table holds and no `default:` (191 before). `python tools/decompile.py --checks` (and `decompile_sound.py --checks`) writes the C for a build where an index the table does not hold stops the game with the address the original would have jumped to (`invalid_jump`, 192 places); the 16 scenarios are identical in that build. Three functions end in such a switch whose every case returns: the C says nothing goes on past it (`unreachable()`, C23's).

- Results written back before an early return (`copy_backs`): 0. A function hands back what it leaves in registers through pointers (`p_leftover`): kept in a local, written back as the function ends, once where the ways out meet at the end (`vector_angles`), straight through the pointer where it only passes it on, and before the call that hands it on (`*p_leftover = x; draw_object_at_scale(..., p_leftover, ...);`). None left: `road_surface_lines`' 9, at three returns out of the loops its control flags left, went with them in the ninth round (64 before the sixth round).

- Functions with `bool` control flags (`control_variables`): 0. Where the original's jumps join paths that no nesting of ifs and loops can, a flag would say which way to go instead of a goto (59 functions had them before the sixth round). None is left. The decompiler writes what C can say: a small block several jump to, written for each; a jump into a state's case right after storing its number, as the switch running again (`state = 3u; continue;`); a loop piece entered at two places, copied for the second way in; a large piece several states jump to, as a function of its own (`car_radio_talk`, `player_car_crash_step`, and the ninth round's `func` lines); a loop entered at more than two places, with a copy of the rest of the round those ways start (`palette_fade_step`); a test made again with nothing changed between, straight to its side (`race_car_draw`); a short way out several blocks lead to, written where each is (`road_surface_lines`); and code two nested loops both leave to, where a function of their own goes back to its caller (`second_task_frames`, an `exit` line).

- Partial writes of a variable, `(x & ~0xFFFFu) | ...` (`partial_writes`): 67. Each changes a part of a value and keeps the rest of the same value, as the original's byte and halfword instructions do (`colour_count`'s `inc.b`, `palette = (palette & ~0xFFu) | (uint8_t)(palette + 1u)`; a pointer moved within its 64 KB page), which the faithful measure takes as the original's. None puts a part of one value into another (`mixed_partial_writes`: 23 lines, in 12 functions, before the tenth round): where something reads the rest a write keeps, the write changes a part of the one value the register holds, and the C writes it on that one variable. Cases where the part written and the rest both carry something: two halves the code keeps in one register and turns round (the random numbers' state, `random_number`; a pair of x in `road_row_pair_draw`), bits shifted in one at a time (the A/D converter's, `read_switches_and_analog`; the EEPROM's, `eeprom_read_word`), a cell's attribute and character (`test_mode_bookkeeping_draw_histogram`), the Z80's register pair BC with a count in B and a register in C (`set_voice_modulation_screen_1` and `_2`), a result the code puts in the low byte of what a call left (the turntable's leftover and the item's flags, the memory test's results), the riders' gestures in R12 (`race_car_draw`), and the last frame's segment in the low half of `road_surface_halfway_lines`' stripe count. A call passes only the parts of a register its callee reads, so what a caller would put in a part the callee clears first goes (`multiply_bytes`' callers: `level_product = (uint32_t)note_level << 8`). A bit tested by a register's number reads only the bits the numbers that register can hold reach (`ranges.py`: the link board's self-test, the staff credits code's controls, the coin chutes' switches from their table in the ROM), so a byte read into the register before such a test keeps nothing of what was there. The V70 writes the low byte or halfword of a 32-bit register and keeps the rest; the C does the same where the rest is read later: a pair packed in one register (`draw_text_at`'s position, x in the low halfword and y in the high one), halfword sums on a register whose high half goes on into a product or a store, and a result the callers' variables take whole through a pointer. What every call passes and every way back hands back is followed bit by bit across functions; a function returns only what its callers read, and a register a function only hands back is worked out only where its caller reads it afterwards, so those need none (439 before). A pointer moved within its 64 KB page (the next entry of a list, a link the code reads: `chain_tail = LINKED(chain_tail, DEPTH_LIST(depth_list)->tail)`) says so with `LINKED`, as the objects' links do (77); a place so many bytes on from a pointer in its page, added in 16 bits as the original does, with `PAGE_ADD` (the ring of the road's segments, `PAGE_ADD(address_of(screen) + 0x2000u, player_car->segment_offset)`: 10); and one within its 256-byte page with `IN_PAGE` (the sound program's MIDI queue's next byte, a sequence player's field; the game's ports of an I/O chip).

- Data read through its ROM address (`rom_reads`): 0. The course's stream, the input test's list and the test mode's texts read as the bytes of their tables, a halfword or a word of them with `AS16`/`AS32`; a fork's table of the road objects' streams as its own elements (26 before).

- Tables read by their address (`rom_table_reads`): 0. Both programs read their tables by name: a pointer each that the loader sets (`src/table.c`'s `game_tables`, `src/sound/tables.c`'s `sound_tables`); 847 before.

- ROM addresses printed as numbers (`raw_rom_addresses`): 0. Every ROM address the code uses as a value has a name; the last four were `car_radio_update`'s switch going on at its own jump targets, which now runs the switch again or calls `car_radio_talk`.

- Fields named after their offset (`unk_fields`): 0. The objects' fields 09, 0A and 0B that the code starting an object sets alike for any family: `number` (its place in its start list, a choice flag's player), `car`, `car_colour` (5 before).

- A function the board puts its own in place of (`board_replaced`): 1. The memory test's sums of the ROM chips (`runtime/replaced.txt`): the game has no ROM chips to sum, so the board hands back the sums the program keeps for them (at 03FFF8 and 03FFFC), as good chips give.

- Work RAM addresses printed as numbers: 25 uses. The tasks' stacks and frames (`0x21F800u`, `0x21FF84u`), places in the screens' blocks (the sprite places `0x20C000u`, one past screen 2's LCD text `0x218F20u`, where `test_mode_start` leaves R12) and the coin meters after the first. The decompiler names a constant only when it is a variable's own address. The memory model's `ram_addresses` counts them.

- Names made up of an address or an offset (`unk_names`, `made_up_names`): 0. None in the code, none in a comment, none declared for nothing. 17 functions' comments gave fields by their offset, written before the fields had names (`the car object's unk_10`, its `timer`); `struct object`'s view of every object declared 64 fields named after their offset that no code reads, as the families' views name those bytes (86 before, now padding); and `test_mode_start` gave a place of screen 2's block by a name made up of its address (`unk_218F20_ADDRESS`), now its number.

- The game's state in the board's memory model (`ram_structures`, `ram_variables`, `ram_addresses`, `code_addresses`, `table_addresses`, `page_links`, `ram_blocks`, `pointer_conversions`): 26, 0, 19, 0, 2, 10, 17 and 174. The state is one structure, `struct game`, laid out as the board's work RAM (128 KB at 200000), at the places the original had it, so each frame's state compares byte for byte. The code reaches it through the host's structures, arrays and pointers, which `world_project` writes back as the addresses the original holds. What is left: a structure reached by casting an address (`ram_structures`), a link kept as an address's low halfword in its 64 KB page (`LINKED`), a pointer turned back into the address the original holds, most of them for a device's place or a register the next handler reads (`address_of`), and memory moved or filled through its address as the V60's string instructions do (the memory test keeps the work RAM in the sprite RAM while it tests it). 825, 0, 89, 0, 520, 102, 93 and 1,061 at the last saved count.

- The program's data reached through an address (the rest of `table_addresses` and some of `pointer_conversions`): 6 places. 4 `rom_pointer`: a sprite piece's place kept in R12, a palette list's colours, which may be a fade's own in its object, and 2 entries of the lists of tile pages, whose 24-bit address has a page number above it. Plus the 2 casts of the memory test's sum of the ROM chips, which the board puts its own function in place of (`board_replaced`). The V70's addresses of the tables are in `src/table.c` (where the loader finds each table) and `src/projection.c` (which writes the state's links back as the original holds them, for each frame's comparison), not in the game's code.

- Data without a name of its own: 186 pieces, 1 to 6 bytes. The `data_XXXXXX` sections of `assets/data/`: the alignment between the code and the tables (zeros), the V60's `nop`s at 000000-000005, and dead code bytes in two places (00E8D9, after `halt`s) that the code reaches by no way. Every table has a name, and every piece has a structure a format of its own.

- Board registers without a name: 6 uses. The interrupt controller's register 5 (`IRQ_D00005`, which MAME does not know either) and the bytes boot writes to E00000 and E80000-E80003, where the board maps nothing.

- Calls through a slot that holds a function's address: 11 wrappers. `src/table.c`: how `call_code()` runs a function from a code address it reads (`call_0006B0` runs `second_task`), named after that address.
