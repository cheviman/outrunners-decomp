/**
 *    Name:        main.c
 *    Description: the sound program's frame: the reset, the tick, the pass and sound_init
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    13-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the sound program decompiled into C by
 *    tools/decompile_sound.py, with the names of sound_symbols.txt.
 */
#include "sound.h"

/* The program's start: its state cleared, then sound_init. */
void sound_reset(void)
{
	*sound = (struct sound){0};
	for (size_t n = 0; n < 2u; n++)
		sound_screens[n] = (struct sound_screen){0};
	sound_init();
}

/* The program's tick, 3472 a second (runtime/src/sound_schedule.c): sequence_tick, drum_timeout_tick and
   engine_sweep_tick. */
void sound_tick(void)
{
	sequence_tick();
	drum_timeout_tick();
	engine_sweep_tick();
}

/* One pass of the main loop: stop_flagged_voices, one message of each screen's MIDI queue
   (handle_midi_message), both engines, both tyre noises and poll_sound_commands. */
void sound_pass(void)
{
	stop_flagged_voices();
	handle_midi_message(0u);
	handle_midi_message(1u);
	update_engine(0u);
	update_engine(1u);
	update_tyre_noise(0u);
	update_tyre_noise(1u);
	poll_sound_commands();
}

/* The drum notes' time-out, on every timer tick: drum_timeout_wait counts 140 ticks, then a pass
   (drum_timeout_pass bit 0) visits the 24 sampled voices, one a tick (drum_timeout_cursor,
   drum_timeout_voices_left): each one's drum_timeout goes down by one, and a sounding drum note (flags
   bits 6 and 4) whose count runs out, and that is not being stopped already, gets the stop flag (flags
   bit 0) for stop_flagged_voices. Instrument notes are counted down too, but never stopped by it. */
void drum_timeout_tick(void)
{
	uint8_t voice_flags = 0;
	struct voice *cursor = NULL;
	uint8_t wait_ticks = 0, voices_left = 0, drum_timeout = 0;

	if ((sound->drum_timeout_pass & 1u) == 0u)
	{
		wait_ticks = sound->drum_timeout_wait;
		sound->drum_timeout_wait = wait_ticks - 1u;
		if (wait_ticks != 1u)
			return;
		sound->drum_timeout_wait = 0x8Cu;
		sound->drum_timeout_cursor = &sound->voices[0];
		sound->drum_timeout_voices_left = 0x19u;
		sound->drum_timeout_pass |= 1u;
		return;
	}
	voices_left = sound->drum_timeout_voices_left;
	sound->drum_timeout_voices_left = voices_left - 1u;
	if (voices_left == 1u)
	{
		sound->drum_timeout_pass &= ~1u;
		return;
	}
	cursor = sound->drum_timeout_cursor;
	drum_timeout = cursor->drum_timeout;
	cursor->drum_timeout = drum_timeout - 1u;
	if (drum_timeout != 1u)
	{
		sound->drum_timeout_cursor = cursor + 1;
		return;
	}
	voice_flags = cursor->flags;
	if ((voice_flags & 0x81u) == 0u && (voice_flags & 0x70u) >= 0x50u)
		cursor->flags |= 1u;
	sound->drum_timeout_cursor = cursor + 1;
}

/* Sets the sound up at reset: the sound layer silent; both screens' MIDI queues empty
   (screen_1_midi_write 0, midi_screens[0].midi_read and midi_screens[1].midi_read FF), next_voice the
   first voice, screen_1_tick_countdown 1, drum_timeout_wait 140 ticks, both music volumes FF; the
   voices' places in the layer (init_voice_channels) and both screens' parts (init_parts). */
void sound_init(void)
{
	sound_layer_silence();
	sound_screens[0].midi_write = 0u;
	sound->midi_screens[0].midi_read = 0xFFu;
	sound->midi_screens[1].midi_read = 0xFFu;
	sound->next_voice = &sound->voices[0];
	sound_screens[0].tick_countdown = 1u;
	sound->drum_timeout_wait = 0x8Cu;
	sound->drum_timeout_spare = 0u;
	sound->midi_screens[0].music_volume = 0xFFu;
	sound->midi_screens[1].music_volume = 0xFFu;
	init_voice_channels();
	init_parts();
}

/* Gives the 30 voices their layer_voice from layer_voices: voices 0-23 the sampled ones, voices 24-29
   the synthesizer's (80 and up). */
void init_voice_channels(void)
{
	uint8_t voices_left = 0;
	const uint8_t *code_entry = NULL;
	struct voice *voice = NULL;

	voice = &sound->voices[0];
	code_entry = layer_voices;
	voices_left = 0x1Eu;
	do
	{
		voice->layer_voice = code_entry[0];
		code_entry++;
		voice++;
		voices_left--;
	} while (voices_left != 0u);
}

/* Sets both screens' 13 parts from sound set 0 (part_templates[0]): its 8 music parts and, after its
   sample set byte, the 5 parts of MIDI channels A-E (the effects' and the fades'), for screen 1
   (midi_part 0-12) and screen 2 (midi_part 13-25); then every part's effective_volume: volume x (FF with
   flags bit 0, else midi_screens[0].music_volume, for screen 2's parts too) / 256, + 1 if not 0. The
   set's sample set byte does not choose the samples (sample_sets) here. */
void init_parts(void)
{
	uint8_t factor = 0, rounded_volume = 0, volume_scale = 0;
	uint16_t volume_product = 0;
	struct midi_part *part = NULL;
	const uint8_t *sound_set = NULL;
	uint8_t parts_left = 0;

	sound_set = part_templates[0];
	copy_from_data(&sound->midi_parts[0], sound_set, 0x50u);
	copy_from_data(&sound->midi_parts[8], sound_set + 0x51u, 0x32u);
	copy_from_data(&sound->midi_parts[13], sound_set, 0x50u);
	copy_from_data(&sound->midi_parts[21], sound_set + 0x51u, 0x32u);
	part = &sound->midi_parts[0];
	parts_left = 0x1Au;
	do
	{
		volume_scale = 0xFFu;
		if ((part->flags & 1u) == 0u)
			volume_scale = sound->midi_screens[0].music_volume;
		factor = volume_scale;
		volume_product = multiply_bytes(factor, part->volume);
		rounded_volume = (uint8_t)(volume_product >> 8);
		if (rounded_volume != 0u)
			rounded_volume++;
		part->effective_volume = rounded_volume;
		part++;
		parts_left--;
	} while (parts_left != 0u);
}
