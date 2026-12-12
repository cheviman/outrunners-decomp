/**
 *    Name:        layer.h
 *    Description: the sound layer: what the sound program plays, with no chip in it
 *    Version:     0.1.0
 *    Created:     12-12-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The decompiled sound program (src/sound/) calls these, an event each, with musical values: the screen whose
 *    speakers play it, a sample's number, a pitch, a level. Who plays them is the game's: runtime/src/sound_layer.c
 *    writes them into the board's chips at the cycles the program did; a port gives them to its own hardware.
 *    Which runs of the program's code each event stands for: sound_symbols.txt's event lines
 *    (tools/core/z80/events.py)
 */
#ifndef SOUND_LAYER_H
#define SOUND_LAYER_H

#include <stdint.h>

/* A screen's car's engine: started (silent until it has a sample), its sample, its pitch (as the tyres', with the
   step's lower bits in the low byte) and attenuation, with a tremor of its own, or its attenuation alone; and off */
void engine_start(uint8_t screen);
void engine_sample(uint8_t screen, uint8_t sample);
void engine_pitch(uint8_t screen, uint16_t pitch, uint8_t attenuation);
void engine_attenuation(uint8_t screen, uint8_t attenuation);
void engine_stop(uint8_t screen);

/* A screen's car's tyres, in place of what they play: the sample, its pitch (the sampler's octave in the high four
   bits, its step in the low ones) and its attenuation (0 the loudest, in steps of 1 / 256 of the sampler's range) */
void tyre_noise_start(uint8_t screen, uint8_t sample, uint8_t pitch, uint8_t attenuation);
void tyre_noise_stop(uint8_t screen);

#endif
