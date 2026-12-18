/**
 *    Name:        machine.c
 *    Description: Multi 32 memory map, interrupt controller, timers, video registers and link board
 *    Version:     0.1.1
 *    Created:     11-10-2026
 *    Modified:    13-11-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    Behavior follows MAME sega/segas32.cpp, segas32_v.cpp and segas32_m.cpp (Aaron Giles), and
 *    sega/s32comm.cpp (Ariane Fugmann) for the link board.
 */
#include "internal.h"
#include "s32/byte_order.h"
#include "video/layer.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

s32_machine s32_board;

void s32_log(const char *format, ...)
{
	char message[256];
	va_list arguments;

	if (!s32_board.log)
		return;
	va_start(arguments, format);
	vsnprintf(message, sizeof(message), format, arguments);
	va_end(arguments);
	s32_board.log(message);
}

/* A word of the video RAM or the sprite RAM, which the video reads by 16-bit words: in the host's order, its
   low byte (the one at the even address) at S32_BYTE_LANE */
static inline uint16_t load16(const uint8_t *source)
{
	uint16_t value;
	memcpy(&value, source, sizeof(value));
	return value;
}

static inline void store16(uint8_t *dest, uint16_t data, uint16_t mask)
{
	if (mask == 0xffff)
	{
		memcpy(dest, &data, sizeof(data));
		return;
	}
	if (mask & 0x00ff)
		dest[S32_BYTE_LANE] = (uint8_t)data;
	if (mask & 0xff00)
		dest[1 ^ S32_BYTE_LANE] = (uint8_t)(data >> 8);
}

/* The work RAM and the RAM the sound program shares: each value in the host's order at the width the program
   reaches it, as the C's structures over them keep it (a byte at its address, a halfword or a word at any
   address; one at the end goes on at the start, as the memory repeats over its range). NULL elsewhere */
static uint8_t *plain_memory(uint32_t address, uint32_t *mask)
{
	switch ((address >> 20) & 0xf)
	{
		case 0x2:
			*mask = S32_WORK_RAM_SIZE - 1;
			return s32_board.work_ram;
		case 0x7:
			*mask = S32_SHARED_RAM_SIZE - 1;
			return s32_board.shared_ram;
		default:
			return NULL;
	}
}

static bool plain_read(uint32_t address, unsigned size, uint32_t *value)
{
	uint32_t mask;
	const uint8_t *memory = plain_memory(address, &mask);
	uint8_t bytes[4];
	uint16_t half;

	if (!memory)
		return false;
	for (unsigned index = 0; index < size; index++)
		bytes[index] = memory[(address + index) & mask];
	s32_order_loaded(&memory[address & mask], size);
	if (size == 1)
		*value = bytes[0];
	else if (size == 2)
	{
		memcpy(&half, bytes, sizeof(half));
		*value = half;
	}
	else
		memcpy(value, bytes, sizeof(*value));
	return true;
}

static bool plain_write(uint32_t address, unsigned size, uint32_t value)
{
	uint32_t mask;
	uint8_t *memory = plain_memory(address, &mask);
	uint8_t bytes[4];
	const uint16_t half = (uint16_t)value;
	const uint8_t byte = (uint8_t)value;

	if (!memory)
		return false;
	memcpy(bytes, size == 1 ? (const void *)&byte : size == 2 ? (const void *)&half : (const void *)&value, size);
	for (unsigned index = 0; index < size; index++)
		memory[(address + index) & mask] = bytes[index];
	s32_order_stored(&memory[address & mask], size);
	return true;
}

/* ---- interrupt controller (0xD00000) ---- */

static uint8_t pending_irqs(void)
{
	return s32_board.irq_control[7] & ~s32_board.irq_control[6] & 0x1f;
}

static void update_irq(void)
{
	if (s32_board.irq_changed)
		s32_board.irq_changed(pending_irqs() != 0);
}

void s32_signal_irq(int source)
{
	if (source >= 0 && source < 5)
		s32_board.irq_control[7] |= (uint8_t)(1u << source);
	update_irq();
}

