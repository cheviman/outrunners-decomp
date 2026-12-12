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
   interrupt inputs mapped (IRQ_VECTOR0_INPUT-IRQ_VECTOR2_INPUT: 0 the YM3438's timers, 1 the V70's
   request, 2), the pending ones cleared, none masked, sound_init, then interrupts on. */
void sound_reset(void)
{
	z80_block(14, 2);
	interrupts_off();
	z80_block(201, 23);
	fill_block(sound, 0u, 0x1E00u);
	sound_host->drum_timeout_cursor = NULL;
	sound_host->engine_sweep_position = NULL;
	sound_host->next_voice = NULL;
	for (size_t n = 0; n < sizeof sound_host->sequence_players / sizeof sound_host->sequence_players[0]; n++)
		sound_host->sequence_players[n] = (struct sequence_player_host){0};
	sound_layer_open();
	sound_init();
	z80_block(4, 1);
	interrupts_on_after_block();
}

/* The timer interrupt (the YM3438's timer A): acknowledges the pending inputs, rearms the timer
   (register 27 = 15), then sequence_tick, drum_timeout_tick and engine_sweep_tick. */
void sound_irq(void)
{
	z80_block(121, 16);
	interrupts_off();
	sound_tick_taken();
	sequence_tick();
	z80_block(17, 1);
	drum_timeout_tick();
	z80_block(17, 1);
	engine_sweep_tick();
	z80_block(54, 9);
	interrupts_on();
}

/* One pass of the main loop: waits, interrupts off, while sound_cpu_hold is set; then
   stop_flagged_voices, one message of each screen's MIDI queue (handle_midi_message_screen_1 and
   _screen_2), both engines, both tyre noises and poll_sound_commands. */
void sound_main_loop(void)
{
	z80_block(27, 3);
	if (sound->sound_cpu_hold != 0u)
	{
		do
		{
			z80_block(31, 4);
			interrupts_off();
		} while (sound->sound_cpu_hold != 0u);
		z80_block(4, 1);
		interrupts_on_after_block();
	}
	z80_block(17, 1);
	stop_flagged_voices();
	z80_block(17, 1);
	handle_midi_message_screen_1();
	z80_block(17, 1);
	handle_midi_message_screen_2();
	z80_block(17, 1);
	update_engine_screen_1();
	z80_block(17, 1);
	update_engine_screen_2();
	z80_block(17, 1);
	update_tyre_noise_screen_1();
	z80_block(17, 1);
	update_tyre_noise_screen_2();
	z80_block(17, 1);
	poll_sound_commands();
	z80_block(10, 1);
}

/* The drum notes' time-out, on every timer tick: drum_timeout_wait counts 140 ticks, then a pass
   (drum_timeout_pass bit 0) visits the 24 MultiPCM voices, one a tick (drum_timeout_cursor,
   drum_timeout_voices_left): each one's drum_timeout goes down by one, and a sounding drum note (flags
   bits 6 and 4) whose count runs out, and that is not being stopped already, gets the stop flag (flags
   bit 0) for stop_flagged_voices. Instrument notes are counted down too, but never stopped by it. */
void drum_timeout_tick(void)
{
	uint8_t saved_flags = 0, voice_flags = 0;
	struct voice *cursor = NULL;
	uint8_t wait_ticks = 0, voices_left = 0, drum_timeout = 0;

	z80_block(31, 4);
	if ((sound->drum_timeout_pass & 1u) == 0u)
	{
		z80_block(26, 3);
		wait_ticks = sound->drum_timeout_wait;
		sound->drum_timeout_wait = wait_ticks - 1u;
		if (wait_ticks != 1u)
		{
			z80_cycles(6);
			return;
		}
		z80_block(101, 10);
		sound->drum_timeout_wait = 0x8Cu;
		sound_host->drum_timeout_cursor = &sound->voices[0];
		sound->drum_timeout_voices_left = 0x19u;
		sound->drum_timeout_pass |= 1u;
		return;
	}
	z80_block(31, 3);
	voices_left = sound->drum_timeout_voices_left;
	sound->drum_timeout_voices_left = voices_left - 1u;
	if (voices_left == 1u)
	{
		z80_block(35, 4);
		sound->drum_timeout_pass &= ~1u;
		return;
	}
	z80_block(37, 3);
	cursor = sound_host->drum_timeout_cursor;
	drum_timeout = cursor->drum_timeout;
	cursor->drum_timeout = drum_timeout - 1u;
	if (drum_timeout != 1u)
	{
		z80_block(47, 4);
		sound_host->drum_timeout_cursor = cursor + 1;
		return;
	}
	z80_block(49, 6);
	voice_flags = cursor->flags;
	saved_flags = voice_flags;
	if ((voice_flags & 0x81u) == 0u)
	{
		z80_block(28, 4);
		if ((saved_flags & 0x70u) >= 0x50u)
		{
			z80_block(15, 2);
			cursor->flags |= 1u;
		}
	}
	z80_block(47, 4);
	sound_host->drum_timeout_cursor = cursor + 1;
}

