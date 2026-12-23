/**
 *    Name:        sampler.c
 *    Description: the game's sampler: 32 voices of looped samples with an envelope, vibrato and tremolo, in stereo
 *    Version:     0.1.1
 *    Created:     12-12-2026
 *    Modified:    23-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    Fixed point, so that it gives the same samples on every machine: positions, levels and gains keep 12 bits below the
 *    unit, the envelope 16. Its curves, times and rounding are the ones measured on the arcade's sound (MAME's
 *    sound/multipcm.cpp and sound/gew.cpp, by Miguel Angel Horna, whose terms are in
 *    tools/core/system32/reference/mame/LICENSE), so that the two play the same: tools/sound_reference compares them.
 */
#include "sound/sampler.h"

#include <math.h>
#include <string.h>

#define UNIT_BITS      12                      /* below the unit: positions, steps, levels, gains */
#define UNIT           (1 << UNIT_BITS)
#define WAVE_BITS      8                       /* ... the vibrato's and tremolo's factors, and their phases */
#define ENVELOPE_BITS  16
#define ENVELOPE_TOP   (0x3FF << ENVELOPE_BITS)
#define ENVELOPE_START ((0x3FF - 0x2A0) << ENVELOPE_BITS)
#define ENVELOPE_AIM   (0x817 << (ENVELOPE_BITS - 1))    /* (past the top: what the attack bends towards) */
#define AT_ONCE        (0x400 << ENVELOPE_BITS)
#define LEVELS         0x80
#define SPEEDS         0x40
#define LEVEL_GLIDE_MS 78.2f

static const float exact_rate = 10000000.0f / 224;    /* samples a second */

typedef enum stage
{
	ATTACK,
	DECAY,
	FADE,
	RELEASE
} stage;

/* A slow wave, which vibrato and tremolo follow */
typedef struct wave
{
	uint16_t phase;
	uint16_t step;
	uint8_t depth;
} wave;

typedef struct voice
{
	const sampler_sample *sample;
	bool playing;
	sampler_side side;
	uint16_t pitch;
	uint32_t step;          /* through the sample, for each one that comes out */
	uint32_t position;
	int32_t previous;       /* the value before the position's */
	uint8_t level;          /* where the level goes */
	int32_t level_now;
	int32_t level_step;
	stage stage;
	int32_t envelope;
	int32_t attack_speed;
	int32_t decay_speed;
	int32_t fade_speed;
	int32_t release_speed;
	uint8_t vibrato_speed;
	wave vibrato;
	wave tremolo;
} voice;

static voice voices[SAMPLER_VOICES];

/* The milliseconds an attack of each speed takes; a decay takes DECAY_TIMES as long */
#define DECAY_TIMES 14.32833
static const double attack_times[SPEEDS] = {
	0,          0,          0,          0,
	6222.95,    4978.37,    4148.66,    3556.01,
	3111.47,    2489.21,    2074.33,    1778.00,
	1555.74,    1244.63,    1037.19,    889.02,
	777.87,     622.31,     518.59,     444.54,
	388.93,     311.16,     259.32,     222.27,
	194.47,     155.60,     129.66,     111.16,
	97.23,      77.82,      64.85,      55.60,
	48.62,      38.91,      32.43,      27.80,
	24.31,      19.46,      16.24,      13.92,
	12.15,      9.75,       8.12,       6.98,
	6.08,       4.90,       4.08,       3.49,
	3.04,       2.49,       2.13,       1.90,
	1.72,       1.41,       1.18,       1.04,
	0.91,       0.73,       0.59,       0.50,
	0.45,       0.45,       0.45,       0.45
};
#define TIMES_RATE 44100.0    /* (the samples a second those times were measured at) */

static const float wave_speeds[8] = { 0.168f, 2.019f, 3.196f, 4.206f, 5.215f, 5.888f, 6.224f, 7.066f };          /* Hz */
static const float vibrato_depths[8] = { 0.0f, 3.378f, 5.065f, 6.750f, 10.114f, 20.170f, 40.180f, 79.307f };    /* cents */
static const float tremolo_depths[8] = { 0.0f, 0.4f, 0.8f, 1.5f, 3.0f, 6.0f, 12.0f, 24.0f };                    /* dB */

static struct
{
	bool made;
	int32_t attack_speeds[SPEEDS];
	int32_t decay_speeds[SPEEDS];
	int32_t level_gains[LEVELS];
	int32_t envelope_gains[0x400];
	int32_t vibrato[8][256];
	int32_t tremolo[8][256];
} tables;

static float decibels(float value)
{
	return powf(10.0f, value / 20.0f);
}

