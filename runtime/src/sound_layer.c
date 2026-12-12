/**
 *    Name:        sound_layer.c
 *    Description: the sound layer's events on the game's sampler, and the sound that comes out of it
 *    Version:     0.1.0
 *    Created:     12-12-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    A port with sound hardware of its own puts its own file in place of this one: sound/layer.h says what each event
 *    plays
 */
#include "sound/layer.h"
#include "sound/output.h"
#include "sound/sampler.h"
#include "sound/schedule.h"
#include "sound/support.h"
#include "sound.h"    /* (layer_voices: the voices the program starts with) */

#include <stdio.h>
#include <stdlib.h>

#define SAMPLE_PERIOD 448u          /* board cycles a sample of the sound takes */
#define VOLUME        0.35
#define SAMPLED_VOICES 24u         /* the sampler's voices in layer_voices, the first ones: the synthesizer's follow */
#define SCREENS       2

/* By screen: the voice each thing plays on, and the side its speakers are */
static const uint8_t engine_voices[SCREENS] = { 0x1D, 0x1E };
static const uint8_t tyre_voices[SCREENS] = { 0x1B, 0x1C };
static const sampler_side sides[SCREENS] = { SAMPLER_LEFT, SAMPLER_RIGHT };

/* The sound made and not taken yet: the frame's, then what came after it */
static struct
{
	int32_t *samples;
	size_t count;           /* (left and right: one) */
	size_t room;
	uint64_t first;         /* the number of the first one */
	int16_t *mix;
	size_t mix_room;
	size_t mix_count;
	uint64_t hash;
} output;

/* The events log: with ORUNNERS_SOUND_EVENTS=FILE in the environment, a line for each event: the tick it is in (0
   before the first), the board's cycles since that tick, the frame, the event's name and its arguments. It is what a
   port's own layer gets, in its order */
static struct
{
	FILE *file;
	bool opened;
	unsigned long tick;
	uint64_t tick_time;
} events_log;

static void log_event(const char *name, const unsigned *values, size_t count)
{
	if (!events_log.opened)
	{
		const char *path = getenv("ORUNNERS_SOUND_EVENTS");

		events_log.opened = true;
		if (path && !(events_log.file = fopen(path, "w")))
		{
			fprintf(stderr, "Cannot write the sound's events to %s\n", path);
			exit(3);
		}
	}
	if (!events_log.file)
		return;
	fprintf(events_log.file, "%lu %llu %llu %s", events_log.tick,
	        (unsigned long long)(s32_board.sound_cycles - events_log.tick_time), (unsigned long long)s32_board.frame,
	        name);
	for (size_t index = 1; index < count; index++)
		fprintf(events_log.file, " %X", values[index]);
	fputc('\n', events_log.file);
}

/* An event's line, its arguments' list first (the 0 before them: an event may have none) */
#define EVENT(...) log_event(__func__, (const unsigned[]){ 0, __VA_ARGS__ }, \
                             sizeof((const unsigned[]){ 0, __VA_ARGS__ }) / sizeof(unsigned))

/* ---- the voices ---- */

/* The sound up to the board's 'time' made */
static void play_until(uint64_t time)
{
	const uint64_t due = (time + SAMPLE_PERIOD - 1) / SAMPLE_PERIOD - output.first;

	if (due <= output.count)
		return;
	if (due > output.room)
	{
		output.room = (size_t)due * 2;
		if (!(output.samples = realloc(output.samples, output.room * 2 * sizeof(*output.samples))))
		{
			fprintf(stderr, "No memory for the frame's sound\n");
			exit(3);
		}
	}
	sampler_render(&output.samples[output.count * 2], (size_t)due - output.count);
	output.count = (size_t)due;
}

/* What an event does to the voices starts at its time */
static void begin(void)
{
	play_until(s32_board.sound_cycles);
}