bool s32_irq_asserted(void)
{
	return pending_irqs() != 0;
}

uint8_t s32_irq_acknowledge(void)
{
	const uint8_t pending = pending_irqs();

	for (int source = 0; source < 5; source++)
		if (pending & (1u << source))
			return s32_board.irq_control[source];
	return 0;
}

static void update_next_timer(void)
{
	s32_board.next_timer = UINT64_MAX;
	for (int which = 0; which < 2; which++)
		if (s32_board.timer_deadline[which] && s32_board.timer_deadline[which] < s32_board.next_timer)
			s32_board.next_timer = s32_board.timer_deadline[which];
}

static void start_timer(int which)
{
	uint64_t period;

	if (which == 0)
	{
		const uint16_t duration = s32_board.irq_control[8] | ((s32_board.irq_control[9] << 8) & 0xf00);
		if (!duration)
			return;
		/* 0x800 ticks of 32 MHz / 2 per count (the System 32 counts the V60's clock; the Multi 32 keeps
		   the 32 MHz crystal's), converted to V70 cycles */
		period = 0x800ull * duration * S32_CPU_CLOCK / 16000000u;
	}
	else
	{
		const uint16_t duration = s32_board.irq_control[10] | ((s32_board.irq_control[11] << 8) & 0xf00);
		if (!duration)
			return;
		/* 0x100 ticks of 50 MHz / 16 per count, converted to V70 cycles */
		period = (0x100ull * duration * S32_CPU_CLOCK + 3124999) / 3125000;
	}
	s32_board.timer_deadline[which] = s32_board.cycles + period;
	update_next_timer();
}

uint64_t s32_next_timer(void)
{
	return s32_board.next_timer;
}

void s32_run_timers(void)
{
	for (int which = 0; which < 2; which++)
	{
		if (s32_board.timer_deadline[which] && s32_board.timer_deadline[which] <= s32_board.cycles)
		{
			s32_board.timer_deadline[which] = 0;
			update_next_timer();
			s32_signal_irq(S32_IRQ_TIMER0 + which);
		}
	}
}

static uint8_t int_control_read(uint32_t offset)
{
	(void)offset;
	return 0xff;    /* MAME does not model the timer count-down read-back either */
}

static void int_control_write(uint32_t offset, uint8_t data)
{
	switch (offset)
	{
		case 0: case 1: case 2: case 3: case 4:    /* vectors */
		case 5:                                      /* unknown */
			s32_board.irq_control[offset] = data;
			break;
		case 6:                                      /* mask */
			s32_board.irq_control[6] = data;
			update_irq();
			break;
		case 7:                                      /* acknowledge */
			s32_board.irq_control[7] &= data;
			update_irq();
			break;
		case 8: case 9:
			s32_board.irq_control[offset] = data;
			start_timer(0);
			break;
		case 10: case 11:
			s32_board.irq_control[offset] = data;
			start_timer(1);
			break;
		default:                                     /* 12-15: interrupt to the sound CPU */
			s32_board.sound_requests++;
			if (s32_board.sound_requested)
				s32_board.sound_requested();
			break;
	}
}

/* ---- video ---- */

static uint16_t to_alternate_format(uint16_t value)
{
	/* xBBBBBGGGGGRRRRR -> xBGRBBBBGGGGRRRR */
	const int r = value & 0x1f;
	const int g = (value >> 5) & 0x1f;
	const int b = (value >> 10) & 0x1f;
	uint16_t result = (value & 0x8000) | ((b & 0x01) << 14) | ((g & 0x01) << 13) | ((r & 0x01) << 12);
	return result | ((b & 0x1e) << 7) | ((g & 0x1e) << 3) | ((r & 0x1e) >> 1);
}

static uint16_t from_alternate_format(uint16_t value)
{
	const int r = ((value >> 12) & 0x01) | ((value << 1) & 0x1e);
	const int g = ((value >> 13) & 0x01) | ((value >> 3) & 0x1e);
	const int b = ((value >> 14) & 0x01) | ((value >> 7) & 0x1e);
	return (uint16_t)((value & 0x8000) | (b << 10) | (g << 5) | r);
}

