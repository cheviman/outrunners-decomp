/**
 *    Name:        board_support.h
 *    Description: what the sound program's C with the original's time uses: the RAM it shares and the ROM's data
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The program's state is the RAM it shares with the game (sound), its data the ROM's. When it
 *    runs is the schedule's (sound/schedule.h); what it plays, the sound layer's (sound/layer.h).
 */
#ifndef SOUND_BOARD_SUPPORT_H
#define SOUND_BOARD_SUPPORT_H

#include "s32/machine.h"
#include "sound/requests.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The sound program's state: the RAM it shares with the game, one structure (sound.h's struct sound) the C reaches through sound (sound->voices[n].note); its bytes are the game's board's (sound_data.c) */
struct sound;
extern struct sound *sound;

/* the sound program's data at a place of it, the ROM's, and a byte of it, a value's low byte first whatever
   the order the host keeps it in (sound_data.c) */
const uint8_t *s32_sound_data_at(uint32_t offset);
uint8_t s32_sound_byte(uint32_t offset);

/* A table of the sound program its C reads by name (the decompiler's registry, src/sound/tables.c): its
   name, its place in the data, and the pointer sound_data_attach sets to its data */
typedef struct
{
	const char *name;
	uint32_t address;
	const void **data;
} sound_table;

extern const sound_table sound_tables[];
extern const size_t sound_table_count;

/* Those of them that hold 16-bit links into the program's data (tables.c, game_profile.SOUND_LINK_TABLES), which
   sound_data_attach makes arrays of pointers of, as many as each one's count: sample_pitch_tables[semitone] */
extern const void **const sound_link_tables[];
extern const size_t sound_link_table_count;
extern const size_t sound_link_table_counts[];

/* Sets them all; the data (s32_board.sound_rom) has to be set */
void sound_data_attach(void);
/* ... and the pointer to the state, where the machine has the shared RAM now */
void sound_memory_find(void);

/* Where an address of the state or a place of the data is: the program's arrays and structures
   (sound.h) are laid over these bytes, so the state compares byte for byte with the reference */
#define sound_ram_at(address) ((void *)&s32_board.shared_ram[(address) & 0x1fff])
#define sound_data_at(address) ((const void *)s32_sound_data_at(address))

/* The data's own links are 16-bit addresses: below A000 a place of the data, A000-BFFF one in an 8 KB page of it (a
   song's record says which), E000-FFFF one of the state. The address a pointer stands for; the data at an address, in
   the page given; the 16 bits at a place of the data */
uint16_t s32_sound_data_address(const void *pointer);
const void *s32_sound_data_in(uint16_t address, uint8_t page);
uint16_t s32_sound_data_word(const void *place);

/* The pointers the C keeps where the original holds an address: a place of the RAM it shares (pointer_to), of the
   program's data, read in place (rom_pointer), none for 0; and the address a pointer stands for where the C still
   needs the number (address_of). The game's C has its own (game/support.h): these are the sound program's */
static inline void *pointer_to(uint32_t address)
{
	return (address & 0xffff) ? sound_ram_at(address) : NULL;
}

/* ... of a record one to a 256-byte page (the sequence players), for an address anywhere in its page: the record
   (the original may hold any place of the page there, where the code puts the low byte in before it reads) */
static inline void *record_in_page(uint32_t address)
{
	return pointer_to(address & 0xff00u);
}

/* ... and the place an address stands for, in the page given: the state, the program's data, none for 0 or where no
   data is (the projection's, for the links the C keeps that hold a place of the data: the sequence players') */
static inline const void *sound_place(uint16_t address, uint8_t page)
{
	if (address == 0 || (address >= 0xc000 && address < 0xe000))
		return NULL;
	if (address >= 0xe000)
		return sound_ram_at(address);
	return s32_sound_data_in(address, page);
}

/* ... the end of a page of the program's data, one past its last byte: where a pointer that runs on through the data
   goes into the next one (next_sequence_byte); none where the page has no data */
static inline const void *sound_page_end(uint8_t page)
{
	const uint8_t *last = s32_sound_data_in(0xbfff, page);
	return last != NULL ? last + 1 : NULL;
}

/* ... and the place a link the program's data holds at 'place' leads to, in the page given: the data's own links, read where they are, as the loader's tables of links give theirs
   (a song's sequence, a playlist's jump) */
static inline const void *sound_data_link(const void *place, uint8_t page)
{
	return sound_place(s32_sound_data_word(place), page);
}

static inline uint16_t address_of(const void *pointer)
{
	const uintptr_t offset = (uintptr_t)pointer - (uintptr_t)s32_board.shared_ram;
	if (pointer == NULL)
		return 0;
	if (offset <= S32_SHARED_RAM_SIZE)
		return (uint16_t)(0xe000u + offset);
	return s32_sound_data_address(pointer);
}

/* A number of 0-7F at random, for the engine's tremor (sound_schedule.c) */
uint8_t sound_random(void);

/* 'count' bytes of the state from 'place', all 'value' */
void fill_block(void *place, uint8_t value, size_t count);

/* 'count' bytes of the program's data at 'source' into the state, at 'place' */
void copy_from_data(void *place, const uint8_t *source, uint16_t count);

/* A byte of an array of 16-bit values of the state: byte 'offset' of it, each value's low byte first on any host, is
   'value', the other byte of its value kept */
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
