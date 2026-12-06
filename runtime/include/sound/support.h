/**
 *    Name:        support.h
 *    Description: what the decompiled sound program uses besides its own C: its memory, the board's ports,
 *                 and the sound board's timing model
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    29-10-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The program's memory is the board's (s32/machine.h): SOUND_RAM8/16 is the RAM the Z80 shares with the
 *    V70 (Z80 E000-FFFF), SOUND_ROM8/16 the sound ROM's first 40 KB, and a computed address goes over the
 *    Z80's bus (z80_read8 and the rest: the banked page, the MultiPCM). port_in and port_out are its I/O
 *    instructions.
 *
 *    The timing model (runtime/src/sound_cpu.c): every basic block of the original starts with
 *    z80_block(cycles, fetches). There the board runs what is due by the Z80's time (the YM3438 timers) and
 *    the Z80 takes an interrupt if one is pending and it lets them in; then the block's accesses happen at
 *    that time, its cycles pass and its opcode fetches count the refresh register up. z80_cycles() adds
 *    the extra cycles of a condition that takes the longer way. EI that ends a block lets interrupts in
 *    from the block after the next start, as the Z80 waits one instruction. LD A,R reads the refresh
 *    register (refresh_read): the program takes it for a random number.
 */
#ifndef SOUND_SUPPORT_H
#define SOUND_SUPPORT_H

#include "s32/machine.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* The sound program's state: the RAM it shares with the V70, one structure (sound.h's struct sound, laid out as the
   board has it) the C reaches through sound (sound->voices[n].note); its bytes are the board's (sound_cpu.c) */
struct sound;
extern struct sound *sound;

#define SOUND_RAM8(address)  (s32_board.shared_ram[(address) & 0x1fff])
#define SOUND_RAM16(address) (*(uint16_t *)&s32_board.shared_ram[(address) & 0x1fff])
/* the sound program's chip: its image, or its data from the game's assets (s32_sound_rom_at, sound.c) */
const uint8_t *s32_sound_rom_at(uint32_t offset);

/* A table of the sound program its C reads by name (the decompiler's registry, src/sound/tables.c): its
   name, its offset in the chip, and the pointer sound_cpu_attach sets to its data */
typedef struct
{
	const char *name;
	uint32_t address;
	const void **data;
} sound_table;

extern const sound_table sound_tables[];
extern const size_t sound_table_count;

/* Those of them that hold 16-bit links into the program's data (tables.c, game_profile.SOUND_LINK_TABLES), which
   sound_cpu_attach makes arrays of pointers of, as many as each one's count: pcm_pitch_tables[semitone] */
extern const void **const sound_link_tables[];
extern const size_t sound_link_table_count;
extern const size_t sound_link_table_counts[];

/* A table read with another width than its elements': 'offset' bytes into it */
#define TABLE8(table, offset)  (*(const uint8_t *)((const uint8_t *)table##_data + (offset)))
#define TABLE16(table, offset) (*(const uint16_t *)((const uint8_t *)table##_data + (offset)))

#define SOUND_ROM8(address)  (*s32_sound_rom_at(address))
#define SOUND_ROM16(address) ((uint16_t)(SOUND_ROM8(address) | SOUND_ROM8((address) + 1) << 8))
#define SOUND_RAM8S(address)  (*(int8_t *)&SOUND_RAM8(address))
#define SOUND_RAM16S(address) (*(int16_t *)&SOUND_RAM8(address))

/* Where an address of the shared RAM or the program ROM is: the program's arrays and structures
   (sound.h) are laid over these bytes, so the state compares byte for byte with the reference */
#define sound_ram_at(address) ((void *)&s32_board.shared_ram[(address) & 0x1fff])
#define sound_rom_at(address) ((const void *)s32_sound_rom_at(address))

/* The program's data at an address of the Z80's map (the ROM's start, or its bank's window), and the address a
   pointer into it stands for (sound.c); the data at an address with the window's bank given; the 16 bits at a
   place of it as the chip holds them (the Z80's order, whatever order the assets keep a value's bytes in) */
const void *s32_sound_data_at(uint16_t address);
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