static uint16_t palette_read(int screen, uint32_t index)
{
	/* the upper half of the window shows the same entries in the alternate format */
	const uint16_t value = s32_board.palette[screen][index & 0x3fff];
	return (index & 0x4000) ? to_alternate_format(value) : value;
}

static void palette_store(int screen, uint32_t index, uint16_t data, uint16_t mask, bool alternate)
{
	uint16_t value = s32_board.palette[screen][index];
	if (alternate)
		value = to_alternate_format(value);
	value = (uint16_t)((value & ~mask) | (data & mask));
	if (alternate)
		value = from_alternate_format(value);
	s32_board.palette[screen][index] = value;
}

static void palette_write(int screen, uint32_t index, uint16_t data, uint16_t mask)
{
	const bool alternate = (index & 0x4000) != 0;

	index &= 0x3fff;
	palette_store(screen, index, data, mask, alternate);
	/* with blending enabled, writes go to both halves of palette RAM */
	if (s32_board.mixer[screen][0x4e / 2] & 0x0880)
		palette_store(screen, index ^ 0x2000, data, mask, alternate);
}

static uint8_t sprite_control_read(uint32_t offset)
{
	switch (offset)
	{
		case 0: return (uint8_t)(0xfc | s32_board.sprite_buffer);
		case 1: return 0xfd;                                  /* "normal" render status */
		case 6: return (uint8_t)(0xfc | (s32_board.sprite_control_latched[6] & 1));
		case 7: return 0xfc;
		default: return (uint8_t)(0xfc | s32_board.sprite_control_latched[offset]);
	}
}

bool s32_display_enabled(int screen)
{
	return (s32_board.io_cnt[screen & 1] & 2) != 0;
}

uint64_t s32_frame_start(uint64_t frame)
{
	return frame * S32_CPU_CLOCK / S32_FRAME_RATE;
}

uint64_t s32_line_start(uint64_t frame, int line)
{
	return (frame * S32_LINES_PER_FRAME + (uint64_t)line) * S32_CPU_CLOCK / (S32_FRAME_RATE * S32_LINES_PER_FRAME);
}

/* MAME's timing: VBLANK starts at line 224 and ends with the frame; sprites go 50 us later */
static uint64_t next_frame_event(void)
{
	switch (s32_board.frame_phase)
	{
		case 0: return s32_line_start(s32_board.frame, S32_VISIBLE_LINES);
		case 1: return s32_frame_start(s32_board.frame + 1);
		default: return s32_frame_start(s32_board.frame + 1) + S32_CPU_CLOCK / 20000;
	}
}

void s32_wait(void)
{
	const uint64_t event = next_frame_event();

	if (s32_board.time_passes)
		s32_board.time_passes(s32_board.next_timer <= event ? s32_board.next_timer : event);
	if (s32_board.next_timer <= event)
	{
		s32_board.cycles = s32_board.next_timer;
		s32_run_timers();
		return;
	}
	s32_board.cycles = event;
	switch (s32_board.frame_phase)
	{
		case 0:
			s32_vblank_start();
			s32_board.frame_phase = 1;
			break;
		case 1:
			s32_vblank_end();
			s32_board.frame_phase = 2;
			break;
		default:
			s32_sprite_update();
			s32_board.frame++;
			s32_board.frame_phase = 0;
			break;
	}
}

static uint64_t hash_bytes(const void *data, size_t size, uint64_t hash)
{
	const uint8_t *bytes = (const uint8_t *)data;
	for (size_t index = 0; index < size; index++)
		hash = (hash ^ bytes[index]) * 0x100000001b3ull;
	return hash;
}

/* the same over 16-bit words in the host's order, each as the V70 holds it: the low byte first */
static uint64_t hash_words(const void *data, size_t size, uint64_t hash)
{
	const uint8_t *bytes = (const uint8_t *)data;
	uint16_t word;
	for (size_t index = 0; index + 1 < size; index += 2)
	{
		memcpy(&word, bytes + index, sizeof(word));
		hash = (hash ^ (word & 0xffu)) * 0x100000001b3ull;
		hash = (hash ^ (word >> 8)) * 0x100000001b3ull;
	}
	return hash;
}

