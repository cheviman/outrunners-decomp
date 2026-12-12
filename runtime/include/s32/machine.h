/**
 *    Name:        machine.h
 *    Description: Sega System Multi 32 board as the OutRunners program sees it: memory map, interrupts,
 *                 timers, I/O
 *    Version:     0.1.0
 *    Created:     11-10-2026
 *    Modified:    02-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    Behavior follows MAME: sega/segas32.cpp, segas32_v.cpp, segas32_m.cpp (Aaron Giles),
 *    sega/315_5296.cpp (hap), sega/s32comm.cpp (Ariane Fugmann), machine/eepromser.cpp and
 *    machine/eeprom.cpp (Aaron Giles), machine/msm6253.cpp (AJR). MAME's terms are in
 *    tools/core/system32/reference/mame/LICENSE.
 *
 *    The Multi 32 is the System 32 for two screens: the same memory map, with a V70 on a 32-bit bus,
 *    twice the work RAM, a palette and a mixer for each screen, two I/O chips and, on OutRunners' board,
 *    an A/D converter for the wheels and pedals. The names keep the family's prefix, s32.
 *
 *    The V70 side is reached through s32_read* / s32_write*: a little-endian bus with 24 address lines.
 *    Its devices sit on the byte lanes MAME's map gives them, so the board takes every access as 16-bit
 *    halves, as on the System 32: a 32-bit access is the two halves in order.
 *
 *    The memories keep their values in the host's order, so that the C reads them as the processor it runs
 *    on holds them: the work RAM and the RAM the sound program shares each value at the width the programs
 *    reach it, as their structures over them say (a byte at its address, a halfword or a word at any
 *    address); the video RAM and the sprite RAM, which the video reads by 16-bit words, as words, as MAME
 *    keeps them, the byte of a word at an even address its low one (at S32_BYTE_LANE in the word), a 32-bit
 *    access the two words in order. On a little-endian processor that is the V70's order, byte for byte.
 *
 *    Time runs one of two ways. With cycle timing the caller advances s32_board.cycles as the CPU runs
 *    and calls the frame events itself (tools/core/system32/reference/s32ref, to follow the real CPU's pace). With
 *    frame timing the program takes no time at all: when it waits for the next frame it calls
 *    s32_wait(), which moves the board to its next event (a timer, the start or end of VBLANK, the
 *    sprite list) and runs it. That is the CPU of a decompiled program, and it never lags.
 */
#ifndef S32_MACHINE_H
#define S32_MACHINE_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* whether the processor this runs on is big-endian, and where the byte at an address of the video RAM or the
   sprite RAM is in its 16-bit word: 0 on a little-endian processor, 1 on a big-endian one */
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#define S32_HOST_BIG_ENDIAN 1
#define S32_BYTE_LANE 1u
#else
#define S32_HOST_BIG_ENDIAN 0
#define S32_BYTE_LANE 0u
#endif

#define S32_CPU_CLOCK        20000000u    /* 40 MHz crystal / 2: the V70 */
#define S32_FRAME_RATE       60
#define S32_LINES_PER_FRAME  262
#define S32_VISIBLE_LINES    224
#define S32_SCREENS          2

#define S32_PROGRAM_SIZE     0x200000
#define S32_WORK_RAM_SIZE    0x20000
#define S32_VIDEO_RAM_SIZE   0x20000
#define S32_SPRITE_RAM_SIZE  0x20000
#define S32_PALETTE_ENTRIES  0x4000       /* a screen's */
#define S32_MIXER_REGISTERS  0x40         /* a screen's */
#define S32_SHARED_RAM_SIZE  0x2000
#define S32_COMM_RAM_SIZE    0x800        /* the link board's memory, on the low byte lanes at 0x800000 */
#define S32_EEPROM_WORDS     64
#define S32_ANALOG_INPUTS    8            /* MAME's ANALOG1-8 */

#define S32_SOUND_ROM_SIZE   0x80000      /* the sound program and its data */

/* Work RAM left out of state comparisons: the V70's stacks, which a decompiled program does not have.
   Boot starts the first task's at 0x21F400; the second task's goes down from 0x21F800 and its interrupt
   frames from 0x220000; where each task's stack pointers wait while the other runs (0x20E000-0x20E007,
   0[R24] and 4[R24]) */
#define S32_STACK_START      0x1f000
#define S32_STACK_END        0x20000
#define S32_TASK_STACKS      0xe000
#define S32_TASK_STACKS_SIZE 8
/* The test mode's work RAM test keeps a copy of the work RAM in the sprite RAM while it checks it, and leaves
   it there: the copy of what is left out above is left out of the sprite RAM too (the game uses those
   places of the sprite RAM for nothing else) */
