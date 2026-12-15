/**
 *    Name:        engine.c
 *    Description: the engine and tyre noise of each screen's car
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    13-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the sound program decompiled into C by
 *    tools/decompile_sound.py, with the names of sound_symbols.txt.
 */
#include "sound.h"

/* The screen's engine (engine_start and the events after it), each main loop pass while the screen's
   engine_requests is set: revs 0 stop it (when the screen's engine_state bit 7 says it is on) and clear
   the requests; else it is started first (start_engine), then the requests are done and cleared: bit 6
   nothing for screen 0, and for screen 1 the attenuation, its engine_loudness x 2, bit 7 the sample
   (set_engine_sample with the screen's engine_sample), bit 5 the pitch and level for the screen's
   engine_revs (set_engine_pitch with the screen's engine_loudness). */
void update_engine(uint8_t screen)
{
	uint8_t engine_revs = 0, engine_state = 0, revs = 0, sample = 0;

	if (sound_screens[screen].engine_requests == 0u)
		return;
	engine_revs = sound_screens[screen].engine_revs;
	revs = engine_revs;
	if (engine_revs == 0u)
	{
		engine_state = sound_screens[screen].engine_state;
		if (engine_state >> 7 == 0u)
			return;
		sound_screens[screen].engine_state = engine_state & 0x7Fu;
		sound_screens[screen].engine_requests = 0u;
		engine_stop(screen);
		return;
	}
	engine_state = sound_screens[screen].engine_state;
	if (engine_state >> 7 == 0u)
	{
		sound_screens[screen].engine_state = engine_state | 0x80u;
		start_engine(screen);
	}
	if ((sound_screens[screen].engine_requests >> 6) & 1u)
	{
		sound_screens[screen].engine_requests &= 0xBFu;
		if (screen == 1u)
			engine_attenuation(1u, (uint8_t)((uint32_t)sound_screens[1].engine_loudness << 1));
	}
	if (sound_screens[screen].engine_requests >> 7)
	{
		sound_screens[screen].engine_requests &= 0x7Fu;
		sample = sound_screens[screen].engine_sample;
		set_engine_sample(screen, sample);
	}
	if (((sound_screens[screen].engine_requests >> 5) & 1u) != 0u)
	{
		sound_screens[screen].engine_requests &= 0xDFu;
		set_engine_pitch(revs, sound_screens[screen].engine_loudness, screen);
		return;
	}
}

/* Starts the engine's voice, silent until it has a sample. */
void start_engine(uint8_t screen)
{
	engine_start(screen);
}

/* The engine's sound for revs: the pitch engine_pitches[revs], with a random amount (sound_random) added
   where its octave is negative (revs below A2); the level engine_levels[revs] - loudness. */
void set_engine_pitch(uint8_t revs, uint8_t loudness, uint8_t screen)
{
	uint8_t random_value = 0;
	uint16_t pitch = 0;

	pitch = engine_pitches[revs];
	if ((int8_t)(pitch >> 8) >= 0)
	{
		engine_pitch(screen, pitch, (uint8_t)(engine_levels[revs] - loudness));
		return;
	}
	random_value = sound_random();
	pitch += (int8_t)random_value;
	engine_pitch(screen, pitch, (uint8_t)(engine_levels[revs] - loudness));
}

/* Gives the engine its sample. */
void set_engine_sample(uint8_t screen, uint8_t sample)
{
	engine_sample(screen, sample);
}

/* On every timer tick: while engine_sweep_on is set, every 65 ticks screen 1's engine plays the next
   revs of engine_sweep_revs (screen_1_engine_revs with a pitch request), up the table, then back down
   (engine_sweep_down turns at its ends). Nothing sets engine_sweep_on, so in the game it only turns
   engine_sweep_down and the position over every tick. */
void engine_sweep_tick(void)
{
	uint8_t revs = 0, wait_ticks = 0;
	const uint8_t *position = NULL;

	if (sound->engine_sweep_on == 0u)
	{
		if (sound->engine_sweep_down == 0u)
		{
			sound->engine_sweep_position = &engine_sweep_revs[0x268u];
			sound->engine_sweep_down = 0xFFu;
			return;
		}
		sound->engine_sweep_position = engine_sweep_revs;
		sound->engine_sweep_down = 0u;
		return;
	}
	wait_ticks = sound->engine_sweep_wait;
	if (wait_ticks != 0u)
	{
		sound->engine_sweep_wait = wait_ticks - 1u;
		return;
	}
	sound->engine_sweep_wait = 0x40u;
	position = sound->engine_sweep_position;
	if (sound->engine_sweep_down != 0u)
		position--;
	else
		position++;
	sound->engine_sweep_position = position;
	revs = position[0];
	if (revs != 0u)
	{
		sound_screens[0].engine_revs = revs;
		sound_screens[0].engine_requests = 0x20u;
		return;
	}
	if (sound->engine_sweep_down == 0u)
	{
		sound->engine_sweep_position = &engine_sweep_revs[0x268u];
		sound->engine_sweep_down = 0xFFu;
		return;
	}
	sound->engine_sweep_position = engine_sweep_revs;
	sound->engine_sweep_down = 0u;
}

/* The screen's tyre noise (tyre_noise_start, tyre_noise_stop), each main loop pass: a request (the
   screen's tyre_noise, 1-8) is taken and cleared: the screen's tyre_noise_time = the noise's duration
   and, unless its sample plays already (the screen's tyre_noise_sample), start_tyre_noise; without one,
   unless the noise is off (the screen's tyre_noise_off), the time counts down by one a pass and at 0 the
   noise stops. */
void update_tyre_noise(uint8_t screen)
{
	uint8_t noise_request = 0, tyre_noise_time = 0;
	struct sound_screen *page = NULL;
	const struct tyre_noise *noise = NULL;

	noise_request = sound_screens[screen].tyre_noise;
	if (noise_request != 0u)
	{
		page = &sound_screens[screen];
		noise = &tyre_noises[(int32_t)((noise_request - 1u) & 0x3Fu)];
		sound_screens[screen].tyre_noise = 0u;
		sound_screens[screen].tyre_noise_time = noise->duration;
		if (noise->sample == sound_screens[screen].tyre_noise_sample)
			return;
		start_tyre_noise(screen, page, noise);
		return;
	}
	page = &sound_screens[screen];
	if (sound_screens[screen].tyre_noise_off != 0u)
		return;
	tyre_noise_time = sound_screens[screen].tyre_noise_time;
	if (tyre_noise_time != 0u)
	{
		sound_screens[screen].tyre_noise_time = tyre_noise_time - 1u;
		return;
	}
	sound_screens[screen].tyre_noise_sample = 0u;
	sound_screens[screen].tyre_noise_off = 0xFFu;
	tyre_noise_stop(screen);
}

/* Starts a tyre noise: the page's tyre_noise_off cleared, the noise's sample (also into
   tyre_noise_sample), level and pitch. */
void start_tyre_noise(uint8_t screen, struct sound_screen *page, const struct tyre_noise *noise)
{
	uint8_t sample = 0;
	uint8_t event_attenuation = 0;

	page->tyre_noise_off = 0u;
	sample = noise->sample;
	page->tyre_noise_sample = sample;
	event_attenuation = noise->level;
	tyre_noise_start(screen, sample, noise->pitch, event_attenuation);
}