/* The memories as the V70 holds them: the video RAM, the sprite RAM, the palettes and the mixers by their
   16-bit words; the work RAM by its bytes, which keep each value in the host's order at the width the C writes
   it: on a big-endian processor, as the V70 holds them only through the places s32/byte_order.h keeps (and the
   memory test's copies of the work RAM and the sound board's RAM in the sprite RAM, raw memory) */
uint64_t s32_state_hash(void)
{
	const uint8_t *work_ram = s32_order_v70(s32_board.work_ram);
	const uint8_t *sprite_ram;
	uint64_t hash = 0xcbf29ce484222325ull;

	video_layer_show();    /* (the board's memories as the game has left the layer's) */

	hash = hash_bytes(work_ram, S32_TASK_STACKS, hash);
	hash = hash_bytes(work_ram + S32_TASK_STACKS + S32_TASK_STACKS_SIZE,
		S32_STACK_START - S32_TASK_STACKS - S32_TASK_STACKS_SIZE, hash);
	hash = hash_bytes(work_ram + S32_STACK_END, S32_WORK_RAM_SIZE - S32_STACK_END, hash);
	hash = hash_words(s32_order_words(s32_board.video_ram), sizeof(s32_board.video_ram), hash);
	sprite_ram = s32_order_words(s32_board.sprite_ram);
	hash = hash_words(sprite_ram, S32_SOUND_STACK_COPY, hash);
	hash = hash_words(sprite_ram + S32_SOUND_STACK_COPY + S32_SOUND_STACK_COPY_SIZE,
		S32_TASK_STACKS - S32_SOUND_STACK_COPY - S32_SOUND_STACK_COPY_SIZE, hash);
	hash = hash_words(sprite_ram + S32_TASK_STACKS + S32_TASK_STACKS_SIZE,
		S32_STACK_START - S32_TASK_STACKS - S32_TASK_STACKS_SIZE, hash);
	hash = hash_words(sprite_ram + S32_STACK_END, sizeof(s32_board.sprite_ram) - S32_STACK_END, hash);
	hash = hash_words(s32_board.palette, sizeof(s32_board.palette), hash);
	return hash_words(s32_board.mixer, sizeof(s32_board.mixer), hash);
}

/* ---- link board (0x800000) ---- */

/* What the link board does each frame with no other cabinet on the line (MAME's simulation of
   EPR-15033, the board of Stadium Cross and OutRunners): when the program has written its greeting,
   "V70", the board answers "Z80" and clears the rest of its memory; the link stays offline */
static void comm_tick(void)
{
	uint8_t *ram = s32_board.comm_ram;

	if (!s32_board.comm_cn)
		return;
	if (ram[0] == 0x56 && ram[1] == 0x37 && ram[2] == 0x30)
	{
		memset(&ram[3], 0, S32_COMM_RAM_SIZE - 3);
		ram[0x08] = 0x5a;
		ram[0x09] = 0x38;
		ram[0x0a] = 0x30;
	}
	ram[4] = 0x00;
}

static uint8_t comm_read(uint32_t offset)
{
	if (offset < 0x1000)
		return s32_board.comm_ram[offset >> 1];
	if (offset == 0x1000)
		return (uint8_t)(s32_board.comm_cn | 0xfe);
	/* 0x1002: the flag the program sets, and the board's own (always clear: bit 7 reads 1) */
	return (uint8_t)(s32_board.comm_fg | 0xfe);
}

static void comm_write(uint32_t offset, uint8_t data)
{
	if (offset < 0x1000)
		s32_board.comm_ram[offset >> 1] = data;
	else if (offset == 0x1000)
	{
		s32_board.comm_cn = data & 1;
		comm_tick();
	}
	else if (s32_board.comm_cn)
		s32_board.comm_fg = data & 1;
}

/* ---- the bus ---- */

