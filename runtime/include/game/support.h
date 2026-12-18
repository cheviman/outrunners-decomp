/**
 *    Name:        support.h
 *    Description: what the decompiled game program uses besides memory: the processor status, the frame
 *                 loop and its interrupts, calls by address, the V60's string and bit-string moves
 *                 and searches, and the screen's edges
 *    Version:     0.1.0
 *    Created:     11-10-2026
 *    Modified:    25-11-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    Behavior follows MAME's V60 core (src/devices/cpu/v60, Farfetch'd, R. Belmont) where the program
 *    leans on the processor: its status word, interrupt entry and exit, MOVCU/MOVCFU/MOVCD,
 *    MOVBSD/MOVBSU and SCH0BSU/SCH1BSU. The condition flags are variables of the decompiled functions;
 *    'psw' keeps the rest.
 */
#ifndef GAME_SUPPORT_H
#define GAME_SUPPORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "game/assets.h"
#include "s32/bus.h"
#include "s32/machine.h"
#include "s32/program.h"
#include "video/layer.h"
#include "v60/arith.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The game's state is its work RAM, laid out as the original program had it, so it compares byte for byte
   with the original's: ram.h's struct game (written by tools/decompile.py), which the code reaches through
   game (game->game_frame_count) and runtime/src/game.c keeps, the board reading the same bytes. A place the
   code works out by its address is the byte there (ram()). The V60 is little endian and lets a halfword or
   word sit at any address; the C reads one the program keeps at an address that is not a multiple of its
   width through a type that says so (unaligned_int16, below), and the build turns strict aliasing off for
   this code. On another processor the work RAM holds each value in that processor's order at the width the code
   reaches it, and the board's memories as s32/machine.h says. */
struct game;
extern struct game *game;
/* the game's variables the code reaches only by name, and the host parts of its records, in the host's memory
   (ram.h's struct world): cleared with the work RAM; the state's hash reads them there */
struct world;
extern struct world *world;
void world_clear(void);
/* struct world for the state's hash (runtime/src/game.c, written by tools/decompile.py beside struct world): its
   variables by value (each one's place, the width of one value and how many), and from world_links_start to its
   end the host parts, pointer-sized slots of links (and the few values of the host's own records) */
struct world_value
{
	uint32_t place;
	uint8_t width;
	uint16_t count;
};
extern const struct world_value world_values[];
extern const size_t world_values_count;
extern const size_t world_links_start;
extern const size_t world_size;
/* Functions that stop the game: the C compiler knows they do not come back */
#if defined(_MSC_VER)
#define GAME_NORETURN __declspec(noreturn)
#else
#define GAME_NORETURN _Noreturn
#endif

/* Values the program keeps at addresses that are not a multiple of their width and reads there whole (a list
   of halfwords at an odd address in the middle of a table's piece: symbols.txt's "elements ... unaligned"):
   their types with an alignment of 1, which a processor that takes a halfword or a word only at an address
   of its width (the Saturn's SH-2) reads a byte at a time. MSVC's targets (x86, x64, ARM64) take any value
   at any address. */
#if defined(__GNUC__) || defined(__clang__)
typedef int16_t unaligned_int16 __attribute__((aligned(1)));
typedef uint16_t unaligned_uint16 __attribute__((aligned(1)));
typedef int32_t unaligned_int32 __attribute__((aligned(1)));
typedef uint32_t unaligned_uint32 __attribute__((aligned(1)));
#else
typedef int16_t unaligned_int16;
typedef uint16_t unaligned_uint16;
typedef int32_t unaligned_int32;
typedef uint32_t unaligned_uint32;
#endif

/* a structure pointer that is not in work RAM: 0, no place (NULL, which address_of takes back to 0); in
   the program ROM (a link left at 0 in an object a scenario crafted), the bus reads the ROM there and drops
   writes, so it gets a copy of the ROM to read and write; anywhere else the program stops */
uint8_t *ram_outside(uint32_t address);

static inline uint8_t *ram(uint32_t address)
{
	if ((address & 0xf00000) != 0x200000)
		return ram_outside(address);
	return &((uint8_t *)game)[address & 0x1ffff];
}