/* Sets the sound up at reset: the MultiPCM (init_pcm_chip) and the YM3438 (init_fm_chip); both screens'
   MIDI queues empty (screen_1_midi_write 0, screen_1_midi_read and screen_2_midi_read FF), next_voice
   the first voice, screen_1_tick_countdown 1, drum_timeout_wait 140 ticks, both music volumes FF; the
   voices' chip channels (init_voice_channels) and both screens' parts (init_parts); last, YM3438
   register 27 = 15: timer A loaded and its interrupt on. */
void sound_init(void)
{
	sound_layer_silence();
	z80_block(172, 15);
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
	z80_block(17, 1);
	init_parts();
	z80_block(31, 3);
	sound_tick_start();
	z80_block(10, 1);
}

/* Gives the 30 voices their chip_channel from voice_chip_channels: voices 0-23 the MultiPCM voices
   (00-06, 08-0E, 10-16, 18-1A), voices 24-29 the YM3438's channels (80-82 on part I, 84-86 on part II). */
void init_voice_channels(void)
{
	uint8_t voices_left = 0;
	struct voice *voice = NULL;
	const uint8_t *code_entry = NULL;
	uint8_t saved_voices_left = 0;

	z80_block(27, 3);
	voice = &sound->voices[0];
	code_entry = voice_chip_channels;
	voices_left = 0x1Eu;
	for (;;)
	{
		z80_block(70, 8);
		saved_voices_left = voices_left;
		voice->chip_channel = code_entry[0];
		code_entry++;
		voice++;
		voices_left = saved_voices_left - 1u;
		if (voices_left == 0u)
			break;
		z80_cycles(5);
	}
	z80_block(10, 1);
}

/* Sets both screens' 13 parts from sound set 0 (part_templates[0]): its 8 music parts and, after its
   bank byte, the 5 parts of MIDI channels A-E (the effects' and the fades'), for screen 1 (midi_part
   0-12) and screen 2 (midi_part 13-25); then every part's effective_volume: volume x (FF with flags bit
   0, else screen_1_music_volume, for screen 2's parts too) / 256, + 1 if not 0. The set's bank byte does
   not go to PCM_BANKS here. */
void init_parts(void)
{
	uint8_t factor = 0, rounded_volume = 0, volume_scale = 0;
	uint16_t parts_left = 0, volume_product = 0;
	struct midi_part *part = NULL;
	const uint8_t *sound_set = NULL;
	const uint8_t *pushed_sound_set = NULL;

	z80_block(34, 3);
	z80_block(88, 11);
	sound_set = part_templates[0];
	z80_block(178, 21);
	pushed_sound_set = sound_set;
	move_from_rom(&sound->midi_parts[0], sound_set, 0x50u);
	move_from_rom(&sound->midi_parts[8], sound_set + 0x51u, 0x32u);
	sound_set = pushed_sound_set;
	move_from_rom(&sound->midi_parts[13], sound_set, 0x50u);
	move_from_rom(&sound->midi_parts[21], sound_set + 0x51u, 0x32u);
	part = &sound->midi_parts[0];
	parts_left = 0x1A00u;
	for (;;)
	{
		z80_block(56, 6);
		volume_product = (uint32_t)part->volume << 8;
		volume_scale = 0xFFu;
		if ((part->flags & 1u) == 0u)
		{
			z80_block(13, 1);
			volume_scale = sound->screen_1_music_volume;
		}
		z80_block(21, 2);
		factor = volume_scale;
		volume_product = multiply_bytes(factor, volume_product);
		z80_block(18, 3);
		rounded_volume = (uint8_t)(volume_product >> 8);
		if (rounded_volume != 0u)
		{
			z80_block(4, 1);
			rounded_volume++;
		}
		z80_block(52, 6);
		part->effective_volume = rounded_volume;
		part++;
		parts_left = (uint32_t)(uint8_t)((parts_left >> 8) - 1u) << 8;
		if (parts_left >> 8 == 0u)
			break;
		z80_cycles(5);
	}
	z80_block(10, 1);
}

/* Hands back the 16-bit entry 'entry' of the table of words at 'table'. Every call reads a table of the
   sound program's by its name, and the C writes the read in the caller (songs[song],
   instruments[program]...: SOUND_TABLE_READERS): nothing calls this one. So it reads the table through
   the Z80's bus by its address, as the original does (the sound program's one read of the bus). */
uint16_t read_table_word(uint16_t table, uint8_t entry)
{
	uint16_t offset = 0;

	z80_block(88, 11);
	offset = entry;
	table = table + offset + offset;
	table = z80_read16(table);
	return table;
}
