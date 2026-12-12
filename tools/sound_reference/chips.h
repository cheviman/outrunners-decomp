/**
 *    Name:        chips.h
 *    Description: the sound board's chips and the original program's time, between their files (sound_chips.c, sound_cpu.c)
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    These files take the place of the game's sound (runtime/src/sound_program.c and sound_layer.c) in the executable that
 *    is compared with the reference: sound/output.h is theirs too. With ORUNNERS_SOUND_RATE=fixed in the environment the
 *    program runs at the game's rates, not at the original's cycles: what the game's own sound has to be the same as
 */
#ifndef SOUND_REFERENCE_CHIPS_H
#define SOUND_REFERENCE_CHIPS_H

#include <stdbool.h>
#include <stdint.h>

/* The decompiled sound program on the board's time (sound_cpu.c) */
void sound_cpu_attach(bool at_fixed_rate);

/* The YM3438 timers due by 'time' run out (sound_cpu.c calls it where a block starts) */
void sound_chips_timers_due(uint64_t time);

/* The MultiPCM makes the samples due by now, before the board changes its banks */
void sound_chips_pcm_banks_changing(void);

#endif