/* The set of the samples each screen's numbers are in, and the number each voice plays (of both screens': screen 2's from
   0x100 on) */
enum { SCREEN_2_NUMBERS = 0x100 };
static uint8_t sets[SCREENS];
static struct
{
	bool chosen;
	uint16_t number;
} playing[SAMPLER_VOICES];

static const sampler_sample *sample_of(uint16_t number)
{
	return s32_board.sample_at(number, sets[number >= SCREEN_2_NUMBERS]);
}

static void choose_sample(uint8_t voice, uint16_t number)
{
	playing[voice].chosen = true;
	playing[voice].number = number;
	sampler_set_sample(voice, sample_of(number));
}

static void choose_sets(uint8_t by_screen)
{
	sets[0] = by_screen & 7u;
	sets[1] = (by_screen >> 3) & 7u;
	/* (a voice that sounds goes on with the same number of the new set) */
	for (unsigned voice = 0; voice < SAMPLER_VOICES; voice++)
		if (playing[voice].chosen)
			sampler_swap_sample(voice, sample_of(playing[voice].number));
}

/* level * volume as a level of the sampler's (0 the loudest), in 8 bits: the lowest is past its step */
static uint8_t attenuation_of(uint8_t level, uint8_t volume)
{
	return (uint8_t)~(level * volume >> 8);
}

/* ... an attenuation of the program's: its bit 0 says the level changes at once, else it glides */
static void set_attenuation(uint8_t voice, uint8_t attenuation)
{
	if (attenuation & 1u)
		sampler_set_level(voice, attenuation >> 1);
	else
		sampler_glide_level(voice, attenuation >> 1);
}

/* ---- the events ---- */

void sound_layer_silence(void)
{
	EVENT();
	begin();
	choose_sets(0x1A);
	for (unsigned index = 0; index < SAMPLED_VOICES; index++)
	{
		const uint8_t voice = layer_voices[index];

		sampler_set_side(voice, SAMPLER_NO_SIDE);
		sampler_stop(voice);
		sampler_glide_level(voice, SAMPLER_BOTTOM_LEVEL);
	}
}

void sample_sets(uint8_t by_screen)
{
	EVENT(by_screen);
	begin();
	choose_sets(by_screen);
}

void sampled_note_on(uint8_t voice, uint8_t screen, uint16_t pitch, uint8_t sample, uint8_t level, uint8_t volume)
{
	EVENT(voice, screen, pitch, sample, level, volume);
	begin();
	sampler_set_pitch(voice, pitch);
	choose_sample(voice, sample + (screen & 1u) * SCREEN_2_NUMBERS);
	sampler_set_level(voice, attenuation_of(level, volume) >> 1);
	sampler_set_side(voice, sides[screen & 1u]);
	sampler_start(voice);
}

void sampled_retune(uint8_t voice, uint16_t pitch)
{
	EVENT(voice, pitch);
	begin();
	sampler_set_pitch(voice, pitch);
}

void sampled_level(uint8_t voice, uint8_t level, uint8_t volume)
{
	EVENT(voice, level, volume);
	begin();
	sampler_glide_level(voice, attenuation_of(level, volume) >> 1);
}

void sampled_vibrato(uint8_t voice, uint8_t speed_and_depth)
{
	EVENT(voice, speed_and_depth);
	begin();
	sampler_vibrato(voice, speed_and_depth);
}

void sampled_note_off(uint8_t voice)
{
	EVENT(voice);
	begin();
	sampler_stop(voice);
}

void engine_start(uint8_t screen)
{
	EVENT(screen);
	begin();
	sampler_set_side(engine_voices[screen & 1u], sides[screen & 1u]);
	sampler_start(engine_voices[screen & 1u]);
}

void engine_sample(uint8_t screen, uint8_t sample)
{
	EVENT(screen, sample);
	begin();
	choose_sample(engine_voices[screen & 1u], sample);
}

