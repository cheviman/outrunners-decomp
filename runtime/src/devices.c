/**
 *    Name:        devices.c
 *    Description: the devices' layer's back-end for the PC: each device's chip of the machine, and how many bytes it has
 *    Version:     0.1.0
 *    Created:     18-12-2026
 *    Modified:    18-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The game reaches a device by its number and an offset in it (devices/layer.h). On the PC each is a chip of the
 *    machine the comparison with the reference runs on (runtime/src/machine.c: s32_chip_read, s32_chip_write), which
 *    takes its offsets and no address of the bus. A port writes its own file in this one's place.
 */
#include "game.h"
#include "internal.h"

/* the chip each device is, where in the chip it starts, and the device's size in bytes */
static const struct
{
	enum s32_chip chip;
	uint32_t start, size;
} devices[DEVICE_COUNT] = {
	[SPRITE_CONTROLLER] = { S32_CHIP_SPRITES, 0u, 0x10u },
	[PALETTE_1] = { S32_CHIP_PALETTE_1, 0u, 0x10000u },
	[PALETTE_2] = { S32_CHIP_PALETTE_2, 0u, 0x10000u },
	[MIXER_1] = { S32_CHIP_MIXER_1, 0u, 0x10000u },
	[MIXER_2] = { S32_CHIP_MIXER_2, 0u, 0x10000u },
	[LINK_MEMORY] = { S32_CHIP_LINK, 0u, 0x1000u },
	[LINK_REGISTERS] = { S32_CHIP_LINK, 0x1000u, 4u },
	[IO_CHIP_1] = { S32_CHIP_IO_1, 0u, 0x80u },
	[IO_CHIP_2] = { S32_CHIP_IO_2, 0u, 0x80u },
	[INTERRUPT_CONTROLLER] = { S32_CHIP_INTERRUPTS, 0u, 0x10u },
	[RANDOM_NUMBERS] = { S32_CHIP_RANDOM, 0u, 0x10u },
	[UNMAPPED_E00000] = { S32_CHIP_NONE, 0u, 0x10u },    /* (where the boot writes and nothing is) */
	[UNMAPPED_E80000] = { S32_CHIP_NONE, 0u, 4u },
	[TILE_PAGES] = { S32_CHIP_VIDEO_RAM, 0u, 0x10000u },
	[TILE_PAGES_HIGH] = { S32_CHIP_VIDEO_RAM, 0x10000u, 0x8000u },
};

/* the chip of 'place' in *chip, and the place's offset in it */
static uint32_t chip_offset(uint32_t place, enum s32_chip *chip)
{
	const uint32_t device = place >> 16, offset = place & 0xFFFFu;

	if (device >= DEVICE_COUNT || offset >= devices[device].size)
		device_outside(place);
	*chip = devices[device].chip;
	return devices[device].start + offset;
}

/* (a chip is read and written by its halfwords, 'mask' the byte or both: a wider or an odd place by halves) */

static uint8_t read8(enum s32_chip chip, uint32_t offset)
{
	return (uint8_t)(offset & 1u ? s32_chip_read(chip, offset - 1u, 0xff00) >> 8 : s32_chip_read(chip, offset, 0x00ff));
}

static uint16_t read16(enum s32_chip chip, uint32_t offset)
{
	if (offset & 1u)
	{
		const uint8_t low = read8(chip, offset);

		return (uint16_t)(low | (read8(chip, offset + 1u) << 8));
	}
	return s32_chip_read(chip, offset, 0xffff);
}

static void write8(enum s32_chip chip, uint32_t offset, uint8_t data)
{
	if (offset & 1u)
		s32_chip_write(chip, offset - 1u, (uint16_t)(data << 8), 0xff00);
	else
		s32_chip_write(chip, offset, data, 0x00ff);
}

static void write16(enum s32_chip chip, uint32_t offset, uint16_t data)
{
	if (offset & 1u)
	{
		write8(chip, offset, (uint8_t)data);
		write8(chip, offset + 1u, (uint8_t)(data >> 8));
	}
	else
		s32_chip_write(chip, offset, data, 0xffff);
}

uint8_t device_read8_at(uint32_t place)
{
	enum s32_chip chip;
	const uint32_t offset = chip_offset(place, &chip);

	return read8(chip, offset);
}

uint16_t device_read16_at(uint32_t place)
{
	enum s32_chip chip;
	const uint32_t offset = chip_offset(place, &chip);

	return read16(chip, offset);
}

uint32_t device_read32_at(uint32_t place)
{
	enum s32_chip chip;
	const uint32_t offset = chip_offset(place, &chip);
	const uint16_t low = read16(chip, offset);

	return low | ((uint32_t)read16(chip, offset + 2u) << 16);
}

void device_write8_at(uint32_t place, uint8_t data)
{
	enum s32_chip chip;
	const uint32_t offset = chip_offset(place, &chip);

	write8(chip, offset, data);
}

void device_write16_at(uint32_t place, uint16_t data)
{
	enum s32_chip chip;
	const uint32_t offset = chip_offset(place, &chip);

	write16(chip, offset, data);
}

void device_write32_at(uint32_t place, uint32_t data)
{
	enum s32_chip chip;
	const uint32_t offset = chip_offset(place, &chip);

	write16(chip, offset, (uint16_t)data);
	write16(chip, offset + 2u, (uint16_t)(data >> 16));
}
