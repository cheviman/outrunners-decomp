/**
 *    Name:        bus.h
 *    Description: the sound board the original program ran on: its processor's memory and ports, its interrupt
 *                 controller, its chips and their banks
 *    Version:     0.1.0
 *    Created:     12-12-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    For the comparison with the reference alone: the game has none of it.
 */
#ifndef SOUND_REFERENCE_BUS_H
#define SOUND_REFERENCE_BUS_H

#include "s32/machine.h"

#ifdef __cplusplus
extern "C" {
#endif

/* A Z80 and a YM3438 on 32 MHz / 4, a MultiPCM on 40 MHz / 4 */
#define S32_SOUND_CLOCK      8000000u
#define S32_MULTIPCM_CLOCK   10000000u
#define S32_PCM_ROM_SIZE     0x400000     /* the MultiPCM's samples */

/* The interrupt controller's inputs */
enum
{
	S32_SOUND_IRQ_FM,           /* the YM3438's timers */
	S32_SOUND_IRQ_V60           /* the V70 writes the interrupt controller's 0x0C-0x0F */
};

/* The chips as the Z80 reaches them: the reference plugs in MAME's, sound_chips.c its own */
typedef struct s32_sound_chips
{
	uint8_t (*fm_read)(int offset);                         /* YM3438, offsets 0-3 */
	void (*fm_write)(int offset, uint8_t data);
	uint8_t (*pcm_read)(int offset);                        /* MultiPCM, offsets 0-0x1FFF of 0xC000 */
	void (*pcm_write)(int offset, uint8_t data);
} s32_sound_chips;

typedef struct s32_sound_bus
{
	const uint8_t *pcm_rom;                         /* 4 MB, owned by the caller */
	uint8_t bank;                                   /* the 8 KB page of the sound ROM at Z80 0xA000 */
	uint8_t pcm_bank;                               /* the MultiPCM's banks: bits 0-2 its 0x100000-0x17FFFF,
	                                                   bits 3-5 its 0x180000-0x1FFFFF, 512 KB pages */
	uint8_t irq_control[4];                         /* the input of vectors 0-2, and the mask */
	uint8_t irq_input;                              /* pending, by vector */
	uint8_t spare;                                  /* the byte at Z80 port 0xF1 */
	s32_sound_chips chips;
	void (*sound_irq_changed)(bool asserted, uint8_t vector);   /* interrupt line to the Z80 */
} s32_sound_bus;

extern s32_sound_bus sound_bus;
#define S32_SOUND_BOARD sound_bus    /* (where the core's reference finds the chips and the interrupt line) */

/* The Z80's memory (the program, the banked page of the sound ROM, the MultiPCM and the shared RAM) and its I/O ports
   (the YM3438, the banks, the interrupt controller) */
uint8_t s32_z80_read(uint16_t address);
void s32_z80_write(uint16_t address, uint8_t data);
uint8_t s32_z80_in(uint8_t port);
void s32_z80_out(uint8_t port, uint8_t data);
void s32_sound_signal_irq(int input);
void s32_sound_clear_irq(int input);
void s32_sound_requested(void);    /* the V70's request (s32_board.sound_requested) */

/* A byte of the MultiPCM's address space (22 bits) through the banks: the chip's sample memory */
uint8_t s32_pcm_sample_read(uint32_t address);

#ifdef __cplusplus
}
#endif

#endif