static uint16_t random_read(void)
{
	s32_board.random_state = 1664525u * s32_board.random_state + 1013904223u;
	return (uint16_t)(s32_board.random_state ^ (s32_board.random_state >> 15));
}

static uint16_t unmapped_read(uint32_t address)
{
	if (s32_board.unmapped_reads++ < 64)
		s32_log("unmapped read %06X at PC %06X", address, s32_board.pc);
	return 0xffff;
}

/* What boot writes where the board maps nothing, on every run: 16 bytes to E00000 and 4 to E80000
   (boot_register_values, boot_e80000_bytes). Counted, not logged */
static bool boot_write(uint32_t address)
{
	return (address >= 0xe00000u && address < 0xe00010u) || (address >= 0xe80000u && address < 0xe80004u);
}

static void unmapped_write(uint32_t address, uint16_t data, uint16_t mask)
{
	if (s32_board.unmapped_writes++ < 64 && !boot_write(address))
		s32_log("unmapped write %06X = %04X & %04X at PC %06X", address, data, mask, s32_board.pc);
}

static bool comm_mapped(uint32_t offset)
{
	return offset < 0x1000 || offset == 0x1000 || offset == 0x1002;
}

/* ---- the chips, by their offsets (internal.h) ---- */

uint16_t s32_chip_read(enum s32_chip chip, uint32_t offset, uint16_t mask)
{
	(void)mask;
	switch (chip)
	{
		case S32_CHIP_SPRITES:
			return 0xff00 | sprite_control_read((offset >> 1) & 7);
		case S32_CHIP_PALETTE_1: case S32_CHIP_PALETTE_2:
			return palette_read(chip - S32_CHIP_PALETTE_1, (offset >> 1) & 0x7fff);
		case S32_CHIP_MIXER_1: case S32_CHIP_MIXER_2:
			return s32_board.mixer[chip - S32_CHIP_MIXER_1][(offset >> 1) & 0x3f];
		case S32_CHIP_LINK:
			return comm_mapped(offset) ? (uint16_t)(0xff00 | comm_read(offset)) : unmapped_read(0x800000 + offset);
		case S32_CHIP_IO_1: case S32_CHIP_IO_2:
			return 0xff00 | s32_io_read(chip - S32_CHIP_IO_1, offset & 0x7f);
		case S32_CHIP_INTERRUPTS:
			return (uint16_t)(int_control_read(offset & 0xf) | (int_control_read((offset & 0xf) + 1) << 8));
		case S32_CHIP_RANDOM:
			return random_read();
		case S32_CHIP_VIDEO_RAM:
			return load16(&video_layer.video_ram[offset & (S32_VIDEO_RAM_SIZE - 1)]);
		default:
			s32_board.unmapped_reads++;
			return 0xffff;
	}
}

void s32_chip_write(enum s32_chip chip, uint32_t offset, uint16_t data, uint16_t mask)
{
	switch (chip)
	{
		case S32_CHIP_SPRITES:
			if (mask & 0x00ff)
				s32_board.sprite_control[(offset >> 1) & 7] = (uint8_t)data;
			break;
		case S32_CHIP_PALETTE_1: case S32_CHIP_PALETTE_2:
			palette_write(chip - S32_CHIP_PALETTE_1, (offset >> 1) & 0x7fff, data, mask);
			break;
		case S32_CHIP_MIXER_1: case S32_CHIP_MIXER_2:
		{
			uint16_t *reg = &s32_board.mixer[chip - S32_CHIP_MIXER_1][(offset >> 1) & 0x3f];
			*reg = (uint16_t)((*reg & ~mask) | (data & mask));
			break;
		}
		case S32_CHIP_LINK:
			if (!comm_mapped(offset))
				unmapped_write(0x800000 + offset, data, mask);
			else if (mask & 0x00ff)
				comm_write(offset, (uint8_t)data);
			break;
		case S32_CHIP_IO_1: case S32_CHIP_IO_2:
			if (mask & 0x00ff)
				s32_io_write(chip - S32_CHIP_IO_1, offset & 0x7f, (uint8_t)data);
			break;
		case S32_CHIP_INTERRUPTS:
			if (mask & 0x00ff)
				int_control_write(offset & 0xf, (uint8_t)data);
			if (mask & 0xff00)
				int_control_write((offset & 0xf) + 1, (uint8_t)(data >> 8));
			break;
		case S32_CHIP_RANDOM:
			break;    /* the random number seed write is ignored */
		case S32_CHIP_VIDEO_RAM:
			store16(&video_layer.video_ram[offset & (S32_VIDEO_RAM_SIZE - 1)], data, mask);
			s32_order_bus_write(0x300000u + (offset & (S32_VIDEO_RAM_SIZE - 1)), mask);
			break;
		default:
			s32_board.unmapped_writes++;    /* (counted, not logged) */
			break;
	}
}

