/**
 *    Name:        voices.c
 *    Description: the synthesizer's voices: starting a note, retuning, stopping, their volume and patches
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the sound program decompiled into C by
 *    tools/decompile_sound.py, with the names of sound_symbols.txt.
 */
#include "sound.h"

/* The synthesizer note on: the note's semitone in synth_pitch_tables at the channel's pitch bend
   (pitch_bends[midi_channel]) and its octave make its pitch; the patch is sample_or_patch, the
   attenuation note_level, the sides and the vibrato's depth voice_modulation. */
void start_synth_note(uint8_t note, uint16_t midi_channel, uint16_t *pitch_bends)
{
	uint16_t fnumber = 0;
	const uint16_t *const *run_entry = NULL;
	const uint16_t *fnum_entry = NULL;
	uint16_t channel_pitch_bend = 0;

	pitch_bends += midi_channel;
	channel_pitch_bend = pitch_bends[0];
	run_entry = &synth_pitch_tables[note & 0xFu];
	fnum_entry = run_entry[0] + (int16_t)channel_pitch_bend;
	fnumber = fnum_entry[0];
	synth_note_on(sound->synth_voice, (uint16_t)((fnumber & 0xFFu) | ((uint32_t)(uint8_t)((((uint8_t)note >> 1) & 0x38u) + (fnumber >> 8)) << 8)), sound->sample_or_patch, sound->note_level, sound->voice_modulation);
}

/* Retunes a synthesizer voice after a pitch bend: synth_voice from its layer_voice, its note's semitone
   in synth_pitch_tables at pitch_bend and its octave. */
void retune_synth_voice(struct voice *voice, uint8_t layer_voice)
{
	uint8_t note = 0;
	uint16_t bend = 0, fnumber = 0;
	const uint16_t *const *run_entry = NULL;
	const uint16_t *fnum_entry = NULL;

	sound->synth_voice = layer_voice & 7u;
	note = voice->note;
	run_entry = &synth_pitch_tables[note & 0xFu];
	bend = sound->pitch_bend;
	fnum_entry = run_entry[0] + (int16_t)bend;
	fnumber = fnum_entry[0];
	synth_retune(sound->synth_voice, (uint16_t)((fnumber & 0xFFu) | ((uint32_t)(uint8_t)(((note & ~0xFu) >> 1) + (fnumber >> 8)) << 8)));
}

/* Frees a synthesizer voice (flags and midi_channel 0) and stops its note: the sustain pedal's release
   of a synthesizer note it held. */
void stop_synth_voice(struct voice *voice)
{
	voice->flags = 0u;
	voice->midi_channel = 0u;
	synth_note_off(voice->layer_voice & 7u);
}

/* CC 10 for a sounding synthesizer voice (part in iy): note_level = 7F - its level x the part's
   effective_volume / 2, the attenuation it gives synth_level. It reads the patch number from the
   instrument's byte 1, where every synthesizer instrument has 7F (the note on reads byte 2), so the
   levels come from past the 32 patches of synth_patches. */
void apply_synth_music_volume(uint8_t layer_voice, struct voice *voice_field, struct midi_part *part)
{
	uint8_t effective_volume = 0, program = 0;
	uint16_t level_product = 0;
	const uint8_t *instrument = NULL;

	sound->synth_voice = layer_voice;
	level_product = (uint32_t)voice_field->level << 8;
	effective_volume = part->effective_volume;
	level_product = multiply_bytes(effective_volume, level_product);
	sound->note_level = 0x7Fu - ((uint16_t)((uint32_t)((level_product >> 8) >> 1) << 8) >> 8);
	program = part->program;
	instrument = instruments[program];
	synth_level(sound->synth_voice, instrument[1], sound->note_level);
}

/* As apply_synth_music_volume for CC 7 (part in ix), with the same patch number mistake. */
void apply_synth_channel_volume(uint8_t layer_voice, struct voice *voice_field, struct midi_part *part)
{
	uint8_t effective_volume = 0, program = 0;
	uint16_t level_product = 0;
	const uint8_t *instrument = NULL;

	sound->synth_voice = layer_voice;
	level_product = (uint32_t)voice_field->level << 8;
	effective_volume = part->effective_volume;
	level_product = multiply_bytes(effective_volume, level_product);
	sound->note_level = 0x7Fu - ((uint16_t)((uint32_t)((level_product >> 8) >> 1) << 8) >> 8);
	program = part->program;
	instrument = instruments[program];
	synth_level(sound->synth_voice, instrument[1], sound->note_level);
}
