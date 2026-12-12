/**
 *    Name:        sound_program.c
 *    Description: the decompiled sound program hooked to the game: when the game's time moves on, its ticks and passes run
 *    Version:     0.1.0
 *    Created:     12-12-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 */
#include "sound/output.h"
#include "sound/schedule.h"
#include "sound/support.h"
#include "s32/byte_order.h"

#include <string.h>

void fill_block(void *place, uint8_t value, size_t count)
{
	memset(place, value, count);
	s32_order_bytes(place, count);
}

void copy_from_data(void *place, const uint8_t *source, uint16_t count)
{
	memcpy(place, source, count);
	s32_order_bytes(place, count);
}

void sound_attach(void)
{
	sound_data_attach();
	s32_board.time_passes = sound_schedule_run;
	s32_board.sound_reset_changed = sound_schedule_hold;
}