/* the chip of those at 'address' of the bus, and the place's offset in it; S32_CHIP_NONE where none of them is */
static enum s32_chip chip_at(uint32_t address, uint32_t *offset)
{
	const int second = (address >> 19) & 1;    /* (bit 19 picks the screen, or the I/O chip) */

	*offset = address & 0xffff;
	switch (address >> 20)
	{
		case 0x3:
			*offset = address & (S32_VIDEO_RAM_SIZE - 1);
			return S32_CHIP_VIDEO_RAM;
		case 0x5:
			return S32_CHIP_SPRITES;
		case 0x6:    /* (bit 16 the mixer; bits 17-18 are mirrors) */
			return (enum s32_chip)((address & 0x10000 ? S32_CHIP_MIXER_1 : S32_CHIP_PALETTE_1) + second);
		case 0x8:
			*offset = address & 0xfffff;
			return S32_CHIP_LINK;
		case 0xc:
			return (enum s32_chip)(S32_CHIP_IO_1 + second);
		case 0xd:
			return second ? S32_CHIP_RANDOM : S32_CHIP_INTERRUPTS;
		default:
			return S32_CHIP_NONE;
	}
}

/* The halfword of the program's chips at 'address' (even, below 0x200000): from the image, or through what
   the port reads them with, byte by byte and only the bytes 'mask' wants (a halfword read at an odd address
   takes one byte of the aligned halfword; the other one may be code, which the game's data has not) */
static uint16_t program_read(uint32_t address, uint16_t mask)
{
	uint16_t value = 0;

	if (s32_board.program)
		return (uint16_t)(s32_board.program[address] | (s32_board.program[address + 1] << 8));    /* as the chips hold it */
	if (mask & 0x00ff)
		value |= *s32_board.program_at(address);
	if (mask & 0xff00)
		value |= (uint16_t)(*s32_board.program_at(address + 1) << 8);
	return value;
}

/* (the work RAM and the RAM the sound program shares are taken before the bus, as the values they hold:
   plain_read and plain_write) */
static uint16_t bus_read(uint32_t address, uint16_t mask)
{
	enum s32_chip chip;
	uint32_t offset;

	address &= 0xfffffe;
	switch (address >> 20)
	{
		case 0x0: case 0x1:
			return program_read(address, mask);
		case 0x4:    /* (the game's sprite RAM is the video layer's, as its video RAM: video/layer.h) */
			return load16(&video_layer.sprite_ram[address & 0x1ffff]);
		case 0xf:
			return program_read(address & 0xfffff, mask);
		default:
			chip = chip_at(address, &offset);
			return chip == S32_CHIP_NONE ? unmapped_read(address) : s32_chip_read(chip, offset, mask);
	}
}

static void bus_write(uint32_t address, uint16_t data, uint16_t mask)
{
	enum s32_chip chip;
	uint32_t offset;

	address &= 0xfffffe;
	switch (address >> 20)
	{
		case 0x4:    /* (the video layer's, as bus_read) */
			store16(&video_layer.sprite_ram[address & 0x1ffff], data, mask);
			s32_order_bus_write(address, mask);
			break;
		case 0x0: case 0x1: case 0xf:
			break;                              /* ROM */
		default:
			chip = chip_at(address, &offset);
			if (chip == S32_CHIP_NONE)
				unmapped_write(address, data, mask);
			else
				s32_chip_write(chip, offset, data, mask);
			break;
	}
}

