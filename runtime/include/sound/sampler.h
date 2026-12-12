/**
 *    Name:        sampler.h
 *    Description: the game's sampler: 32 voices of looped samples with an envelope, vibrato and tremolo, in stereo
 *    Version:     0.1.0
 *    Created:     12-12-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    What the sound layer (runtime/src/sound_layer.c) plays the program's notes on. A pitch is a rate, 2^octave *
 *    (1024 + step) / 1024 times the sample's own: the octave, signed, in its high 4 bits, the step in the 10 below them.
 *    A level is an attenuation of 7 bits, 0 the loudest, 64 steps to 24 dB.
 */
#ifndef SOUND_SAMPLER_H
#define SOUND_SAMPLER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SAMPLER_VOICES 32
#define SAMPLER_RATE   44643    /* samples a second, to the nearest */

#define SAMPLER_BOTTOM_LEVEL 0x7F

/* A sample and how a note of it sounds. It plays 'length' values, then again and again those from 'loop' on. The
   envelope's speeds go from 0 (never) to F (at once): 'attack' up to the top, 'decay' down to 'sustain' (0 the top, F
   the bottom), then 'fade' on down, and 'release' once the note ends (F: it stops at once). 'key_scaling' makes them
   faster the higher the note is (F: the same for all) */
typedef struct sampler_sample
{
	const int8_t *data;
	uint32_t length;
	uint32_t loop;
	uint8_t attack;
	uint8_t decay;
	uint8_t sustain;
	uint8_t fade;
	uint8_t release;
	uint8_t key_scaling;
	uint8_t vibrato;    /* as sampler_vibrato's */
	uint8_t tremolo;    /* as sampler_tremolo's */
} sampler_sample;

typedef enum sampler_side
{
	SAMPLER_LEFT,
	SAMPLER_RIGHT,
	SAMPLER_NO_SIDE
} sampler_side;

/* A voice's side and its pitch */
void sampler_set_side(unsigned voice, sampler_side side);
void sampler_set_pitch(unsigned voice, uint16_t pitch);

/* The sample it plays: one that sounds starts again with it. sampler_swap_sample changes its data alone, under the note
   that sounds. NULL: nothing, silent */
void sampler_set_sample(unsigned voice, const sampler_sample *sample);
void sampler_swap_sample(unsigned voice, const sampler_sample *sample);

/* Its level, gliding to it (the whole range down in 78 ms, up in 156) or at once */
void sampler_glide_level(unsigned voice, uint8_t level);
void sampler_set_level(unsigned voice, uint8_t level);

/* Its vibrato: the speed in bits 3-5, the depth in bits 0-2; and its tremolo's depth, 0-7, at the same speed */
void sampler_vibrato(unsigned voice, uint8_t speed_and_depth);
void sampler_tremolo(unsigned voice, uint8_t depth);

/* A note starts, and ends (its release follows) */
void sampler_start(unsigned voice);
void sampler_stop(unsigned voice);

/* The next 'count' samples, left and right, between -32768 and 32767 */
void sampler_render(int32_t *samples, size_t count);

#endif
