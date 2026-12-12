/**
 *    Name:        output.h
 *    Description: the game's sound as a port plays it: the sound program and its layer running with the game
 *    Version:     0.1.0
 *    Created:     12-12-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    A port sets the sound's data (s32_board.sound_at and the rest, assets.h), calls sound_attach(), and at the end of
 *    every frame, the program run up to then (s32_board.time_passes), sound_end_frame(): the frame's sound is there
 */
#ifndef SOUND_OUTPUT_H
#define SOUND_OUTPUT_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* The sound program on the board's time, and what plays it */
void sound_attach(void);

/* The frame ends at 'time' (the board's): the samples that start before it are the frame's */
void sound_end_frame(uint64_t time);

/* The frame's sound: stereo, left first, at sound_mix_rate() samples a second */
const int16_t *sound_frame_mix(size_t *frames);
uint32_t sound_mix_rate(void);

/* FNV-1a hashes: the frame's sound, and the sound program's state (the RAM it shares with the game, but the original's
   stack) */
uint64_t sound_frame_hash(void);
uint64_t sound_state_hash(void);

#ifdef __cplusplus
}
#endif

#endif
