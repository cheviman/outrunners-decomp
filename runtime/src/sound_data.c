/**
 *    Name:        sound_data.c
 *    Description: the sound program's memory and its data: the assets' pieces (or, for the comparison with the
 *                 reference, the sound ROM)
 *    Version:     0.1.0
 *    Created:     12-12-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 */
#include "sound/output.h"
#include "sound/support.h"
#include "s32/byte_order.h"

#include <stdio.h>
#include <stdlib.h>

/* the sound program's state is the RAM it shares, as the board has it (sound/support.h) */
struct sound *sound = (struct sound *)s32_board.shared_ram;

const uint8_t *s32_sound_rom_at(uint32_t offset)
{
	const uint8_t *found;

	offset %= S32_SOUND_ROM_SIZE;
	if (s32_board.sound_rom)
		return &s32_board.sound_rom[offset];
	if (!(found = s32_board.sound_at(offset)))
	{
		fprintf(stderr, "Sound program data read at %05X, where no asset has data\n", offset);
		exit(3);
	}
	return found;
}

/* A byte of the sound program's chip for the Z80's bus: as the chip holds it (sound_byte_at), where the C's
   own reads of its tables take the data in the host's order (s32_sound_rom_at) */
uint8_t s32_sound_byte(uint32_t offset)
{
	const uint8_t *found;

	offset %= S32_SOUND_ROM_SIZE;
	if (s32_board.sound_rom || !s32_board.sound_byte_at)
		return *s32_sound_rom_at(offset);
	if (!(found = s32_board.sound_byte_at(offset)))
	{
		fprintf(stderr, "Sound program data read at %05X, where no asset has data\n", offset);
		exit(3);
	}
	return *found;
}

const void *s32_sound_data_in(uint16_t address, uint8_t bank)
{
	/* as s32_sound_data_at, the window's bank given; none where the chip (or no asset) has no data, and none for the
	   window onto the chip's first 40 KB (a bank below 5): its place stands for the fixed address there, so the C
	   keeps the window's number as it is */
	const uint32_t offset = (address < 0xa000 ? address : (uint32_t)bank * 0x2000 + (address & 0x1fff))
		% S32_SOUND_ROM_SIZE;

	if (address >= 0xa000 && offset < 0xa000)
		return NULL;
	if (s32_board.sound_rom)
		return &s32_board.sound_rom[offset];
	return s32_board.sound_at(offset);
}

/* The offset of the chip a pointer into the program's data stands for */
static uint32_t sound_data_offset(const void *pointer)
{
	uint32_t offset;

	if (s32_board.sound_rom && (uintptr_t)pointer - (uintptr_t)s32_board.sound_rom <= S32_SOUND_ROM_SIZE)
		offset = (uint32_t)((uintptr_t)pointer - (uintptr_t)s32_board.sound_rom);
	else if (s32_board.sound_rom || !s32_board.sound_offset_of || !s32_board.sound_offset_of(pointer, &offset))
	{
		fprintf(stderr, "A pointer of the sound program points into none of its memories\n");
		exit(3);
	}
	return offset;
}

uint16_t s32_sound_data_word(const void *place)
{
	/* the two bytes as the chip holds them, the Z80's order: a piece of the assets keeps a value's bytes in the
	   host's (s32_sound_byte) */
	const uint32_t offset = sound_data_offset(place);

	return (uint16_t)(s32_sound_byte(offset) | s32_sound_byte(offset + 1) << 8);
}

uint16_t s32_sound_data_address(const void *pointer)
{
	const uint32_t offset = sound_data_offset(pointer);

	if (offset <= 0xa000)
		return (uint16_t)offset;
	/* past the fixed part, the address in the window of its bank, whichever bank the board shows now: a sequence
	   player's position, whose bank its record keeps (the projection's) */
	return (uint16_t)(0xa000 + (offset & 0x1fff));
}

static uint16_t sound_rom_word(uint32_t offset)
{
	return (uint16_t)(s32_sound_byte(offset) | s32_sound_byte(offset + 1) << 8);
}

/* Makes the tables of links (sound_link_tables) arrays of pointers to what each link leads to, the program's data
   where the chip (or the assets) has it: from each table's words as the Z80 reads them (sound_rom_word), as many as its
   count; a place of the RAM it shares where the word is one (E000-FFFF: synth_patches[0x7F], read past its links,
   F80D), the byte the bus reads there; none for 0, for a place past the program ROM (the banked window's) or
   where no asset has data (code: what the original would read there as data, none of which the program reads).
   The arrays are made once and filled at each hook, once the tables' views are set */
static void make_link_tables(void)
{
	static const void **links;
	size_t total = 0, at = 0;

	for (size_t index = 0; index < sound_link_table_count; index++)
		total += sound_link_table_counts[index];
	if (!links && total && !(links = malloc(total * sizeof(*links))))
	{
		fprintf(stderr, "No memory for the sound program's tables of links\n");
		exit(3);
	}
	for (size_t index = 0; index < sound_link_table_count; index++)
	{
		size_t table = 0;
		while (table < sound_table_count && sound_tables[table].data != sound_link_tables[index])
			table++;
		if (table == sound_table_count)
		{
			fprintf(stderr, "A table of links of the sound program is none of its tables\n");
			exit(3);
		}
		for (size_t link = 0; link < sound_link_table_counts[index]; link++)
		{
			const uint16_t word = sound_rom_word(sound_tables[table].address + (uint32_t)link * 2);
			links[at + link] = word >= 0xe000u ? &s32_board.shared_ram[word & 0x1fff]
				: word == 0 || word >= 0xa000u ? NULL
				: s32_board.sound_rom ? s32_sound_rom_at(word) : s32_board.sound_at(word);
		}
		*sound_link_tables[index] = &links[at];
		at += sound_link_table_counts[index];
	}
}

void sound_data_attach(void)
{
	/* the tables the program reads by name, where the chip (or the assets) has them, those of links as arrays of
	   pointers */
	for (size_t index = 0; index < sound_table_count; index++)
		*sound_tables[index].data = s32_sound_rom_at(sound_tables[index].address);
	make_link_tables();
}

#define STACK_START 0x1D00u    /* the original's stack: not in the hash (the C has none) */
#define STACK_END   0x1E00u

static uint64_t hash_bytes(const uint8_t *bytes, size_t size, uint64_t hash)
{
	for (size_t index = 0; index < size; index++)
		hash = (hash ^ bytes[index]) * 0x100000001b3ull;
	return hash;
}

uint64_t sound_state_hash(void)
{
	const uint8_t *ram = s32_order_v70(s32_board.shared_ram);    /* (as the original holds it: s32/byte_order.h) */

	return hash_bytes(ram + STACK_END, S32_SHARED_RAM_SIZE - STACK_END, hash_bytes(ram, STACK_START, 0xcbf29ce484222325ull));
}