/* The address the original holds for the place a pointer the C keeps points at: in the game's state, its
   work RAM address; in a memory of the board, its address there; in a copy of the ROM ram_outside made,
   the address it copied from; none (NULL), 0. And the pointer the C keeps where the original holds an
   address: a place of the game's state or of the board's plain memories, a copy of the ROM, none for 0 */
uint32_t address_outside(const void *pointer);
void *pointer_to(uint32_t address);

/* The same for a pointer the C keeps into the program's data, which nothing writes through: the piece of
   the program's data at a ROM address, read in place */
const void *rom_pointer(uint32_t address);

/* The same, or none where the address is no place of the program's data: a value that is no link into it
   (the pattern the test mode's memory test writes over a record's link) */
const void *rom_pointer_if_any(uint32_t address);

/* The place of the program's data or of the game's state at an address, or none where it is no place of
   either: a link that may lead to both (a queue's, whose bytes may hold a value that is no link) */
const void *place_if_any(uint32_t address);

/* A record of a table of the program's data a number of bytes into it that is not whole records: the
   original's index counts in pieces of a record (a piece's sprite counts the size steps' records of 12 bytes
   in fours, a place's number the place texts' records of 6 in twos) */
static inline const void *record_at(const void *table, uint32_t bytes)
{
	return (const uint8_t *)table + bytes;
}

static inline uint32_t address_of(const void *pointer)
{
	const uintptr_t offset = (uintptr_t)pointer - (uintptr_t)game;
	if (offset < 0x20000u)
		return 0x200000u + (uint32_t)offset;
	return address_outside(pointer);
}

#define RAM8(address)   (*(uint8_t *)ram(address))
#define RAM16(address)  (*(uint16_t *)ram(address))
#define RAM32(address)  (*(uint32_t *)ram(address))
#define RAM8S(address)  (*(int8_t *)ram(address))
#define RAM16S(address) (*(int16_t *)ram(address))
#define RAM32S(address) (*(int32_t *)ram(address))

/* The game's data (game/assets.h): its tables by name, NAME[i]; through an address the game holds,
   data_at(address), which stops the program where no piece of the data is (data_outside). A pointer the
   code sets to its data can hold a work RAM address instead (a list the game was poked to read from RAM):
   the read goes there, as the bus would send it */
GAME_NORETURN void data_outside(uint32_t address);

/* The board's memories the code uses as plain memory (symbols.txt "struct NAME SIZE board", "elements NAME TYPE
   board"), as the bus has them: the video RAM (0x300000), the sprite RAM (0x400000) and the RAM the sound
   program shares (0x700000); a pointer into one of them that the game points at the work RAM or the
   program's chips instead reads those, as the bus does (the road rows' last sprites: the sprite list,
   the one being put together in the work RAM, or 0x100000 when there are none). A structure of the
   board's anywhere else stops the program */
GAME_NORETURN void board_outside(uint32_t address);

/* the stop for a place no host part is for (world.c's accessors and clears, memory.HOST_FILES): it tells the place
   by the game's state, as an offset into struct game, or by its pointer where it is outside it */
GAME_NORETURN void host_outside(const void *place);

/* host_clear's stop (the generated C's, memory.HOST_WRITES): a clear of the state's bytes that covers a variable
   or a host part's member of struct world's in part, which the C has no way to clear */
GAME_NORETURN void host_cleared_in_part(const void *place);

static inline uint8_t *board(uint32_t address)
{
	switch ((address >> 20) & 0xf)
	{
	case 0x0:
	case 0x1:
		return (uint8_t *)data_at(address);
	case 0x2:
		return ram(address);
	case 0x3:
		return &video_layer.video_ram[address & (S32_VIDEO_RAM_SIZE - 1)];    /* (the video layer's: video/layer.h) */
	case 0x4:
		return &video_layer.sprite_ram[address & (S32_SPRITE_RAM_SIZE - 1)];
	case 0x7:
		return &s32_board.shared_ram[address & (S32_SHARED_RAM_SIZE - 1)];
	default:
		board_outside(address);
	}
}

