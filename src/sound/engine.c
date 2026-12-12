/**
 *    Name:        engine.c
 *    Description: the engine and tyre noise of each screen's car
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the Z80 sound program decompiled into C by
 *    tools/decompile_sound.py, with the names of sound_symbols.txt.
 */
#include "sound.h"

/* Screen 1's engine (engine_start and the events after it), each main loop pass while
   screen_1_engine_requests is set: revs 0 stop it (when screen_1_engine_state bit 7 says it is on) and
   clear the requests; else it is started first (start_engine), then the requests are done and cleared:
   bit 6 nothing on screen 1, bit 7 the sample (set_engine_sample with screen_1_engine_sample), bit 5 the
   pitch and level for screen_1_engine_revs (set_engine_pitch with screen_1_engine_loudness). */
void update_engine_screen_1(void)
{
	uint8_t engine_revs = 0, engine_state = 0, revs = 0, sample = 0, screen = 0, screen_2 = 0, screen_3 = 0;
	uint16_t revs_and_loudness = 0;
	struct screen_page *screen_page = NULL;

	if (sound->screen_pages[0].engine_requests == 0u)
		return;
	engine_revs = sound->screen_pages[0].engine_revs;
	revs = engine_revs;
	if (engine_revs == 0u)
	{
		engine_state = sound->screen_pages[0].engine_state;
		if (engine_state >> 7 == 0u)
			return;
		sound->screen_pages[0].engine_state = engine_state & 0x7Fu;
		sound->screen_pages[0].engine_requests = 0u;
		engine_stop(0u);
		return;
	}
	engine_state = sound->screen_pages[0].engine_state;
	if (engine_state >> 7 == 0u)
	{
		sound->screen_pages[0].engine_state = engine_state | 0x80u;
		screen = 0u;
		start_engine(screen);
	}
	screen_page = &sound->screen_pages[0];
	if ((sound->screen_pages[0].engine_requests >> 6) & 1u)
		sound->screen_pages[0].engine_requests &= 0xBFu;
	if (screen_page->engine_requests >> 7)
	{
		sound->screen_pages[0].engine_requests &= 0x7Fu;
		sample = sound->screen_pages[0].engine_sample;
		screen_2 = 0u;
		set_engine_sample(screen_2, sample);
	}
	if (((screen_page->engine_requests >> 5) & 1u) != 0u)
	{
		sound->screen_pages[0].engine_requests &= 0xDFu;
		sound->screen_pages[0].engine_requests = sound->screen_pages[0].engine_requests;
		screen_3 = 0u;
		revs_and_loudness = ((uint32_t)revs << 8) | sound->screen_pages[0].engine_loudness;
		set_engine_pitch(revs_and_loudness, screen_3);
		return;
	}
}

/* As update_engine_screen_1 for screen 2; its bit 6 sets the attenuation to screen_2_engine_loudness x
   2. */
void update_engine_screen_2(void)
{
	uint8_t engine_revs = 0, engine_state = 0, revs = 0, sample = 0, screen = 0, screen_2 = 0, screen_3 = 0;
	uint16_t revs_and_loudness = 0;
	struct screen_page *screen_page = NULL;

	if (sound->screen_pages[1].engine_requests == 0u)
		return;
	engine_revs = sound->screen_pages[1].engine_revs;
	revs = engine_revs;
	if (engine_revs == 0u)
	{
		engine_state = sound->screen_pages[1].engine_state;
		if (engine_state >> 7 == 0u)
			return;
		sound->screen_pages[1].engine_state = engine_state & 0x7Fu;
		sound->screen_pages[1].engine_requests = 0u;
		engine_stop(1u);
		return;
	}
	engine_state = sound->screen_pages[1].engine_state;
	if (engine_state >> 7 == 0u)
	{
		sound->screen_pages[1].engine_state = engine_state | 0x80u;
		screen = 1u;
		start_engine(screen);
	}
	screen_page = &sound->screen_pages[1];
	if ((sound->screen_pages[1].engine_requests >> 6) & 1u)
	{
		sound->screen_pages[1].engine_requests &= 0xBFu;
		engine_attenuation(1u, (uint8_t)((uint32_t)sound->screen_pages[1].engine_loudness << 1));
	}
	if (screen_page->engine_requests >> 7)
	{
		screen_page->engine_requests &= 0x7Fu;
		sample = sound->screen_pages[1].engine_sample;
		screen_2 = 1u;
		set_engine_sample(screen_2, sample);
	}
	if (((screen_page->engine_requests >> 5) & 1u) != 0u)
	{
		screen_page->engine_requests &= 0xDFu;
		sound->screen_pages[1].engine_requests = screen_page->engine_requests;
		screen_3 = 1u;
		revs_and_loudness = ((uint32_t)revs << 8) | sound->screen_pages[1].engine_loudness;
		set_engine_pitch(revs_and_loudness, screen_3);
		return;
	}
}

/* Starts the engine's voice, silent until it has a sample. */
void start_engine(uint8_t screen)
{
	engine_start((uint8_t)screen);
}

/* The engine's sound for the revs (high byte of revs_and_loudness): the pitch engine_pitches[revs], with
   a random amount (the refresh register) added where its octave is negative (revs below A2); the level
   engine_levels[revs] - the loudness (low byte). */
