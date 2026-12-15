/**
 *    Name:        output.h
 *    Description: the game's sound as a port plays it: its data, its time and what comes out
 *    Version:     0.2.0
 *    Created:     12-12-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    A port opens it with the sound's data (sound_open), tells it how far the game's time has gone before the game asks
 *    for anything new (sound_run) and, at the end of every frame, sound_end_frame(): the frame's sound is there
 *    (sound_frame_mix) until the next. What the game asks for goes through sound/requests.h.
 */
#ifndef SOUND_OUTPUT_H
#define SOUND_OUTPUT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SOUND_TIME_RATE 20000000u    /* what a second of the times below is */

struct sampler_sample;

/* Where the sound's data is */
struct sound_source
{
	/* a table by its name, or NULL */
	const void *(*table)(const char *name);
	/* where the link the data holds at 'place' leads, in the part of the data 'part' says; NULL for none */
	const uint8_t *(*link)(const void *place, uint8_t part);
	/* the sample 'number' with the samples of 'set' (sound/sampler.h), or NULL */
	const struct sampler_sample *(*sample)(unsigned number, unsigned set);
};

/* 'source' has to last */
void sound_open(const struct sound_source *source);
extern const struct sound_source *sound_source;

/* The sound program runs up to 'time' */
void sound_run(uint64_t time);

/* The game stops it, or lets it start again from its beginning: it starts stopped */
void sound_stop(bool stopped);

/* The frame ends at 'time': the samples that start before it are the frame's */
void sound_end_frame(uint64_t time);

/* The frame's sound: stereo, left first, at sound_mix_rate() samples a second */
const int16_t *sound_frame_mix(size_t *frames);
uint32_t sound_mix_rate(void);

/* A hash (FNV-1a) of the frame's sound */
uint64_t sound_frame_hash(void);

#ifdef __cplusplus
}
#endif

#endif