/* a byte of one: the video RAM and the sprite RAM are 16-bit words in the host's order, where the byte at an
   address is at S32_BYTE_LANE in its word (s32/machine.h); the RAM the sound program shares keeps each byte at
   its address */
static inline uint8_t *board_byte(uint32_t address)
{
	const uint32_t memory = (address >> 20) & 0xf;
	return board(memory == 0x3 || memory == 0x4 ? address ^ S32_BYTE_LANE : address);
}

#ifdef S32_MEMORY_CENSUS
/* (the census, s32/bus.h: each place of the board's memories the code works out, counted by its file and line as a
   "place", its bits 0: read or written, the census does not tell) */
static inline uint8_t *board_at(uint32_t address, const char *file, int line)
{
	s32_memory_census(address, 0, 2, file, line);
	return board(address);
}

static inline uint8_t *board_byte_at(uint32_t address, const char *file, int line)
{
	s32_memory_census(address, 0, 2, file, line);
	return board_byte(address);
}

#define board(address) board_at((address), __FILE__, __LINE__)
#define board_byte(address) board_byte_at((address), __FILE__, __LINE__)
#endif

/* A 16-bit word of the video RAM or the sprite RAM as its two bytes, the V70's even one and its odd one, in the
   order the host keeps them (S32_BYTE_LANE): how ram.h's areas of those memories lay out a variable of a byte */
#if S32_BYTE_LANE
#define BYTE_LANES(even, odd) odd even
#else
#define BYTE_LANES(even, odd) even odd
#endif

/* the board's variables in those memories (the "io" lines of symbols.txt there): lvalues, as the work RAM's */
#define BOARD8(address)   (*(uint8_t *)board_byte(address))
#define BOARD16(address)  (*(uint16_t *)board(address))
#define BOARD32(address)  (*(uint32_t *)board(address))
#define BOARD8S(address)  (*(int8_t *)board_byte(address))
#define BOARD16S(address) (*(int16_t *)board(address))
#define BOARD32S(address) (*(int32_t *)board(address))

/* A register of a device of the board (the I/O chips, the interrupt controller, the link board, the
   palettes and mixers...), by its name: the bus hands it the read or the write */
#define io_read8(address)          mem_read8(address)
#define io_read16(address)         mem_read16(address)
#define io_read32(address)         mem_read32(address)
#define io_write8(address, data)   mem_write8(address, data)
#define io_write16(address, data)  mem_write16(address, data)
#define io_write32(address, data)  mem_write32(address, data)

/* A register of a device of the board by its number (ram.h's enum board_register): the address each is at is
   projection.c's (board_register_addresses), the only place it is; the bus hands it the read or the write */
extern const uint32_t board_register_addresses[];
#define device_address(name)       board_register_addresses[name]
#define device_read8(name)         mem_read8(device_address(name))
#define device_read16(name)        mem_read16(device_address(name))
#define device_read32(name)        mem_read32(device_address(name))
#define device_write8(name, data)  mem_write8(device_address(name), data)
#define device_write16(name, data) mem_write16(device_address(name), data)
#define device_write32(name, data) mem_write32(device_address(name), data)

/* A place in a device of the board (ram.h's enum board_device): its number and its offset, never its address,
   which only projection.c's board_device_windows has. Each device lies in one 64 KB page of the bus and the offset
   is the low halfword of the address, so a place's low byte or halfword is its address's (the memory tests' patterns
   of it), and a place moved within its device, or with its low byte or halfword replaced (IN_PAGE, LINKED), is a
   place in the same device */
#define DEVICE_PLACE(device, offset) (((uint32_t)(device) << 16) | (uint32_t)(offset))
/* the place at the same offset as 'place' in another device (the same colour in the first screen's palette) */
#define PLACE_IN(device, place) DEVICE_PLACE(device, (place) & 0xFFFFu)
/* the place at 'offset' in the device 'place' is in (its low halfword replaced: a colour block's place in the
   screen's palette) */