/* Wider and unaligned accesses are split into 16-bit halves: on the V70's 32-bit bus the devices sit on
   the lanes MAME gives them, which reach the same bytes */

uint8_t s32_read8(uint32_t address)
{
	uint32_t value;
	if (plain_read(address, 1, &value))
		return (uint8_t)value;
	if (address & 1)
		return (uint8_t)(bus_read(address, 0xff00) >> 8);
	return (uint8_t)bus_read(address, 0x00ff);
}

uint16_t s32_read16(uint32_t address)
{
	uint32_t value;
	if (plain_read(address, 2, &value))
		return (uint16_t)value;
	if (address & 1)
		return (uint16_t)(s32_read8(address) | (s32_read8(address + 1) << 8));
	return bus_read(address, 0xffff);
}

uint32_t s32_read32(uint32_t address)
{
	uint32_t value;
	if (plain_read(address, 4, &value))
		return value;
	if (address & 1)
		return s32_read8(address) | ((uint32_t)s32_read16(address + 1) << 8) | ((uint32_t)s32_read8(address + 3) << 24);
	return s32_read16(address) | ((uint32_t)s32_read16(address + 2) << 16);
}

void s32_write8(uint32_t address, uint8_t data)
{
	if (plain_write(address, 1, data))
		return;
	if (address & 1)
		bus_write(address, (uint16_t)(data << 8), 0xff00);
	else
		bus_write(address, data, 0x00ff);
}

void s32_write16(uint32_t address, uint16_t data)
{
	if (plain_write(address, 2, data))
		return;
	if (address & 1)
	{
		s32_write8(address, (uint8_t)data);
		s32_write8(address + 1, (uint8_t)(data >> 8));
	}
	else
		bus_write(address, data, 0xffff);
}

void s32_write32(uint32_t address, uint32_t data)
{
	if (plain_write(address, 4, data))
		return;
	if (address & 1)
	{
		s32_write8(address, (uint8_t)data);
		s32_write16(address + 1, (uint16_t)(data >> 8));
		s32_write8(address + 3, (uint8_t)(data >> 24));
	}
	else
	{
		s32_write16(address, (uint16_t)data);
		s32_write16(address + 2, (uint16_t)(data >> 16));
	}
}

/* ---- frame events ---- */

void s32_vblank_start(void)
{
	video_layer_show();    /* (the frame's memories, as the game left them, for the renderer) */
	if (s32_board.frame_shown)
		s32_board.frame_shown();
	if (s32_board.controls_update)
		s32_board.controls_update();
	s32_signal_irq(S32_IRQ_VBLANK_START);
	comm_tick();
}

void s32_vblank_end(void)
{
	s32_signal_irq(S32_IRQ_VBLANK_END);
}

void s32_sprite_update(void)
{
	bool erase;
	bool draw;

	/* automatic mode renders every frame (control 3 bit 0 = 0) or every other frame */
	if (!(s32_board.sprite_control[3] & 2))
	{
		if (s32_board.sprite_render_count-- == 0)
		{
			s32_board.sprite_control[0] = 3;
			s32_board.sprite_render_count = s32_board.sprite_control[3] & 1;
		}
	}
	erase = (s32_board.sprite_control[0] & 2) != 0;
	draw = (s32_board.sprite_control[0] & 1) != 0;
	if (draw)
	{
		s32_board.sprite_buffer ^= 1;
		memcpy(s32_board.sprite_control_latched, s32_board.sprite_control, sizeof(s32_board.sprite_control_latched));
		s32_board.sprite_lists++;
	}
	s32_board.sprite_control[0] = 0;
	video_layer_show();    /* (the sprite list, as the game left it, for the sprite chip) */
	if (s32_board.sprites_due)
		s32_board.sprites_due(erase, draw);
}

/* ---- setup ---- */