/* Its sound RAM test does the same with the sound board's RAM (0x700000-0x701FFF to the sprite RAM's
   0x0000-0x1FFF): the copy of the sound program's stack (0xFD00-0xFDFF), which the decompiled one does not
   have either (sound_state_hash leaves it out), is left out of the sprite RAM too */
#define S32_SOUND_STACK_COPY      0x1d00
#define S32_SOUND_STACK_COPY_SIZE 0x100

/* Interrupt controller sources, highest priority first */
enum
{
	S32_IRQ_VBLANK_START,
	S32_IRQ_VBLANK_END,
	S32_IRQ_SOUND,
	S32_IRQ_TIMER0,
	S32_IRQ_TIMER1
};

/* Controls, active low like the board: a cleared bit is a pressed button. [0] is the first I/O chip,
   [1] the second (MAME's _A and _B ports). OutRunners: port A bits 0-1 shift up and down, port B bits
   0-2 the DJ/music, << and >> buttons, of player 1 on [0] and player 2 on [1]; port E bits 0 service,
   1 test, 2 coin, 4 start (coin 1 and start 1 on [0], coin 2 and start 2 on [1]); port F bits 0-3 the
   DIP switches and 4-5 the PCB buttons on [0], 4-5 the second board's buttons on [1], bit 7 the EEPROM
   data line on both */
typedef struct s32_inputs
{
	uint8_t port_a[2];
	uint8_t port_b[2];
	uint8_t port_c[2];
	uint8_t port_e[2];
	uint8_t port_f[2];
	uint8_t analog[S32_ANALOG_INPUTS];   /* ANALOG1-8: player 1's wheel, gas, brake, player 2's wheel,
	                                        two unused, player 2's gas and brake (wheels centre on 0x80) */
} s32_inputs;

/* 93C46 serial EEPROM in 16-bit mode */
typedef struct s32_eeprom
{
	uint16_t data[S32_EEPROM_WORDS];
	int state;
	int command;
	int address;
	int bits;
	uint32_t shift;
	uint32_t command_bits;
	bool cs;
	bool clk;
	bool di;
	bool locked;
	uint64_t busy_until;         /* V70 cycle when the internal write or erase ends */
	bool dirty;                  /* contents changed since the last save */
} s32_eeprom;