#define PLACE_AT(place, offset) (((place) & 0xFFFF0000u) | (uint32_t)(offset))
extern const uint32_t board_device_windows[][2];    /* (start, bytes) of each, by its number */
extern const uint32_t board_device_windows_count;
uint32_t device_address_of(uint32_t place);
uint32_t device_place_of(uint32_t address);
/* the same, 0 where there is none (the loader's tables, the projection's fields: memory.DEVICE_FIELDS) */
uint32_t device_address_if_any(uint32_t place);
uint32_t device_place_if_any(uint32_t address);
/* the place of a register of the board, by its number (enum board_register) */
#define register_place(name)          device_place_of(device_address(name))
#define device_read8_at(place)        mem_read8(device_address_of(place))
#define device_read16_at(place)       mem_read16(device_address_of(place))
#define device_read32_at(place)       mem_read32(device_address_of(place))
#define device_write8_at(place, data)  mem_write8(device_address_of(place), data)
#define device_write16_at(place, data) mem_write16(device_address_of(place), data)
#define device_write32_at(place, data) mem_write32(device_address_of(place), data)

#define DATA8(address)  (*(const uint8_t *)data_at(address))
#define DATA16(address) (*(const uint16_t *)data_at(address))
#define DATA32(address) (*(const uint32_t *)data_at(address))
#define DATA8S(address)  (*(const int8_t *)data_at(address))
#define DATA16S(address) (*(const int16_t *)data_at(address))
#define DATA32S(address) (*(const int32_t *)data_at(address))

/* A table read with another width than its elements': 'offset' bytes into it */
#define TABLE8(table, offset)  (*(const uint8_t *)((const uint8_t *)table##_data + (offset)))
#define TABLE16(table, offset) (*(const uint16_t *)((const uint8_t *)table##_data + (offset)))
#define TABLE32(table, offset) (*(const uint32_t *)((const uint8_t *)table##_data + (offset)))

/* The game links its objects by the low halfword of their addresses: the object 'link' names, in the
   page of work RAM 'base' points into */
#define LINKED(base, link) (((base) & 0xFFFF0000u) | (link))
/* the other way: the link the game keeps of the record 'p' points at, the low halfword of its address (0 for none) */
#define LOW_LINK(p) ((uint16_t)address_of(p))
/* a place 'offset' bytes on from 'base' in its 64 KB page: the original adds them in 16 bits, which wrap
   there (the ring of the road's segments at screen + 0x2000u) */
#define PAGE_ADD(base, offset) (((base) & 0xFFFF0000u) | (uint16_t)((base) + (offset)))

/* A place in the 256-byte page 'base' points into, 'low' bytes from its start (another port of the I/O chip
   'base' points at) */
#define IN_PAGE(base, low) (((base) & ~0xFFu) | (low))
/* the value of an array of the board's areas (video->text_layer) that the low halfword 'link' of its address
   names in the array's 64 KB page: the links into the array the program's data keep */
#define ARRAY_LINK(array, link) \
	(&(array)[(uint16_t)((uint16_t)(link) - (uint16_t)address_of(array)) / sizeof *(array)])
/* the other way: the low halfword of the address of the value 'p' points at in an array of the board's areas, the
   link the program's data keep for it (ARRAY_LINK(array, LINK_OF(array, p)) == p) */
#define LINK_OF(array, p) \
	((uint16_t)(address_of(array) + (uint32_t)((p) - (array)) * sizeof *(array)))

/* the board's memories (addresses the code computes into them) */
#define WORK_RAM          0x200000u
#define PLAYER_BLOCK(number) (0x208400u + ((number) - 1u) * 0x200u)    /* players 1-3: struct player */
#define VIDEO_RAM         0x300000u
#define TEXT_LAYER        0x31F000u    /* the text layer: 64 x 32 cells of a halfword (MAME segas32_v) */
/* a cell of the text layer by its column and row, its number in video->text_layer (64 a row) */
#define TEXT_CELL(column, row) ((row) * 64u + (column))
/* a word of the sprite RAM by its entry (16 bytes, 8 words a sprite: MAME segas32_v), its number in sprites->words */
#define SPRITE_WORD(entry, word) ((entry) * 8u + (word))
/* the sprite RAM's entries the program names: entries 2 and 3 jump to screen 1's and screen 2's lists; each screen
   has two list buffers, the frames take them in turn, each with its halfway copy 0x300 entries on */
