/**
 *    Name:        support.h
 *    Description: what the decompiled sound program uses besides its own C: its memory and its data
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The program's state is the RAM it shares with the game (sound), its data the assets' (assets/sound/data). When it
 *    runs is the schedule's (sound/schedule.h); what it plays, the sound layer's (sound/layer.h).
 */
#ifndef SOUND_SUPPORT_H
#define SOUND_SUPPORT_H

#include "s32/machine.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The sound program's state: the RAM it shares with the V70, one structure (sound.h's struct sound, laid out as the
   board has it) the C reaches through sound (sound->voices[n].note); its bytes are the board's (sound_data.c) */
struct sound;
extern struct sound *sound;

/* the sound program's chip: its image, or its data from the game's assets (s32_sound_rom_at), and a byte of it as
   the chip holds it (sound_data.c) */
const uint8_t *s32_sound_rom_at(uint32_t offset);
uint8_t s32_sound_byte(uint32_t offset);

/* A table of the sound program its C reads by name (the decompiler's registry, src/sound/tables.c): its
   name, its offset in the chip, and the pointer sound_data_attach sets to its data */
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

/* Sets them all; the board's sound data (s32_board.sound_at) has to be set */
void sound_data_attach(void);

/* Where an address of the shared RAM or the program ROM is: the program's arrays and structures
   (sound.h) are laid over these bytes, so the state compares byte for byte with the reference */
#define sound_ram_at(address) ((void *)&s32_board.shared_ram[(address) & 0x1fff])
#define sound_rom_at(address) ((const void *)s32_sound_rom_at(address))

/* The program's data at an address of the Z80's map (the ROM's start, or its bank's window), and the address a
   pointer into it stands for (sound.c); the data at an address with the window's bank given; the 16 bits at a
   place of it as the chip holds them (the Z80's order, whatever order the assets keep a value's bytes in) */
uint16_t s32_sound_data_address(const void *pointer);
const void *s32_sound_data_in(uint16_t address, uint8_t bank);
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

/* ... and the place an address stands for with the bank of the window given: the RAM it shares, the program's data
   (A000-BFFF in that bank), none for 0, the PCM chip's registers or where no data is (the projection's, for the
   links the C keeps that hold a place of the data in a bank: the sequence players') */
static inline const void *sound_place(uint16_t address, uint8_t bank)
{
	if (address == 0 || (address >= 0xc000 && address < 0xe000))
		return NULL;
	if (address >= 0xe000)
		return sound_ram_at(address);
	return s32_sound_data_in(address, bank);
}

/* ... the end of the bank 'bank' of the program's data, one past its window's last byte (C000): where a pointer
   that runs on through the data leaves the bank, which the original's window ends at (next_sequence_byte); none
   where the bank has no data */
static inline const void *sound_page_end(uint8_t bank)
{
	const uint8_t *last = s32_sound_data_in(0xbfff, bank);
	return last != NULL ? last + 1 : NULL;
}

/* ... and the place a link the program's data holds at 'place' leads to (its 16 bits, the Z80's order), with the
   bank of the window given: the data's own links, read where they are, as the loader's tables of links give theirs
   (a song's sequence, a playlist's jump) */
static inline const void *sound_data_link(const void *place, uint8_t bank)
{
	return sound_place(s32_sound_data_word(place), bank);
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

/* LD (HL),value then LDIR with DE = HL + 1: 'count' bytes of the state from 'place' (a place of sound's), each the
   byte before it, so all 'value', in the LDIR's time (move_block's, over the RAM it shares) */
void fill_block(void *place, uint8_t value, size_t count);

/* LDIR from the program's ROM into the state: 'count' bytes (1 to 65535) of the ROM's data at 'source' to 'place'
   (a place of sound's), in the LDIR's time (move_block's) */
void move_from_rom(void *place, const uint8_t *source, uint16_t count);

/* The Z80's store of a byte into an array of 16-bit values of the state: byte 'offset' of the array's bytes in
   the Z80's order (each value's low byte first) is 'value', the other byte of its value kept: the same on a
   big-endian host */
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
