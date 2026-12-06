/**
 *    Name:        sound_cpu.c
 *    Description: runs the decompiled sound program on the board's time: the Z80's timing model
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    13-11-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The sound program is C (src/sound/, tools/decompile_sound.py) and keeps the Z80's time itself: every
 *    basic block of the original starts with z80_block(cycles). The rules, the same tools/core/system32/reference/sound
 *    keeps for MAME's Z80 so that the two compare sample for sample:
 *      - the Z80's time counts in its own cycles and moves on by each block's cycles (tools/z80/timing.py),
 *        the extra cycles of a condition's longer way, and 21 for every round of a block move but its
 *        last; the board's time is 2.5 board cycles a Z80 cycle (20 MHz against 8), rounded down;
 *      - when a block starts, the YM3438 timers due by then run out, and an interrupt is taken if the
 *        line is up and the Z80 lets interrupts in (not right after an EI that ended the block before):
 *        13 cycles and one count of the refresh register, then sound_irq(); after it returns the same is
 *        looked at again;
 *      - the refresh register counts the opcode fetches: every block's (tools/z80/timing.py fetches), two
 *        for every round of a block move but its last, and one for an interrupt; it starts at 0;
 *      - everything a block reads and writes happens at the time it starts;
 *      - the board runs the program whenever its time moves on (s32_board.time_passes): from its reset
 *        once the I/O chip lets the Z80 run, then the main loop again and again until the Z80's time is
 *        past the board's (the loop's top is where it waits, sound_symbols.txt's "loop" line); while the
 *        Z80 is held in reset, only the timers run.
 */
#include "sound/support.h"
#include "sound/chips.h"
#include "s32/byte_order.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INTERRUPT_CYCLES 13

/* the board's time when the Z80 has run 'cycles' */
static uint64_t board_time(uint64_t cycles)
{
	return cycles * S32_CPU_CLOCK / S32_SOUND_CLOCK;
}

/* the first Z80 cycle at or after the board's 'time' */
static uint64_t z80_time(uint64_t time)
{
	return (time * S32_SOUND_CLOCK + S32_CPU_CLOCK - 1) / S32_CPU_CLOCK;
}

/* the sound program's ways in (sound_symbols.txt) */
void sound_reset(void);
void sound_irq(void);
void sound_main_loop(void);
/* the links into its RAM the program's C keeps as pointers (src/sound/host.c, tools/core/z80/host_links.py): their
   addresses into the RAM's bytes, and back */
void sound_project(void);
void sound_unproject(void);

static struct
{
	uint64_t clock;         /* where the next block starts, Z80 cycles */
	bool interrupts;        /* IFF1 */
	bool after_ei;          /* EI ended the block before */
	bool line;              /* the board's interrupt line to the Z80 */
	bool held;              /* in reset */
	bool running;           /* past the reset code: the main loop runs */
	uint32_t refresh;       /* opcode fetches so far */
	uint32_t block_refresh; /* ... when the block started */
} z80 = { 0, false, false, false, true, false, 0, 0 };

void z80_block(int cycles, int fetches)
{
	for (;;)
	{
		sound_chips_timers_due(board_time(z80.clock));
		if (!z80.interrupts || z80.after_ei || !z80.line)
			break;
		z80.interrupts = false;
		z80.clock += INTERRUPT_CYCLES;
		z80.refresh++;
		sound_irq();
	}
	z80.after_ei = false;
	s32_board.sound_cycles = board_time(z80.clock);
	z80.clock += (uint64_t)cycles;
	z80.block_refresh = z80.refresh;
	z80.refresh += (uint32_t)fetches;
}

uint8_t refresh_read(int fetches)
{
	return (uint8_t)((z80.block_refresh + (uint32_t)fetches) & 0x7f);
}

bool interrupts_enabled(void)
{
	return z80.interrupts;
}

void z80_cycles(int cycles)
{
	z80.clock += (uint64_t)cycles;
}

void interrupts_on(void)
{
	z80.interrupts = true;
}

void interrupts_on_after_block(void)
{
	z80.interrupts = true;
	z80.after_ei = true;
}

void interrupts_off(void)
{
	z80.interrupts = false;
}

/* the sound program's state is the RAM it shares, as the board has it (sound/support.h) */
struct sound *sound = (struct sound *)s32_board.shared_ram;

uint8_t (z80_read8)(uint16_t address)
{
	return s32_z80_read(address);
}

uint16_t z80_read16(uint16_t address)
{
	const uint8_t low = s32_z80_read(address);
	return (uint16_t)(low | s32_z80_read((uint16_t)(address + 1)) << 8);
}

void (z80_write8)(uint16_t address, uint8_t value)
{
	s32_z80_write(address, value);
}