enum sprite_entry_number    /* (its numbers; struct sprite_entry, ram.h, is an entry itself) */
{
	SPRITE_SCREEN_1_JUMP = 2,
	SPRITE_SCREEN_2_JUMP = 3,
	SPRITE_LIST_1_A = 0x400,
	SPRITE_LIST_1_A_HALFWAY = 0x700,
	SPRITE_LIST_1_B = 0xA00,
	SPRITE_LIST_1_B_HALFWAY = 0xD00,
	SPRITE_LIST_2_A = 0x1400,
	SPRITE_LIST_2_A_HALFWAY = 0x1700,
	SPRITE_LIST_2_B = 0x1A00,
	SPRITE_LIST_2_B_HALFWAY = 0x1D00,
	SPRITE_HALFWAY = 0x300    /* how far on a list's halfway copy is: an entry's copy is this many entries on */
};
#define SPRITE_RAM        0x400000u
#define SPRITE_CONTROL    0x500000u
#define PALETTE_RAM       0x600000u
#define MIXER_REGISTERS   0x610000u
#define SOUND_RAM         0x700000u
#define IO_PORTS          0xC00000u
#define INTERRUPT_CONTROL 0xD00000u
#define RANDOM_GENERATOR  0xD80000u

/* A variable read with another width than its own, or a part of one */
#define AS8(variable)  (*(uint8_t *)&(variable))
#define AS16(variable) (*(uint16_t *)&(variable))
#define AS32(variable) (*(uint32_t *)&(variable))
#define AT8(variable, offset)  (*(uint8_t *)((uint8_t *)&(variable) + (offset)))
#define AT16(variable, offset) (*(uint16_t *)((uint8_t *)&(variable) + (offset)))
#define AT32(variable, offset) (*(uint32_t *)((uint8_t *)&(variable) + (offset)))

/* Processor status word: interrupt enable (bit 18), stacks and levels; the flags (bits 0-3) are local
   variables of the code, merged in when the program reads the whole word */
extern uint32_t psw;

#define PSW_INTERRUPTS (1u << 18)    /* maskable interrupts enabled */

uint32_t psw_read(uint32_t z, uint32_t s, uint32_t ov, uint32_t cy);
void psw_write(uint32_t value);
uint32_t psw_update(uint32_t current, uint32_t value, uint32_t mask);   /* UPDPSW; gives the new word */

/* The program turns the interrupts off around what they must not cut in on (the EEPROM, the protection) */
static inline void interrupts_off(void)
{
	psw_update(psw, 0, PSW_INTERRUPTS);
}

static inline void interrupts_on(void)
{
	psw_update(psw, PSW_INTERRUPTS, PSW_INTERRUPTS);
}

/* Arithmetic the code does with values it computes, the way the game's processor does it:
   - a division by 0 leaves the dividend as it was, and so does the one quotient that does not fit (the
     lowest number divided by -1); by a constant the C divides with / and %;
   - a shift or rotation by a computed count takes the count's low byte as signed: left when positive,
     right when negative; 'bits' is the width of the value */
static inline uint32_t divide_s8(uint32_t a, uint32_t b) { return v60_div_value8(a, b); }
static inline uint32_t divide_s16(uint32_t a, uint32_t b) { return v60_div_value16(a, b); }
static inline uint32_t divide_s32(uint32_t a, uint32_t b) { return v60_div_value32(a, b); }
static inline uint32_t divide_u8(uint32_t a, uint32_t b) { return v60_divu_value8(a, b); }
static inline uint32_t divide_u16(uint32_t a, uint32_t b) { return v60_divu_value16(a, b); }
static inline uint32_t divide_u32(uint32_t a, uint32_t b) { return v60_divu_value32(a, b); }
static inline uint32_t remainder_s8(uint32_t a, uint32_t b) { return v60_rem_value8(a, b); }
static inline uint32_t remainder_s16(uint32_t a, uint32_t b) { return v60_rem_value16(a, b); }
static inline uint32_t remainder_s32(uint32_t a, uint32_t b) { return v60_rem_value32(a, b); }
static inline uint32_t remainder_u8(uint32_t a, uint32_t b) { return v60_remu_value8(a, b); }
static inline uint32_t remainder_u16(uint32_t a, uint32_t b) { return v60_remu_value16(a, b); }
static inline uint32_t remainder_u32(uint32_t a, uint32_t b) { return v60_remu_value32(a, b); }
static inline uint32_t shift_by(uint32_t value, uint32_t count, int bits) { return v60_shl_value(value, count, bits); }
static inline uint32_t shift_signed_by(uint32_t value, uint32_t count, int bits) { return v60_sha_value(value, count, bits); }
static inline uint32_t rotate_by(uint32_t value, uint32_t count, int bits) { return v60_rot_value(value, count, bits); }
static inline uint32_t rotate_with_carry_by(uint32_t value, uint32_t count, uint32_t carry, int bits)
{
	return v60_rotc_value(value, count, carry, bits);
}
static inline uint32_t byte_swap32(uint32_t value) { return v60_byte_swap(value); }