static inline const void *rom_pointer(uint32_t address)
{
	return (address & 0xffff) ? s32_sound_data_at((uint16_t)address) : NULL;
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
static inline const void *sound_bank_end(uint8_t bank)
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

/* A part of a variable or field read on its own: the variable's first bytes, or bytes further in */
/* a pointer moved to another place of its 256-byte page: the low byte replaced (the MIDI queue's next
   byte, a field of the page's sequence player) */
#define IN_PAGE(pointer, low) ((uint16_t)(((pointer) & 0xFF00u) | (low)))

#define AS8(variable)  (*(uint8_t *)&(variable))
#define AS16(variable) (*(uint16_t *)&(variable))
#define AT8(variable, offset)  (*(uint8_t *)((uint8_t *)&(variable) + (offset)))
#define AT16(variable, offset) (*(uint16_t *)((uint8_t *)&(variable) + (offset)))

uint8_t z80_read8(uint16_t address);
uint16_t z80_read16(uint16_t address);
void z80_write8(uint16_t address, uint8_t value);
void z80_write16(uint16_t address, uint16_t value);
uint8_t port_in(uint8_t port);
void port_out(uint8_t port, uint8_t value);

#ifdef S32_MEMORY_CENSUS
/* a development aid (runtime/src/memory_census.c): every z80_read8 and z80_write8 of the sound program's C counted
   by its file and line (sound_cpu.c defines them as (z80_read8) and (z80_write8), past these) */
#include "s32/bus.h"

static inline uint8_t z80_read8_at(uint16_t address, const char *file, int line)
{
	s32_sound_memory_census(address, 0, file, line);
	return (z80_read8)(address);
}

static inline void z80_write8_at(uint16_t address, uint8_t value, const char *file, int line)
{
	s32_sound_memory_census(address, 1, file, line);
	(z80_write8)(address, value);
}

#define z80_read8(address) z80_read8_at((address), __FILE__, __LINE__)
#define z80_write8(address, value) z80_write8_at((address), (value), __FILE__, __LINE__)
#endif

/* The sound board's registers by their numbers (enum sound_register, sound.h): where each is on the Z80's bus is
   the sound program's tables.c's (sound_register_addresses), the only place it is; the bus hands it the read or
   the write */
extern const uint32_t sound_register_addresses[];
#define sound_register_address(name)       ((uint16_t)sound_register_addresses[name])
#define sound_device_read8(name)           z80_read8(sound_register_address(name))
#define sound_device_write8(name, value)   z80_write8(sound_register_address(name), value)

/* LDIR and LDDR: 'count' bytes (0 is 65536) from 'source' to 'destination', upward or downward; every
   round but the last takes 21 cycles more, and fetches its two opcode bytes again */
void move_block(uint16_t source, uint16_t destination, uint16_t count, bool upward);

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

/* A jump through a table to an entry the table does not have: the original would run whatever is there */
void sound_invalid_jump(uint32_t address);    /* the default of a switch on a jump table's index */

void z80_block(int cycles, int fetches);
void z80_cycles(int cycles);

/* The refresh register (seven bits, the eighth as LD R,A left it) after the block's first 'fetches' opcode
   fetches */
uint8_t refresh_read(int fetches);

/* IFF2: what LD A,R puts in P/V */
bool interrupts_enabled(void);
void interrupts_on(void);
void interrupts_on_after_block(void);
void interrupts_off(void);

/* 1 when the byte has an even number of bits set: the Z80's P/V after logic */
static inline uint32_t parity8(uint32_t value)
{
	value &= 0xff;
	value ^= value >> 4;
	value ^= value >> 2;
	value ^= value >> 1;
	return (~value) & 1u;
}

/* The flags of a + b + carry and a - b - borrow at 8 and 16 bits, where the program keeps them */
static inline uint32_t z80_carry_add8(uint32_t a, uint32_t b, uint32_t c) { return ((a & 0xff) + (b & 0xff) + c) >> 8 & 1u; }
static inline uint32_t z80_carry_sub8(uint32_t a, uint32_t b, uint32_t c) { return ((a & 0xff) - (b & 0xff) - c) >> 8 & 1u; }
static inline uint32_t z80_carry_add16(uint32_t a, uint32_t b, uint32_t c) { return ((a & 0xffff) + (b & 0xffff) + c) >> 16 & 1u; }
static inline uint32_t z80_carry_sub16(uint32_t a, uint32_t b, uint32_t c) { return ((a & 0xffff) - (b & 0xffff) - c) >> 16 & 1u; }
static inline uint32_t z80_overflow_add8(uint32_t a, uint32_t b, uint32_t c)
{
	const uint32_t result = a + b + c;
	return ((a ^ result) & (b ^ result)) >> 7 & 1u;
}
static inline uint32_t z80_overflow_sub8(uint32_t a, uint32_t b, uint32_t c)
{
	const uint32_t result = a - b - c;
	return ((a ^ b) & (a ^ result)) >> 7 & 1u;
}
static inline uint32_t z80_overflow_add16(uint32_t a, uint32_t b, uint32_t c)
{
	const uint32_t result = a + b + c;
	return ((a ^ result) & (b ^ result)) >> 15 & 1u;
}
static inline uint32_t z80_overflow_sub16(uint32_t a, uint32_t b, uint32_t c)
{
	const uint32_t result = a - b - c;
	return ((a ^ b) & (a ^ result)) >> 15 & 1u;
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
