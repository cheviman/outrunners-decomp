/**
 *    Name:        requests.h
 *    Description: what the game asks the sound for: each screen's music and effects, its car's engine and its tyres
 *    Version:     0.1.0
 *    Created:     12-12-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The game writes here and the sound program takes it as it runs (sound_run): a command or an engine's request is
 *    cleared once taken. The rest of a screen's record is the sound program's own, what it keeps for that screen.
 */
#ifndef SOUND_REQUESTS_H
#define SOUND_REQUESTS_H

#include <stdint.h>

struct sound_screen
{
	/* the game's */
	uint8_t command;             /* the sound to start (sound_commands), 0 none */
	uint8_t second_command;      /* (the game sends some here: the sound program never looks) */
	uint8_t engine_revs;         /* 0 stops the engine */
	uint8_t engine_requests;     /* bit 7 its sample has changed, bit 5 its revs */
	uint8_t engine_sample;
	uint8_t engine_loudness;
	uint8_t tyre_noise;          /* the noise to start (tyre_noises), 0 none */
	uint8_t music_fade;          /* fades the music out, a step every 4 x (this + 1) ticks; 0 does not ask */

	/* the sound program's */
	uint8_t playlist_choice_1;
	uint8_t playlist_choice_2;
	uint8_t player_end_flag;
	uint8_t engine_state;        /* bit 7: it sounds */
	uint8_t tyre_noise_sample;
	uint8_t tyre_noise_time;
	uint8_t tyre_noise_off;
	uint8_t tick_countdown;
	uint8_t midi_write;
	uint8_t midi_count;
};

extern struct sound_screen sound_screens[2];

#endif