void s32_reset(void)
{
	memset(s32_board.irq_control, 0xff, sizeof(s32_board.irq_control));
	s32_board.timer_deadline[0] = s32_board.timer_deadline[1] = 0;
	update_next_timer();
	s32_io_reset();
	s32_board.comm_cn = s32_board.comm_fg = 0;
	update_irq();
}

void s32_init(const uint8_t *program)
{
	void (*irq_changed)(bool) = s32_board.irq_changed;
	void (*controls_update)(void) = s32_board.controls_update;
	void (*log)(const char *) = s32_board.log;
	void (*frame_shown)(void) = s32_board.frame_shown;
	void (*sprites_due)(bool, bool) = s32_board.sprites_due;
	void (*time_passes)(uint64_t) = s32_board.time_passes;
	void (*sound_requested)(void) = s32_board.sound_requested;
	void (*sound_reset_changed)(bool) = s32_board.sound_reset_changed;
	const uint8_t *sound_rom = s32_board.sound_rom;
	const bool frame_timing = s32_board.frame_timing;
	const uint8_t *(*program_at)(uint32_t) = s32_board.program_at;
	/* the work RAM: the world a program keeps its state in (the decompiled game's), or the board's own */
	static uint8_t own_work_ram[S32_WORK_RAM_SIZE];
	uint8_t *work_ram = s32_board.work_ram ? s32_board.work_ram : own_work_ram;
	/* the RAM the sound program shares and the link board's memory: the layers' of the decompiled game, or the board's */
	static uint8_t own_shared_ram[S32_SHARED_RAM_SIZE], own_comm_ram[S32_COMM_RAM_SIZE];
	uint8_t *shared_ram = s32_board.shared_ram ? s32_board.shared_ram : own_shared_ram;
	uint8_t *comm_ram = s32_board.comm_ram ? s32_board.comm_ram : own_comm_ram;

	/* callbacks, the sound's data, the timing and where those memories are survive; everything
	   else starts from power-on, the memories' contents too. A saved EEPROM is loaded after this. */
	memset(&s32_board, 0, sizeof(s32_board));
	s32_board.irq_changed = irq_changed;
	s32_board.controls_update = controls_update;
	s32_board.log = log;
	s32_board.frame_shown = frame_shown;
	s32_board.sprites_due = sprites_due;
	s32_board.time_passes = time_passes;
	s32_board.sound_requested = sound_requested;
	s32_board.sound_reset_changed = sound_reset_changed;
	s32_board.sound_rom = sound_rom;
	s32_board.frame_timing = frame_timing;
	s32_board.program = program;
	s32_board.program_at = program_at;
	s32_board.work_ram = work_ram;
	memset(work_ram, 0, S32_WORK_RAM_SIZE);
	s32_order_bytes(work_ram, S32_WORK_RAM_SIZE);
	s32_board.shared_ram = shared_ram;
	memset(shared_ram, 0, S32_SHARED_RAM_SIZE);
	s32_order_bytes(shared_ram, S32_SHARED_RAM_SIZE);
	s32_board.comm_ram = comm_ram;
	memset(comm_ram, 0, S32_COMM_RAM_SIZE);
	memset(s32_board.eeprom.data, 0xff, sizeof(s32_board.eeprom.data));

	/* power-on contents, as in MAME's video start */
	store16(&s32_board.video_ram[0x1ff00], 0x8000, 0xffff);
	video_layer_start();    /* (the layer from the board's power-on contents) */
	memset(s32_board.mixer, 0xff, sizeof(s32_board.mixer));
	s32_board.sprite_buffer = 1;
	s32_board.random_state = 0x9d14abd7;
	for (int chip = 0; chip < 2; chip++)
	{
		s32_board.input.port_a[chip] = s32_board.input.port_b[chip] = s32_board.input.port_c[chip] = 0xff;
		s32_board.input.port_e[chip] = s32_board.input.port_f[chip] = 0xff;
	}
	/* the wheels at the centre, the pedals up */
	s32_board.input.analog[0] = s32_board.input.analog[3] = 0x80;
	s32_reset();
}
