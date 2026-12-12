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

/* The layer opened as the program starts, then everything silent. From sound_tick_start on, the layer calls the program's
   tick (sound_tick) at its fixed rate, and sound_tick_taken is the tick's word that it runs */
void sound_layer_open(void);
void sound_layer_silence(void);
void sound_tick_start(void);
void sound_tick_taken(void);

/* Which set of the samples each screen's numbers are in: screen 1's in bits 0-2, screen 2's in bits 3-5 */
void sample_sets(uint8_t by_screen);

/* A sampled note of a screen's music or effects. 'voice' is the number voice->layer_voice has; a note on one that
   sounds takes its place. 'pitch' is a rate: 2^octave * (1024 + step) / 1024 times the sample's own, the octave, signed,
   in the high 4 bits, the step in the 10 below them. Each screen has its own set of the samples. How loud it is:
   level * volume (the note's and its part's, FF the loudest), at once when the note starts, gliding after */
void sampled_note_on(uint8_t voice, uint8_t screen, uint16_t pitch, uint8_t sample, uint8_t level, uint8_t volume);
void sampled_retune(uint8_t voice, uint16_t pitch);
void sampled_level(uint8_t voice, uint8_t level, uint8_t volume);
void sampled_vibrato(uint8_t voice, uint8_t speed_and_depth);    /* the speed in bits 3-5, the depth in bits 0-2 */
void sampled_note_off(uint8_t voice);

/* An FM note. 'voice' is 0-2 or 4-6 (3 and 7 are no voice: the modulation wheel's mistake names them). 'pitch' is a
   frequency: (the low 11 bits) * 2^(the octave, in the 3 above them). 'attenuation' (0-7F, 0 the loudest) is added to the
   levels the patch lets it; 'sides_and_depth' the speakers it plays on (bit 7 the left, bit 6 the right) and how deep its
   vibrato is (bits 0-2) */
void synth_note_on(uint8_t voice, uint16_t pitch, uint8_t patch, uint8_t attenuation, uint8_t sides_and_depth);
void synth_retune(uint8_t voice, uint16_t pitch);
void synth_level(uint8_t voice, uint8_t patch, uint8_t attenuation);
void synth_modulation(uint8_t voice, uint8_t sides_and_depth);
void synth_note_off(uint8_t voice);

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