/* LDPR: the privileged registers, and the one that says where the interrupts' handlers are (the system base
   register): the table of them, by vector, as functions' numbers (enum game_function). An interrupt's vector is
   0x40 + the byte that its controller gives, so the table has 0x140 */
void load_privileged(uint32_t number, uint32_t value);
void set_interrupt_table(const uint32_t *handlers);

/* The frame loop: while the program waits for a frame (polling the byte of the state 'frame_ready', which an
   interrupt sets), the board runs its next event; then the program takes the interrupts that event raised; when
   the wait is over, a frame is done */
void frame_wait(const uint8_t *frame_ready);
void take_interrupts(void);
void frame_end(void);

/* The game's two tasks: the VBLANK handler asks for the other one (03F5FC), and the runtime takes it up
   when the handler is done, as the V70 returns into it. Each task keeps its own copy of the registers the
   whole program shares (game_context, written by tools/decompile.py) */
void swap_tasks(void);
/* The task the swap takes up next at a frame of its own (a new one: boot's second task, again after the test mode)
   runs 'start', which tools/decompile.py writes from the task's first frame (memory.TASK_START_FRAMES: the registers
   the whole program shares, then the task's function), with the interrupts on as that frame has them */
void task_start(void (*start)(void));
typedef struct
{
	void *variable;     /* the C's global for it */
	uint8_t pointer;    /* a pointer into the game's state, where the original holds its address; else a
	                       32-bit number */
} game_register;
extern const game_register game_context[];
extern const uint8_t game_context_registers[];  /* the V70 register each one is */
extern const size_t game_context_count;

/* HALT: the V60 stops until an interrupt comes. MAME's core goes on with the next instruction at once,
   and so does the game here (the program's only halts start int_default and int_vector_02, the handlers
   of the interrupts it does not expect, where two checks for states that should not happen jump too:
   build_sprite_list's and delete_object_and_children's) */
static inline void halt(void)
{
}

/* Calls through addresses the program keeps in memory (object handlers, interrupt hooks) */
typedef struct game_code_entry
{
	uint32_t address;
	void (*function)(void);
} game_code_entry;

/* The arrays of the board's areas the loader's descriptors (table.c) name by number (enum board_array, ram.h;
   memory.BOARD_ARRAY_NUMBERS): their first and last values' addresses and the bytes of a value, kept on the board's
   side (src/projection.c). A descriptor's number is below 0x10000, which no page of the board's memories is */
typedef struct game_board_array
{
	uint32_t first, last;
	uint32_t step;
} game_board_array;

extern const game_board_array game_board_arrays[];

extern const game_code_entry game_code[];      /* sorted by address; written by tools/decompile.py */
extern const size_t game_code_count;
void game_entry(void);                          /* the code at the reset vector */

void call_code(uint32_t address);
/* ... and through slots that hold a function's number (a game with memory.CODE_FIELDS): game_functions[number],
   0 and past the table refused */
extern void (*const game_functions[])(void);    /* written by tools/decompile.py (table.c) */
extern const size_t game_function_count;
void call_function(uint32_t number);
GAME_NORETURN void unknown_code(uint32_t address);    /* a jump or call to an address no code was found at */
/* the default of a switch on a jump table's index: the original checks nothing, and an index past the table
   would jump to 'address', which no case handles */
