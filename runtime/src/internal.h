/**
 *    Name:        internal.h
 *    Description: functions shared between the files of the Multi 32 machine model
 *    Version:     0.1.0
 *    Created:     11-10-2026
 *    Modified:    19-10-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 */
#ifndef S32_INTERNAL_H
#define S32_INTERNAL_H

#include "s32/machine.h"

/* I/O areas at 0xC00000 (chip 0) and 0xC80000 (chip 1), each mirrored every 0x80 bytes: a 315-5296 at
   0x00-0x1F; next to chip 0, the A/D converter at 0x50-0x57 and its input bank at 0x60. 'offset' is
   the byte address inside the 0x80-byte window; devices sit on the low byte lane. */
uint8_t s32_io_read(int chip, uint32_t offset);
void s32_io_write(int chip, uint32_t offset, uint8_t data);
void s32_io_reset(void);

/* The machine's chips by their numbers, with no address: what the bus (machine.c) and the devices' layer (devices.c)
   read and write, a halfword at the even 'offset' in the chip, 'mask' the bytes of it the access is of. The video RAM
   is the video layer's (video/layer.h); S32_CHIP_NONE is where nothing is */
enum s32_chip
{
	S32_CHIP_NONE,
	S32_CHIP_SPRITES,
	S32_CHIP_PALETTE_1,
	S32_CHIP_PALETTE_2,
	S32_CHIP_MIXER_1,
	S32_CHIP_MIXER_2,
	S32_CHIP_LINK,          /* its memory, a byte on the low lane of each halfword; its registers at 0x1000 and 0x1002 */
	S32_CHIP_IO_1,
	S32_CHIP_IO_2,
	S32_CHIP_INTERRUPTS,
	S32_CHIP_RANDOM,
	S32_CHIP_VIDEO_RAM
};
uint16_t s32_chip_read(enum s32_chip chip, uint32_t offset, uint16_t mask);
void s32_chip_write(enum s32_chip chip, uint32_t offset, uint16_t data, uint16_t mask);

void s32_log(const char *format, ...);

#endif