void set_engine_pitch(uint16_t revs_and_loudness, uint8_t screen)
{
	uint8_t random_amount = 0, random_sign = 0, refresh_value = 0, revs = 0;
	uint16_t pitch = 0;
	uint16_t event_pitch = 0;

	revs = (uint8_t)(revs_and_loudness >> 8);
	pitch = engine_pitches[revs];
	if ((int8_t)(pitch >> 8) >= 0)
	{
		event_pitch = pitch;
		engine_pitch((uint8_t)screen, event_pitch, (uint8_t)(engine_levels[revs_and_loudness >> 8] - revs_and_loudness));
		return;
	}
	refresh_value = sound_random();
	random_amount = refresh_value;
	if ((int8_t)refresh_value < 0)
		random_sign = 0xFFu;
	else
		random_sign = 0u;
	pitch += ((uint32_t)random_sign << 8) | random_amount;
	event_pitch = pitch;
	engine_pitch((uint8_t)screen, event_pitch, (uint8_t)(engine_levels[revs_and_loudness >> 8] - revs_and_loudness));
}

/* Gives the engine its sample. */
void set_engine_sample(uint8_t screen, uint8_t sample)
{
	engine_sample((uint8_t)screen, sample);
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
			sound_host->engine_sweep_position = &engine_sweep_revs[0x268u];
			sound->engine_sweep_down = 0xFFu;
			return;
		}
		sound_host->engine_sweep_position = engine_sweep_revs;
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
	position = sound_host->engine_sweep_position;
	if (sound->engine_sweep_down != 0u)
		position--;
	else
		position++;
	sound_host->engine_sweep_position = position;
	revs = position[0];
	if (revs != 0u)
	{
		sound->screen_pages[0].engine_revs = revs;
		sound->screen_pages[0].engine_requests = 0x20u;
		return;
	}
	if (sound->engine_sweep_down == 0u)
	{
		sound_host->engine_sweep_position = &engine_sweep_revs[0x268u];
		sound->engine_sweep_down = 0xFFu;
		return;
	}
	sound_host->engine_sweep_position = engine_sweep_revs;
	sound->engine_sweep_down = 0u;
}

/* Screen 1's tyre noise (tyre_noise_start, tyre_noise_stop), each main loop pass: a request
   (screen_1_tyre_noise, 1-8) is taken and cleared: screen_1_tyre_noise_time = the noise's duration and,
   unless its sample plays already (screen_1_tyre_noise_sample), start_tyre_noise; without one, unless
   the noise is off (screen_1_tyre_noise_off), the time counts down by one a pass and at 0 the noise
   stops. */
void update_tyre_noise_screen_1(void)
{
	uint8_t noise_request = 0, screen = 0, tyre_noise_time = 0;
	struct screen_page *page = NULL;
	const struct tyre_noise *noise = NULL;

	noise_request = sound->screen_pages[0].tyre_noise;
	if (noise_request != 0u)
	{
		page = &sound->screen_pages[0];
		noise = &tyre_noises[(int32_t)((noise_request - 1u) & 0x3Fu)];
		sound->screen_pages[0].tyre_noise = 0u;
		sound->screen_pages[0].tyre_noise_time = noise->duration;
		if (noise->sample == sound->screen_pages[0].tyre_noise_sample)
			return;
		screen = 0u;
		start_tyre_noise(screen, page, noise);
		return;
	}
	page = &sound->screen_pages[0];
	if (sound->screen_pages[0].tyre_noise_off != 0u)
		return;
	tyre_noise_time = sound->screen_pages[0].tyre_noise_time;
	if (tyre_noise_time != 0u)
	{
		sound->screen_pages[0].tyre_noise_time = tyre_noise_time - 1u;
		return;
	}
	page->tyre_noise_sample = 0u;
	page->tyre_noise_off = 0xFFu;
	tyre_noise_stop(0u);
}

/* As update_tyre_noise_screen_1 for screen 2. */
void update_tyre_noise_screen_2(void)
{
	uint8_t noise_request = 0, screen = 0, tyre_noise_time = 0;
	struct screen_page *page = NULL;
	const struct tyre_noise *noise = NULL;

	noise_request = sound->screen_pages[1].tyre_noise;
	if (noise_request != 0u)
	{
		page = &sound->screen_pages[1];
		noise = &tyre_noises[(int32_t)((noise_request - 1u) & 0x3Fu)];
		sound->screen_pages[1].tyre_noise = 0u;
		sound->screen_pages[1].tyre_noise_time = noise->duration;
		if (noise->sample == sound->screen_pages[1].tyre_noise_sample)
			return;
		screen = 1u;
		start_tyre_noise(screen, page, noise);
		return;
	}
	page = &sound->screen_pages[1];
	if (sound->screen_pages[1].tyre_noise_off != 0u)
		return;
	tyre_noise_time = sound->screen_pages[1].tyre_noise_time;
	if (tyre_noise_time != 0u)
	{
		sound->screen_pages[1].tyre_noise_time = tyre_noise_time - 1u;
		return;
	}
	page->tyre_noise_sample = 0u;
	page->tyre_noise_off = 0xFFu;
	tyre_noise_stop(1u);
}

/* Starts a tyre noise: the page's tyre_noise_off cleared, the noise's sample (also into
   tyre_noise_sample), level and pitch. */
void start_tyre_noise(uint8_t screen, struct screen_page *page, const struct tyre_noise *noise)
{
	uint8_t sample = 0;
	uint8_t event_sample = 0, event_attenuation = 0;

	page->tyre_noise_off = 0u;
	sample = noise->sample;
	event_sample = sample;
	page->tyre_noise_sample = sample;
	event_attenuation = noise->level;
	tyre_noise_start((uint8_t)screen, event_sample, noise->pitch, event_attenuation);
}