GAME_NORETURN void invalid_jump(uint32_t address);
GAME_NORETURN void invalid_operand(uint32_t address); /* an instruction the V60 cannot run (code the game never calls) */

/* With tools/decompile.py --trace, every function calls game_trace when it starts (the calls go to stderr)
   and every block of code game_trace_block (the V60 addresses of the blocks that ran are written to
   blocks_run.txt when the program ends) */
void game_trace(uint32_t address);
void game_trace_block(uint32_t address);

/* MOVCU / MOVCFU / MOVCD: 'fill' is the fill value (R26); they leave in 'dest_end' and 'source_end'
   (R27, R28) the addresses past the last element moved */
void move_string(uint32_t source, uint32_t source_length, uint32_t dest, uint32_t dest_length, uint32_t element_size,
                 uint32_t fill_rest, uint32_t downward, uint32_t fill, uint32_t *dest_end, uint32_t *source_end);

/* the string moves the game makes most, when nothing reads the end addresses: 'count' elements copied
   from the first one up, or from the last one down (MOVCD), and 'count' elements set to 'value' (which give the
   address past the last one) */
void move_bytes(uint32_t dest, uint32_t source, uint32_t count);
void move_halfwords(uint32_t dest, uint32_t source, uint32_t count);
void move_bytes_backward(uint32_t dest, uint32_t source, uint32_t count);
void move_halfwords_backward(uint32_t dest, uint32_t source, uint32_t count);
uint32_t set_bytes(uint32_t dest, uint32_t count, uint32_t value);
uint32_t set_halfwords(uint32_t dest, uint32_t count, uint32_t value);
/* 'count' values of an array of the board's areas set to 'value' from 'values' up (set_halfwords where the C keeps
   a pointer into the array) */
void fill_halfwords(uint16_t *values, uint32_t count, uint32_t value);

/* The string moves out of the program's data: 'count' values of a table of it, each one written whole where the
   original's bytes of it go. In the work RAM and the RAM the sound program shares it lies in the host's order, as
   the C keeps a value of its width there; into the board's other memories and its devices it goes through the bus.
   From the first value up (copy_table gives the address past the last one), or from the last one down */
uint32_t copy_table_bytes(uint32_t dest, const uint8_t *table, uint32_t count);
uint32_t copy_table_halfwords(uint32_t dest, const uint16_t *table, uint32_t count);
uint32_t copy_table_signed_halfwords(uint32_t dest, const int16_t *table, uint32_t count);
uint32_t copy_table_words(uint32_t dest, const uint32_t *table, uint32_t count);
void copy_table_backward(uint32_t dest, const uint16_t *table, uint32_t count);
#define copy_table(dest, table, count) _Generic((table), \
	const uint8_t *: copy_table_bytes, \
	const uint16_t *: copy_table_halfwords, \
	const int16_t *: copy_table_signed_halfwords, \
	const uint32_t *: copy_table_words)((dest), (table), (count))
/* copy_table into an array of bytes of a memory the board reaches on the low lane of its halfwords (the link
   board's): each of the table's 'count' halfwords as the bus writes it, its low byte one byte of the array */
void copy_table_low_bytes(uint8_t *values, const void *table, uint32_t count);
/* The fills and the copies out of the program's data into a device's places (DEVICE_PLACE): the helpers above at the
   address of 'place', each giving back the place past its last value, in the same device (place_after) */
uint32_t place_after(uint32_t place, uint32_t end);
#define set_bytes_at(place, count, value)     place_after((place), set_bytes(device_address_of(place), (count), (value)))
#define set_halfwords_at(place, count, value) \
	place_after((place), set_halfwords(device_address_of(place), (count), (value)))
