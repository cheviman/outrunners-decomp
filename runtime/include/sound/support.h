/**
 *    Name:        support.h
 *    Description: what the decompiled sound program uses besides its own C: its data and a few helpers
 *    Version:     0.2.0
 *    Created:     13-10-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The program's state is its own (sound.h's struct sound), its data what the port opens it with (sound/output.h). When
 *    it runs is the schedule's (sound/schedule.h); what it plays, the sound layer's (sound/layer.h).
 */
#ifndef SOUND_SUPPORT_H
#define SOUND_SUPPORT_H

#include "sound/requests.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* A table of the program's data its C reads by name (src/sound/tables.c): its name, the pointer sound_open sets to it,
   and how many links it holds, when it is one of links, which the C has as pointers: songs[number] (0: values) */
typedef struct
{
	const char *name;
	const void **data;
	size_t links;
} sound_table;

extern const sound_table sound_tables[];
extern const size_t sound_table_count;

/* Where the link the data holds at 'place' leads: a song's sequence, in the part of the data its record says ('part'),
   or a playlist's jump (0) */
const uint8_t *sound_data_link(const void *place, uint8_t part);

/* A number of 0-7F at random, for the engine's tremor (sound_schedule.c) */
uint8_t sound_random(void);

/* 'count' bytes of the program's data at 'source' into the state, at 'place' */
void copy_from_data(void *place, const uint8_t *source, uint16_t count);

/* Byte 'offset' of an array of 16-bit values, each value's low byte first, is 'value'; the other byte of its value is
   kept */
static inline void set_halfword_byte(uint16_t *values, uint16_t offset, uint8_t value)
{
	uint16_t *held = &values[offset >> 1];

	*held = offset & 1u ? (uint16_t)((*held & 0x00FFu) | (uint16_t)value << 8) : (uint16_t)((*held & 0xFF00u) | value);
}

/* where the C never goes: past a switch whose every case returns, on an index the original's table does not
   have, which it never gives (C23's unreachable()) */
#ifndef unreachable
#if defined(_MSC_VER)
#define unreachable() __assume(0)
#else
#define unreachable() __builtin_unreachable()
#endif
#endif

#endif
