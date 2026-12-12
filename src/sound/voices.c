/**
 *    Name:        voices.c
 *    Description: the FM voices: starting a note, retuning, stopping, their volume and patches
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the Z80 sound program decompiled into C by
 *    tools/decompile_sound.py, with the names of sound_symbols.txt.
 */
#include "sound.h"

/* The FM note on: the F-number of the note's semitone from fm_fnum_tables at the channel's pitch bend
   (pitch_bends[midi_channel]) and the block from its octave make its pitch; the patch is
   sample_or_patch, the attenuation note_level, the sides and the vibrato's depth voice_modulation. */
void start_fm_note(uint8_t note, uint16_t midi_channel, uint16_t *pitch_bends)
{
	uint16_t fnumber = 0;
	const uint16_t *const *run_entry = NULL;
	const uint16_t *fnum_entry = NULL;
	uint16_t channel_pitch_bend = 0;

	z80_block(242, 35);
	pitch_bends += midi_channel;
	channel_pitch_bend = pitch_bends[0];
	run_entry = &fm_fnum_tables[note & 0xFu];
	fnum_entry = run_entry[0] + (int16_t)channel_pitch_bend;
	fnumber = fnum_entry[0];
	fm_note_on(sound->fm_channel, (uint16_t)((fnumber & 0xFFu) | ((uint32_t)(uint8_t)((((uint8_t)note >> 1) & 0x38u) + (fnumber >> 8)) << 8)), sound->sample_or_patch, sound->note_level, sound->voice_modulation);
}

/* Retunes an FM voice after a pitch bend: fm_channel from its chip_channel, the F-number of its note
   from fm_fnum_tables at pitch_bend and the block from its octave. */
void retune_fm_voice(struct voice *voice, uint8_t chip_channel)
{
	uint8_t note = 0;
	uint16_t bend = 0, fnumber = 0;
	const uint16_t *const *run_entry = NULL;
	const uint16_t *fnum_entry = NULL;

	z80_block(234, 33);
	sound->fm_channel = chip_channel & 7u;
	note = voice->note;
	run_entry = &fm_fnum_tables[note & 0xFu];
	bend = sound->pitch_bend;
	fnum_entry = run_entry[0] + (int16_t)bend;
	fnumber = fnum_entry[0];
	fm_retune(sound->fm_channel, (uint16_t)((fnumber & 0xFFu) | ((uint32_t)(uint8_t)(((note & ~0xFu) >> 1) + (fnumber >> 8)) << 8)));
}

/* Frees an FM voice (flags and midi_channel 0) and stops its note: the sustain pedal's release of an FM
   note it held. */
void stop_fm_voice(struct voice *voice)
{
	z80_block(85, 10);
	voice->flags = 0u;
	voice->midi_channel = 0u;
	fm_note_off(voice->chip_channel & 7u);
}

/* CC 10 for a sounding FM voice (part in iy): note_level = 7F - its level x the part's effective_volume
   / 2, the attenuation it gives fm_level. It reads the patch number from the instrument's byte 1, where
   every FM instrument has 7F (the note on reads byte 2), so the levels come from past the 32 patches of
   fm_patches. */
void apply_fm_music_volume(uint8_t chip_channel, struct voice *voice_field, struct midi_part *part)
{
	uint8_t effective_volume = 0, program = 0;
	uint16_t level_product = 0;
	const uint8_t *instrument = NULL;

	z80_block(103, 11);
	sound->fm_channel = chip_channel;
	level_product = (uint32_t)voice_field->level << 8;
	effective_volume = part->effective_volume;
	level_product = multiply_bytes(effective_volume, level_product);
	z80_block(78, 9);
	sound->note_level = 0x7Fu - ((uint16_t)((uint32_t)((level_product >> 8) >> 1) << 8) >> 8);
	program = part->program;
	z80_block(88, 11);
	instrument = instruments[program];
	z80_block(40, 4);
	fm_level(sound->fm_channel, instrument[1], sound->note_level);
	z80_block(20, 2);
}

/* As apply_fm_music_volume for CC 7 (part in ix), with the same patch number mistake. */
void apply_fm_channel_volume(uint8_t chip_channel, struct voice *voice_field, struct midi_part *part)
{
	uint8_t effective_volume = 0, program = 0;
	uint16_t level_product = 0;
	const uint8_t *instrument = NULL;

	z80_block(103, 11);
	sound->fm_channel = chip_channel;
	level_product = (uint32_t)voice_field->level << 8;
	effective_volume = part->effective_volume;
	level_product = multiply_bytes(effective_volume, level_product);
	z80_block(78, 9);
	sound->note_level = 0x7Fu - ((uint16_t)((uint32_t)((level_product >> 8) >> 1) << 8) >> 8);
	program = part->program;
	z80_block(88, 11);
	instrument = instruments[program];
	z80_block(40, 4);
	fm_level(sound->fm_channel, instrument[1], sound->note_level);
	z80_block(20, 2);
}