#define copy_table_at(place, table, count)    place_after((place), copy_table(device_address_of(place), (table), (count)))
#define copy_table_backward_at(place, table, count) copy_table_backward(device_address_of(place), (table), (count))
/* the copies into a device's places whose ends nothing reads */
#define move_bytes_at(place, source, count)     move_bytes(device_address_of(place), (source), (count))
#define move_halfwords_at(place, source, count) move_halfwords(device_address_of(place), (source), (count))
#define move_bytes_backward_at(place, source, count) move_bytes_backward(device_address_of(place), (source), (count))
#define move_halfwords_backward_at(place, source, count) \
	move_halfwords_backward(device_address_of(place), (source), (count))
/* the copy of 'count' values of an array the C names (the state's) into a device's places, from 'values' up: each
   value as the C has it, written at its place as the bus writes it (copy_table's) */
#define copy_values_at(place, values, count) ((void)_Generic((values), \
	uint8_t *: copy_table_bytes, \
	uint16_t *: copy_table_halfwords, \
	uint32_t *: copy_table_words)(device_address_of(place), (values), (count)))

/* MOVBSD / MOVBSU: bit strings, the offsets already split into byte address and bit */
void move_bits_down(uint32_t source, uint32_t source_offset, uint32_t dest, uint32_t dest_offset, uint32_t length,
                    uint32_t *dest_end, uint32_t *source_end);
void move_bits_up(uint32_t source, uint32_t source_offset, uint32_t dest, uint32_t dest_offset, uint32_t length,
                  uint32_t *dest_end, uint32_t *source_end);

/* SCH0BSU / SCH1BSU: how many of the 'length' bits up from the bit string's start come before the first
   one equal to 'bit' ('length' when none is); 'work' (R28) is left at the byte of the last bit looked at */
uint32_t search_bits_up(uint32_t address, uint32_t offset, uint32_t length, uint32_t bit, uint32_t *work);
/* SCHCU.B / SKPCU.B: the first of 'length' bytes from 'address' that is (until_equal) or is not 'value';
   its index goes to *index ('length' when there is none) and its address to *found */
void search_bytes(uint32_t address, uint32_t length, uint32_t value, uint32_t until_equal, uint32_t *index,
	uint32_t *found);

/* DIVX / DIVUX into a register pair: the 64-bit dividend is high:low, the quotient goes to low and the
   remainder to high */
void divx_pair(uint32_t divisor, uint32_t *low, uint32_t *high);
void divux_pair(uint32_t divisor, uint32_t *low, uint32_t *high);

/* ---- the screen's edges, as an object's x reads them ----
   The board shows x 0000-013F (SCREEN_LEFT up to SCREEN_RIGHT) for the objects drawn at a screen position (draw
   modes 0 and A: the title's, the backdrops); the race's objects have their x from the screen's middle (the
   sprites' offset, A0, puts their x 0 there: FROM_MIDDLE). An object is put in a little past a side, and taken
   away, no longer drawn or turned back a little past one. The code's numbers for those places are written by the
   edge and how far past it they are (symbols.txt constant lines), so that a port with a wider screen moves them:
   SCREEN_MORE_LEFT and SCREEN_MORE_RIGHT are how much more it shows at each side (a port's console build,
   ORUNNERS_CONSOLE, sets screen_more_left and screen_more_right every frame), 0 on the board. */
#define SCREEN_LEFT  0
#define SCREEN_RIGHT 0x140
#ifdef ORUNNERS_CONSOLE
extern int screen_more_left, screen_more_right;
#define SCREEN_MORE_LEFT  screen_more_left
#define SCREEN_MORE_RIGHT screen_more_right
#else
#define SCREEN_MORE_LEFT  0
#define SCREEN_MORE_RIGHT 0
#endif
/* The x 'margin' past the left edge (to its left) and past the right edge (the first x right of it); a negative
   margin is inside the screen */
#define PAST_LEFT(margin)  (SCREEN_LEFT - SCREEN_MORE_LEFT - (margin))
#define PAST_RIGHT(margin) (SCREEN_RIGHT + SCREEN_MORE_RIGHT + (margin))
/* The screen's x 'x' as the race's objects have it, from the board's middle (A0): its edges are -A0 and A0 */
#define FROM_MIDDLE(x) ((x) - (SCREEN_LEFT + SCREEN_RIGHT) / 2)

#ifdef __cplusplus
}
#endif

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