static void make_tables(void)
{
	if (tables.made)
		return;
	tables.made = true;
	for (int speed = 4; speed < SPEEDS; speed++)
	{
		tables.attack_speeds[speed] = (int32_t)((float)AT_ONCE / (float)(attack_times[speed] * TIMES_RATE / 1000.0));
		tables.decay_speeds[speed] =
			(int32_t)((float)AT_ONCE / (float)(attack_times[speed] * DECAY_TIMES * TIMES_RATE / 1000.0));
	}
	tables.attack_speeds[SPEEDS - 1] = AT_ONCE;
	for (int level = 0; level < LEVELS; level++)    /* (a quarter at the loudest: room for voices to add up) */
		tables.level_gains[level] = (int32_t)(UNIT * (decibels((float)level * -24.0f / 64.0f) / 4.0f));
	for (int height = 0; height < 0x400; height++)
		tables.envelope_gains[height] = (int32_t)(UNIT * decibels(-(96.0f - 96.0f * (float)height / 1024.0f)));
	for (int place = 0; place < 256; place++)
	{
		/* a triangle: from the middle up, down to the bottom and back; and from the top down and back */
		const int swing = place < 64 ? place * 2 : place < 128 ? 255 - place * 2 : place < 192 ? 256 - place * 2
			: place * 2 - 511;
		const int dip = place < 128 ? 255 - place * 2 : place * 2 - 256;

		for (int depth = 0; depth < 8; depth++)
		{
			const float cents = vibrato_depths[depth] * (float)swing / 128.0f;

			tables.vibrato[depth][place] = (int32_t)((1 << WAVE_BITS) * powf(2.0f, cents / 1200.0f));
			tables.tremolo[depth][place] =
				(int32_t)((1 << WAVE_BITS) * decibels(-tremolo_depths[depth] * (float)dip / 256.0f));
		}
	}
}

/* ---- what the layer sets ---- */

/* The pitch's octave, -8 to 7 */
static int octave_of(uint16_t pitch)
{
	return (int16_t)pitch >> 12;
}

void sampler_set_pitch(unsigned voice_number, uint16_t pitch)
{
	voice *const to = &voices[voice_number];
	const int octave = octave_of(pitch) - 1;
	const float rate = exact_rate * (1024.0f + (float)((pitch >> 2) & 0x3FF)) / 1024.0f;
	uint32_t step = (uint32_t)(UNIT * rate);

	make_tables();
	to->pitch = pitch;
	step = octave < 0 ? step >> -octave : step << octave;
	to->step = (uint32_t)((float)step / exact_rate);
}

void sampler_set_side(unsigned voice_number, sampler_side side)
{
	voices[voice_number].side = side;
}

static int32_t envelope_speed(const int32_t *speeds, int speed, int faster)
{
	if (speed == 0 || speed == 0xF)
		return speeds[speed ? SPEEDS - 1 : 0];
	speed = speed * 4 + faster;
	return speeds[speed < 0 ? 0 : speed > SPEEDS - 1 ? SPEEDS - 1 : speed];
}

/* The note from its start: the sample's and the envelope's */
static void restart(voice *to)
{
	const sampler_sample *const sample = to->sample;

	to->position = 0;
	to->previous = 0;
	to->level_now = to->level << UNIT_BITS;
	to->stage = ATTACK;
	to->envelope = ENVELOPE_START;
	if (sample)
	{
		const int faster = sample->key_scaling == 0xF ? 0
			: (octave_of(to->pitch) + sample->key_scaling) * 2 + ((to->pitch >> 11) & 1);

		to->attack_speed = envelope_speed(tables.attack_speeds, sample->attack, faster);
		to->decay_speed = envelope_speed(tables.decay_speeds, sample->decay, faster);
		to->fade_speed = envelope_speed(tables.decay_speeds, sample->fade, faster);
		to->release_speed = envelope_speed(tables.decay_speeds, sample->release, faster);
	}
}

void sampler_set_sample(unsigned voice_number, const sampler_sample *sample)
{
	voice *const to = &voices[voice_number];

	to->sample = sample;
	if (!sample)
		return;
	sampler_vibrato(voice_number, sample->vibrato);
	sampler_tremolo(voice_number, sample->tremolo);
	if (to->playing)
		restart(to);
}

void sampler_swap_sample(unsigned voice_number, const sampler_sample *sample)
{
	voices[voice_number].sample = sample;
}

void sampler_glide_level(unsigned voice_number, uint8_t level)
{
	voice *const to = &voices[voice_number];
	const float range = (float)(LEVELS << UNIT_BITS);

	to->level = level;
	to->level_step = (to->level_now >> UNIT_BITS) > level
		? (int32_t)(-range / (LEVEL_GLIDE_MS * 44100.0f / 1000.0f))
		: (int32_t)(range / (LEVEL_GLIDE_MS * 2 * 44100.0f / 1000.0f));
}

void sampler_set_level(unsigned voice_number, uint8_t level)
{
	voices[voice_number].level = level;
	voices[voice_number].level_now = level << UNIT_BITS;
}

static uint16_t wave_step(uint8_t speed)
{
	return (uint16_t)((1 << WAVE_BITS) * (wave_speeds[speed] * 256.0f / exact_rate));
}