void engine_pitch(uint8_t screen, uint16_t pitch, uint8_t attenuation)
{
	const uint8_t voice = engine_voices[screen & 1u];

	EVENT(screen, pitch, attenuation);
	begin();
	sampler_set_pitch(voice, pitch);
	set_attenuation(voice, attenuation);
	sampler_vibrato(voice, sound_random() & 0x3Fu);    /* (the engine's tremor: another each time) */
	sampler_tremolo(voice, 1);
}

void engine_attenuation(uint8_t screen, uint8_t attenuation)
{
	EVENT(screen, attenuation);
	begin();
	set_attenuation(engine_voices[screen & 1u], attenuation);
}

void engine_stop(uint8_t screen)
{
	EVENT(screen);
	begin();
	sampler_stop(engine_voices[screen & 1u]);
}

void tyre_noise_start(uint8_t screen, uint8_t sample, uint8_t pitch, uint8_t attenuation)
{
	const uint8_t voice = tyre_voices[screen & 1u];

	EVENT(screen, sample, pitch, attenuation);
	begin();
	choose_sample(voice, sample);
	set_attenuation(voice, attenuation);
	sampler_set_side(voice, sides[screen & 1u]);
	sampler_set_pitch(voice, (uint16_t)(pitch << 8));
	sampler_start(voice);
}

void tyre_noise_stop(uint8_t screen)
{
	EVENT(screen);
	begin();
	sampler_stop(tyre_voices[screen & 1u]);
}

/* The synthesizer's notes: the arcade's are silent (its only patch has every level at the bottom), and no request of the
   game's plays them */
void synth_note_on(uint8_t voice, uint16_t pitch, uint8_t patch, uint8_t attenuation, uint8_t sides_and_depth)
{
	EVENT(voice, pitch, patch, attenuation, sides_and_depth);
}

void synth_retune(uint8_t voice, uint16_t pitch)
{
	EVENT(voice, pitch);
}

void synth_level(uint8_t voice, uint8_t patch, uint8_t attenuation)
{
	EVENT(voice, patch, attenuation);
}

void synth_modulation(uint8_t voice, uint8_t sides_and_depth)
{
	EVENT(voice, sides_and_depth);
}

void synth_note_off(uint8_t voice)
{
	EVENT(voice);
}

/* ---- what comes out ---- */

static int16_t clamp16(double value)
{
	return (int16_t)(value < -32768.0 ? -32768.0 : (value > 32767.0 ? 32767.0 : value));
}

void sound_end_frame(uint64_t time)
{
	const size_t count = (size_t)((time + SAMPLE_PERIOD - 1) / SAMPLE_PERIOD - output.first);
	uint64_t hash = 0xcbf29ce484222325ull;

	play_until(time);
	if (count > output.mix_room)
	{
		output.mix_room = count * 2;
		if (!(output.mix = realloc(output.mix, output.mix_room * 2 * sizeof(*output.mix))))
		{
			fprintf(stderr, "No memory for the frame's sound\n");
			exit(3);
		}
	}
	for (size_t index = 0; index < count * 2; index++)
	{
		output.mix[index] = clamp16(VOLUME * output.samples[index]);
		for (int shift = 0; shift < 32; shift += 8)    /* (low byte first, on a processor of either order) */
			hash = (hash ^ (uint8_t)((uint32_t)output.samples[index] >> shift)) * 0x100000001b3ull;
	}
	output.mix_count = count;
	output.hash = hash;
	for (size_t index = count * 2; index < output.count * 2; index++)
		output.samples[index - count * 2] = output.samples[index];
	output.count -= count;
	output.first += count;
}

const int16_t *sound_frame_mix(size_t *frames)
{
	if (frames)
		*frames = output.mix_count;
	return output.mix;
}

uint32_t sound_mix_rate(void)
{
	return SAMPLER_RATE;
}

uint64_t sound_frame_hash(void)
{
	return output.hash;
}