void z80_write16(uint16_t address, uint16_t value)
{
	s32_z80_write(address, (uint8_t)value);
	s32_z80_write((uint16_t)(address + 1), (uint8_t)(value >> 8));
}

uint8_t port_in(uint8_t port)
{
	return s32_z80_in(port);
}

void port_out(uint8_t port, uint8_t value)
{
	/* the MultiPCM's samples up to now come from the banks as they were */
	if ((port & 0xf0) == 0xb0)
		sound_chips_pcm_banks_changing();
	s32_z80_out(port, value);
}

void move_block(uint16_t source, uint16_t destination, uint16_t count, bool upward)
{
	const uint32_t rounds = count ? count : 0x10000;

	for (uint32_t round = 0; round < rounds; round++)
	{
		s32_z80_write(destination, s32_z80_read(source));
		if (source >= 0xe000 && destination >= 0xe000)    /* (a byte of the RAM to another: its place along) */
			s32_order_moved(&s32_board.shared_ram[destination & 0x1fff], &s32_board.shared_ram[source & 0x1fff], 1);
		source = (uint16_t)(upward ? source + 1 : source - 1);
		destination = (uint16_t)(upward ? destination + 1 : destination - 1);
	}
	z80.clock += 21 * (uint64_t)(rounds - 1);
	z80.refresh += 2 * (rounds - 1);
}

void fill_block(void *place, uint8_t value, size_t count)
{
	uint8_t *const first = place;
	const uint16_t address = (uint16_t)(0xe000 + (first - s32_board.shared_ram));

	*first = value;
	move_block(address, (uint16_t)(address + 1), (uint16_t)(count - 1), true);
}

void move_from_rom(void *place, const uint8_t *source, uint16_t count)
{
	const uint32_t rounds = count;

	memcpy(place, source, rounds);    /* (bytes of the ROM into the RAM it shares: the Z80's order, a byte each) */
	s32_order_bytes(place, rounds);
	z80.clock += 21 * (uint64_t)(rounds - 1);
	z80.refresh += 2 * (rounds - 1);
}

void sound_invalid_jump(uint32_t address)
{
	if (s32_board.log)
	{
		char message[64];
		snprintf(message, sizeof(message), "sound program: a jump to %04X, past its table", (unsigned)address);
		s32_board.log(message);
	}
}

/* ---- the board's side ---- */

static void on_time_passes(uint64_t until)
{
	if (z80.held)
	{
		sound_chips_timers_due(until);
		if (z80.clock < z80_time(until))
			z80.clock = z80_time(until);
		return;
	}
	/* the program's C runs only here: before it, the links it keeps as pointers are taken from the RAM's bytes,
	   which the V70 may have written (the memory test's patterns, put back); after it, their addresses go into
	   them, so that the V70 and the state's hash read the original's bytes */
	sound_unproject();
	if (!z80.running)
	{
		z80.running = true;
		sound_reset();
	}
	while (board_time(z80.clock) < until)
		sound_main_loop();
	sound_project();
}

static void on_sound_irq(bool asserted, uint8_t vector)
{
	(void)vector;    /* interrupt mode 1: always 0038 */
	z80.line = asserted;
}

static void on_sound_reset(bool held)
{
	if (held)
	{
		z80.running = false;
		z80.interrupts = false;
		z80.after_ei = false;
		z80.refresh = 0;
	}
	z80.held = held;
}

/* Makes the tables of links (sound_link_tables) arrays of pointers to what each link leads to, the program's data
   where the chip (or the assets) has it: from each table's words as the Z80 reads them (z80_read16), as many as its
   count; a place of the RAM it shares where the word is one (E000-FFFF: fm_patches[0x7F], read past its links,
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
			const uint16_t word = z80_read16((uint16_t)(sound_tables[table].address + link * 2));
			links[at + link] = word >= 0xe000u ? &s32_board.shared_ram[word & 0x1fff]
				: word == 0 || word >= 0xa000u ? NULL
				: s32_board.sound_rom ? s32_sound_rom_at(word) : s32_board.sound_at(word);
		}
		*sound_link_tables[index] = &links[at];
		at += sound_link_table_counts[index];
	}
}

/* Hooks the sound program to the board; s32_board.sound_rom and the chips have to be set */
void sound_cpu_attach(void)
{
	/* the tables the program reads by name, where the chip (or the assets) has them, those of links as arrays of
	   pointers */
	for (size_t index = 0; index < sound_table_count; index++)
		*sound_tables[index].data = s32_sound_rom_at(sound_tables[index].address);
	make_link_tables();
	z80.clock = z80_time(s32_board.cycles);
	s32_board.time_passes = on_time_passes;
	s32_board.sound_irq_changed = on_sound_irq;
	s32_board.sound_reset_changed = on_sound_reset;
}