typedef struct s32_machine
{
	const uint8_t *program;                        /* V70 program image (2 MB), owned by the caller, or NULL */
	const uint8_t *(*program_at)(uint32_t address);  /* without an image: the bytes at an address of the
	                                                  program's chips (the game's assets: data_at) */
	uint8_t *work_ram;                              /* S32_WORK_RAM_SIZE bytes: the state of the world the
	                                                  program runs (the game's, runtime/src/game.c), or the
	                                                  board's own; s32_init keeps it and clears it */
	uint8_t video_ram[S32_VIDEO_RAM_SIZE];          /* 16-bit words, little endian */
	uint8_t sprite_ram[S32_SPRITE_RAM_SIZE];        /* 16-bit words, little endian */
	uint16_t palette[S32_SCREENS][S32_PALETTE_ENTRIES];    /* stored as xBBBBBGGGGGRRRRR */
	uint16_t mixer[S32_SCREENS][S32_MIXER_REGISTERS];
	uint8_t shared_ram[S32_SHARED_RAM_SIZE];        /* shared with the sound program */

	uint8_t sprite_control[8];
	uint8_t sprite_control_latched[8];
	uint8_t sprite_buffer;                          /* bit read back at 0x500000 */
	int sprite_render_count;
	uint32_t sprite_lists;                          /* sprite lists sent to the renderer so far */

	uint8_t irq_control[16];
	uint64_t timer_deadline[2];                     /* cycle when timer 0/1 fires; 0 = stopped */
	uint64_t next_timer;                            /* earliest timer deadline, UINT64_MAX when none */
	uint64_t cycles;                                /* board time, in V70 cycles since reset */
	bool frame_timing;                              /* see the top of this file */
	uint64_t frame;                                 /* frame whose events come next */
	int frame_phase;                                /* frame timing: 0 = VBLANK start next, 1 = its end, 2 = sprites */
	bool reset_wanted;                              /* a script's 'reset': the runner resets the V70 and the board
	                                                   when the frame ends (s32/script.h) */

	uint8_t io_latch[2][8];                         /* the two 315-5296s' ports A-H */
	uint8_t io_direction[2];
	uint8_t io_cnt[2];                              /* bit 1: the chip's screen is on; chip 0's bit 2 lets the
	                                                   sound CPU run */
	uint8_t tilebank_external;                      /* chip 0's port H */
	uint8_t outputs[2][2];                          /* each chip's ports D and G: coin counters, lamps, the wheel
	                                                   motors and the LCD (nothing reads them back) */
	s32_inputs input;
	uint8_t analog_bank;                            /* which pair of inputs the A/D converter's channels 2-3 read */
	uint8_t adc_shift;                              /* the A/D converter's shift register */
	s32_eeprom eeprom;

	uint8_t comm_ram[S32_COMM_RAM_SIZE];            /* the link board: its memory and registers, with no other
	                                                   cabinet on the line */
	uint8_t comm_cn;
	uint8_t comm_fg;

	const uint8_t *sound_rom;                       /* 512 KB, owned by the caller; set after s32_init:
	                                                   the comparison's (tools/sound_reference) */
	const uint8_t *(*sound_at)(uint32_t offset);    /* without sound_rom: the sound program's data at a place
	                                                   of it, NULL where it has none (the game's assets:
	                                                   assets_sound_data) */
	const uint8_t *(*sound_byte_at)(uint32_t offset);    /* a byte of it, a value's low byte first
	                                                   (assets_sound_byte); none, sound_at's */
	int (*sound_offset_of)(const void *pointer, uint32_t *offset);    /* back from sound_at's: the place of
	                                                   the data a pointer into it stands for, 0 where it is in
	                                                   none (assets_sound_offset) */
	const struct sampler_sample *(*sample_at)(unsigned number, unsigned set);    /* a sample by its number in a set
	                                                   (the game's: assets_sample) */
	uint64_t sound_cycles;                          /* when the sound program's events happen (board cycles) */

	uint32_t random_state;
	uint32_t sound_requests;                        /* the game's calls to the sound program */
	uint32_t unmapped_reads;
	uint32_t unmapped_writes;
	uint32_t pc;                                    /* instruction being executed, for diagnostics */

	void (*irq_changed)(bool asserted);             /* interrupt line to the V70 */
	void (*controls_update)(void);                  /* when VBLANK starts, where MAME polls the controls */
	void (*frame_shown)(void);                      /* when VBLANK starts: the video draws the frame (MAME's
	                                                   screen update) from the memories as they are */
	void (*sprites_due)(bool erase, bool draw);     /* when the sprite list goes out, once the board took the
	                                                   commands: erase the shown buffer, and swap the buffers
	                                                   and draw the list (with the controls just latched) */
	void (*time_passes)(uint64_t until);            /* the board's time is about to move on to 'until': the
	                                                   sound board runs up to then */
	void (*sound_requested)(void);                  /* the game calls the sound program through the interrupts */
	void (*sound_reset_changed)(bool held);         /* the first I/O chip's CNT2 output holds the sound program in reset */
	void (*log)(const char *message);
} s32_machine;

extern s32_machine s32_board;

void s32_init(const uint8_t *program);
void s32_reset(void);

uint8_t s32_read8(uint32_t address);
uint16_t s32_read16(uint32_t address);
uint32_t s32_read32(uint32_t address);
void s32_write8(uint32_t address, uint8_t data);
void s32_write16(uint32_t address, uint16_t data);
void s32_write32(uint32_t address, uint32_t data);

void s32_signal_irq(int source);
bool s32_irq_asserted(void);
uint8_t s32_irq_acknowledge(void);

uint64_t s32_next_timer(void);
void s32_run_timers(void);

void s32_vblank_start(void);
void s32_vblank_end(void);
void s32_sprite_update(void);   /* MAME runs it 50 us after the end of VBLANK */

/* Whether a screen is on: the CNT1 output of its I/O chip */
bool s32_display_enabled(int screen);

/* Board time when a frame starts (VBLANK ends) and when one of its lines starts */
uint64_t s32_frame_start(uint64_t frame);
uint64_t s32_line_start(uint64_t frame, int line);

/* Frame timing: the program waits, the board runs its next event (it may raise an interrupt) */
void s32_wait(void);

/* Hash of the state a frame leaves behind: work RAM but the stack, video RAM, sprite RAM, the palettes
   and the mixers (FNV-1a, 64 bits) */
uint64_t s32_state_hash(void);

#ifdef __cplusplus
}
#endif

#endif