void sampler_vibrato(unsigned voice_number, uint8_t speed_and_depth)
{
	voice *const to = &voices[voice_number];

	to->vibrato_speed = (speed_and_depth >> 3) & 7;
	to->vibrato.depth = speed_and_depth & 7;
	if (speed_and_depth)    /* (none at all leaves a tremolo its speed) */
		to->vibrato.step = to->tremolo.step = wave_step(to->vibrato_speed);
}

void sampler_tremolo(unsigned voice_number, uint8_t depth)
{
	voice *const to = &voices[voice_number];

	to->tremolo.depth = depth & 7;
	if (depth)
		to->vibrato.step = to->tremolo.step = wave_step(to->vibrato_speed);
}

void sampler_start(unsigned voice_number)
{
	make_tables();
	voices[voice_number].playing = true;
	restart(&voices[voice_number]);
}

void sampler_stop(unsigned voice_number)
{
	voice *const to = &voices[voice_number];

	if (!to->playing)
		return;
	if (!to->sample || to->sample->release == 0xF)
		to->playing = false;
	else
		to->stage = RELEASE;
}

/* ---- what it plays ---- */

/* A wave's next factor, with 12 bits below the unit */
static int32_t wave_next(wave *from, const int32_t (*factors)[256])
{
	from->phase = (uint16_t)(from->phase + from->step);
	return factors[from->depth][from->phase >> WAVE_BITS] << (UNIT_BITS - WAVE_BITS);
}

/* The envelope's next gain */
static int32_t envelope_next(voice *of)
{
	switch (of->stage)
	{
		case ATTACK:
			of->envelope += (int32_t)(((int64_t)(ENVELOPE_AIM - of->envelope) * of->attack_speed) >> 24);
			if (of->envelope >= ENVELOPE_TOP)
			{
				of->envelope = ENVELOPE_TOP;
				of->stage = of->decay_speed >= AT_ONCE ? FADE : DECAY;
			}
			break;
		case DECAY:
			of->envelope -= of->decay_speed;
			if (of->envelope < 0)
				of->envelope = 0;
			if (of->envelope >> (ENVELOPE_BITS + 6) <= 0xF - of->sample->sustain)
				of->stage = FADE;
			break;
		case FADE:
			of->envelope -= of->fade_speed;
			if (of->envelope < 0)
				of->envelope = 0;
			break;
		case RELEASE:
			of->envelope -= of->release_speed;
			if (of->envelope <= 0)
			{
				of->envelope = 0;
				of->playing = false;
			}
			break;
	}
	return tables.envelope_gains[of->envelope >> ENVELOPE_BITS];
}

static int32_t voice_next(voice *of)
{
	const sampler_sample *const sample = of->sample;
	const uint32_t at = of->position >> UNIT_BITS;
	const int32_t part = (int32_t)(of->position & (UNIT - 1));
	const int32_t gain = tables.level_gains[of->level_now >> UNIT_BITS];
	const int32_t value = sample->data[at] * 256;
	int32_t result = (value * part + of->previous * (UNIT - part)) >> UNIT_BITS;
	uint32_t step = of->step;

	if (of->vibrato.depth)
		step = step * (uint32_t)wave_next(&of->vibrato, tables.vibrato) >> UNIT_BITS;
	of->position += step;
	if (of->position >> UNIT_BITS != at)
		of->previous = value;
	while (of->position >= sample->length << UNIT_BITS)
		of->position -= (sample->length - sample->loop) << UNIT_BITS;
	if (of->level_now >> UNIT_BITS != of->level)
		of->level_now += of->level_step;
	if (of->tremolo.depth)
		result = (result * wave_next(&of->tremolo, tables.tremolo)) >> UNIT_BITS;
	result = (result * envelope_next(of)) >> 10;
	return (gain * result) >> UNIT_BITS;
}

static int32_t clamp(int32_t value)
{
	return value < -32768 ? -32768 : value > 32767 ? 32767 : value;
}

/* 'count' samples of a voice, added to every other value of 'sum' (its side's), or to nothing (NULL: on neither side
   it goes on as the others do, unheard) */
static void voice_render(voice *of, int32_t *sum, size_t count)
{
	voice now = *of;    /* (a copy of its own, which the sums cannot change: it stays in the processor's registers) */

	for (size_t index = 0; index < count && now.playing; index++)
	{
		const int32_t value = voice_next(&now);

		if (sum)
			sum[index * 2] += value;
	}
	*of = now;
}

void sampler_render(int32_t *samples, size_t count)
{
	memset(samples, 0, count * 2 * sizeof(*samples));
	for (unsigned number = 0; number < SAMPLER_VOICES; number++)
	{
		voice *const of = &voices[number];

		if (of->playing && of->sample)
			voice_render(of, of->side == SAMPLER_NO_SIDE ? NULL : &samples[of->side == SAMPLER_RIGHT], count);
	}
	for (size_t index = 0; index < count * 2; index++)
		samples[index] = clamp(samples[index]);
}
