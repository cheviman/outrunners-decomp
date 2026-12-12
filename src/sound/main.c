/**
 *    Name:        main.c
 *    Description: the sound program's frame: the reset, the timer interrupt, sound_init and the chips set up and written
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the Z80 sound program decompiled into C by
 *    tools/decompile_sound.py, with the names of sound_symbols.txt.
 */
#include "sound.h"

/* The sound CPU's start: interrupts off, the shared RAM E000-FDFF cleared (from shared_ram_start), the
   sound layer opened, sound_init, then interrupts on. */
void sound_reset(void)
{
	fill_block(sound, 0u, 0x1E00u);
	sound_host->drum_timeout_cursor = NULL;
	sound_host->engine_sweep_position = NULL;
	sound_host->next_voice = NULL;
	for (size_t n = 0; n < sizeof sound_host->sequence_players / sizeof sound_host->sequence_players[0]; n++)
		sound_host->sequence_players[n] = (struct sequence_player_host){0};
	sound_init();
}

/* The program's tick, which the sound layer calls at a fixed rate (the board's, on the YM3438's timer
   A): sequence_tick, drum_timeout_tick and engine_sweep_tick. */
void sound_tick(void)
{
	sequence_tick();
	drum_timeout_tick();
	engine_sweep_tick();
}

/* One pass of the main loop: waits, interrupts off, while sound_cpu_hold is set; then
   stop_flagged_voices, one message of each screen's MIDI queue (handle_midi_message_screen_1 and
   _screen_2), both engines, both tyre noises and poll_sound_commands. */
void sound_pass(void)
{
	stop_flagged_voices();
	handle_midi_message_screen_1();
	handle_midi_message_screen_2();
	update_engine_screen_1();
	update_engine_screen_2();
	update_tyre_noise_screen_1();
	update_tyre_noise_screen_2();
	poll_sound_commands();
}

/* The drum notes' time-out, on every timer tick: drum_timeout_wait counts 140 ticks, then a pass
   (drum_timeout_pass bit 0) visits the 24 sampled voices, one a tick (drum_timeout_cursor,
   drum_timeout_voices_left): each one's drum_timeout goes down by one, and a sounding drum note (flags
   bits 6 and 4) whose count runs out, and that is not being stopped already, gets the stop flag (flags
   bit 0) for stop_flagged_voices. Instrument notes are counted down too, but never stopped by it. */
void drum_timeout_tick(void)
{
	uint8_t saved_flags = 0, voice_flags = 0;
	struct voice *cursor = NULL;
	uint8_t wait_ticks = 0, voices_left = 0, drum_timeout = 0;

	if ((sound->drum_timeout_pass & 1u) == 0u)
	{
		wait_ticks = sound->drum_timeout_wait;
		sound->drum_timeout_wait = wait_ticks - 1u;
		if (wait_ticks != 1u)
			return;
		sound->drum_timeout_wait = 0x8Cu;
		sound_host->drum_timeout_cursor = &sound->voices[0];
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
	cursor = sound_host->drum_timeout_cursor;
	drum_timeout = cursor->drum_timeout;
	cursor->drum_timeout = drum_timeout - 1u;
	if (drum_timeout != 1u)
	{
		sound_host->drum_timeout_cursor = cursor + 1;
		return;
	}
	voice_flags = cursor->flags;
	saved_flags = voice_flags;
	if ((voice_flags & 0x81u) == 0u && (saved_flags & 0x70u) >= 0x50u)
		cursor->flags |= 1u;
	sound_host->drum_timeout_cursor = cursor + 1;
}

/* Sets the sound up at reset: the sound layer silent; both screens' MIDI queues empty
   (screen_1_midi_write 0, screen_1_midi_read and screen_2_midi_read FF), next_voice the first voice,
   screen_1_tick_countdown 1, drum_timeout_wait 140 ticks, both music volumes FF; the voices' chip
   channels (init_voice_channels) and both screens' parts (init_parts); last, the tick started
   (sound_tick). */
void sound_init(void)
{
	sound_layer_silence();
	sound->screen_pages[0].midi_write = 0u;
	sound->screen_1_midi_read = 0xFFu;
	sound->screen_2_midi_read = 0xFFu;
	sound_host->next_voice = &sound->voices[0];
	sound->screen_pages[0].tick_countdown = 1u;
	sound->drum_timeout_wait = 0x8Cu;
	sound->drum_timeout_spare = 0u;
	sound->screen_1_music_volume = 0xFFu;
	sound->screen_2_music_volume = 0xFFu;
	init_voice_channels();
	init_parts();
}

/* Gives the 30 voices their chip_channel from voice_chip_channels: voices 0-23 the sampled ones (00-06,
   08-0E, 10-16, 18-1A), voices 24-29 the FM ones (80-82, 84-86). */
void init_voice_channels(void)
{
	uint8_t voices_left = 0;
	struct voice *voice = NULL;
	const uint8_t *code_entry = NULL;
	uint8_t saved_voices_left = 0;

	voice = &sound->voices[0];
	code_entry = voice_chip_channels;
	voices_left = 0x1Eu;
	do
	{
		saved_voices_left = voices_left;
		voice->chip_channel = code_entry[0];
		code_entry++;
		voice++;
		voices_left = saved_voices_left - 1u;
	} while (voices_left != 0u);
}

/* Sets both screens' 13 parts from sound set 0 (part_templates[0]): its 8 music parts and, after its
   bank byte, the 5 parts of MIDI channels A-E (the effects' and the fades'), for screen 1 (midi_part
   0-12) and screen 2 (midi_part 13-25); then every part's effective_volume: volume x (FF with flags bit
   0, else screen_1_music_volume, for screen 2's parts too) / 256, + 1 if not 0. The set's bank byte does
   not choose the samples (sample_sets) here. */
void init_parts(void)
{
	uint8_t factor = 0, rounded_volume = 0, volume_scale = 0;
	uint16_t parts_left = 0, volume_product = 0;
	struct midi_part *part = NULL;
	const uint8_t *sound_set = NULL;
	const uint8_t *pushed_sound_set = NULL;

	sound_set = part_templates[0];
	pushed_sound_set = sound_set;
	move_from_rom(&sound->midi_parts[0], sound_set, 0x50u);
	move_from_rom(&sound->midi_parts[8], sound_set + 0x51u, 0x32u);
	sound_set = pushed_sound_set;
	move_from_rom(&sound->midi_parts[13], sound_set, 0x50u);
	move_from_rom(&sound->midi_parts[21], sound_set + 0x51u, 0x32u);
	part = &sound->midi_parts[0];
	parts_left = 0x1A00u;
	do
	{
		volume_product = (uint32_t)part->volume << 8;
		volume_scale = 0xFFu;
		if ((part->flags & 1u) == 0u)
			volume_scale = sound->screen_1_music_volume;
		factor = volume_scale;
		volume_product = multiply_bytes(factor, volume_product);
		rounded_volume = (uint8_t)(volume_product >> 8);
		if (rounded_volume != 0u)
			rounded_volume++;
		part->effective_volume = rounded_volume;
		part++;
		parts_left = (uint32_t)(uint8_t)((parts_left >> 8) - 1u) << 8;
	} while (parts_left >> 8 != 0u);
}
