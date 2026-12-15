/**
 *    Name:        game_sound.c
 *    Description: the game's sound opened: its data from the assets, and the game's time, which it runs with
 *    Version:     0.1.0
 *    Created:     12-12-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 */
#include "game/assets.h"
#include "s32/machine.h"
#include "sound/output.h"

void game_sound_open(void)
{
	static const struct sound_source assets = { assets_sound_table, assets_sound_link, assets_sample };

	sound_open(&assets);
	s32_board.time_passes = sound_run;
	s32_board.sound_reset_changed = sound_stop;
}
