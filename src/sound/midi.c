/**
 *    Name:        midi.c
 *    Description: the MIDI messages of each screen's queue for its parts: note on and off, pitch bend, controllers, programs; the voices they take
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the sound program decompiled into C by
 *    tools/decompile_sound.py, with the names of sound_symbols.txt.
 */
#include "sound.h"

/* Takes one message off screen 1's MIDI queue each main loop pass, while screen_1_midi_count is not 0:
   its first byte (read_midi_byte_screen_1) is a new screen_1_midi_status, or a data byte under the last
   one; every part of screen 1 that plays (flags bit 7) on the message's channel gets it
   (play_midi_message_screen_1), each reading from the same place (screen_1_midi_read is put back after
   each); then skip_midi_data_screen_1 moves past the message. */
void handle_midi_message_screen_1(void)
{
	uint8_t parts_left = 0, status = 0;
	uint16_t channel_and_index = 0, message_byte = 0;
	struct midi_part *part = NULL;
	uint8_t saved_parts_left = 0, saved_message_byte = 0;
	uint16_t saved_channel_and_index = 0;

	if (sound->screen_pages[0].midi_count == 0u)
		return;
	sound->screen_pages[0].midi_count--;
	read_midi_byte_screen_1(&message_byte, &status);
	if (status >> 7 == 0u)
		status = sound->screen_1_midi_status;
	else
		sound->screen_1_midi_status = status;
	channel_and_index = ((status & 0xFu) << 8) | sound->screen_1_midi_read;
	parts_left = 0xDu;
	part = &sound->midi_parts[0];
	do
	{
		if (part->flags >> 7 && channel_and_index >> 8 == part->midi_channel)
		{
			saved_parts_left = parts_left;
			saved_message_byte = (uint8_t)message_byte;
			saved_channel_and_index = channel_and_index;
			play_midi_message_screen_1((uint8_t)message_byte, part);
			channel_and_index = saved_channel_and_index;
			message_byte = saved_message_byte;
			parts_left = saved_parts_left;
			sound->screen_1_midi_read = (uint8_t)channel_and_index;
		}
		part++;
		parts_left--;
	} while (parts_left != 0u);
	skip_midi_data_screen_1((uint8_t)message_byte);
}

/* Moves screen_1_midi_read to the last byte of the message that starts with first_byte: past a status
   byte, then past one data byte for C0 and D0 (program change, channel pressure) and two for the others.
   play_midi_message_screen_1 does the same for A0 and D0, which play nothing
   (handle_midi_message_screen_1 puts the place back and skips the message itself). */
void skip_midi_data_screen_1(uint8_t first_byte)
{
	uint8_t event = 0;

	if ((uint8_t)first_byte >> 7 != 0u)
	{
		event = first_byte & 0xF0u;
		sound->screen_1_midi_read++;
	}
	else
		event = sound->screen_1_midi_status & ~0xFu;
	if (event == 0xC0u)
		return;
	if (event == 0xD0u)
		return;
	sound->screen_1_midi_read++;
}

/* Plays one MIDI message of screen 1's queue for part, by screen_1_midi_status: 90 note on (velocity 0:
   note off): note_number (+ transpose) and its note_code, note_level from the velocity; a drum kit
   (program F0 on, drum_kits) gives drum_pitch, the drum_timeout and the sample (FF: no sound), and on
   channel 15 notes 2A and 2C (closed and pedal hi-hat) stop screen 1's open hi-hat (note code CA); a
   synthesizer instrument (instruments' flags bit 1) takes a free synthesizer voice for start_synth_note;
   else the instrument's key split for note_number gives sample_or_patch, split_tune and split_octave;
   the sampled voice is the next free one from next_voice, or the oldest (allocation_order 0) taken over;
   its record (flags 40, + 10 for a drum note), then the pitch, the sample, the level (x the part's
   effective_volume), pan 70 (right) and key on. 80 note off: drum notes ignore it; the sounding voice of
   the note on the channel gets the stop flag (a synthesizer one is freed and keyed off), or is held
   (flags bit 1) while the sustain pedal is down. E0 pitch bend: through bend_range_tables[bend_range]
   into pitch_bend and screen_1_pitch_bends, the channel's sounding voices retuned. B0 control change: 1
   modulation (set_voice_modulation_screen_1), 7 the part's volume, 10 screen_1_music_volume for the 8
   music parts, 40 sustain pedal, 7B all notes off, 50 stops all of the screen's sampled voices (7E: all
   but drum notes on channels other than 15) and clears its channels' controls and half of their pitch
   bends, 20 a sound set (part_templates: the 8 music parts and screen 1's set of the samples), 51 stops
   one note; a new volume reaches the sounding voices at once. C0 program change. A0 and D0 skipped. */
void play_midi_message_screen_1(uint8_t message_byte, struct midi_part *part)
{
	uint32_t carry = 0;
	uint8_t bend = 0, bend_low = 0, bend_range = 0, bend_sign = 0, bend_steps = 0, channel = 0, channel_index = 0, channels_left = 0, control_value = 0, controller = 0, controller_number = 0, controls = 0, depth = 0, drum_note = 0, effective_volume = 0, event = 0, factor = 0, first_data_byte = 0, flags = 0, ignored8 = 0, layer_voice = 0, level = 0, midi_byte = 0, midi_channel = 0, midi_note = 0, modulation_depth = 0, new_sets = 0, note = 0, note_to_mark = 0, old_controls = 0, part_program = 0, parts_left = 0, pitch_bend_high = 0, pitch_bend_low = 0, rounded_volume = 0, sample = 0, sounding_voice = 0, stored_note = 0, transposed_note = 0, velocity_then_timeout = 0, velocity_then_timeout_2 = 0, voice_channel = 0, voice_note = 0, voices_left = 0, volume = 0, volume_scale = 0;
	uint16_t bend_byte = 0, bend_index = 0, channel_offset = 0, ignored16 = 0, kept_channel = 0, level_product = 0, midi_byte_copy = 0, note_index = 0, scaled_part_volume = 0, velocity_copy = 0, velocity_index = 0, voice_size = 0, voices_left_pair = 0, volume_product = 0;
	const uint8_t *step_table = NULL;
	uint8_t *controls_entry = NULL;
	const uint8_t *kit_note = NULL;
	const uint8_t *instrument = NULL;
	struct midi_part *music_part = NULL;
	uint16_t *bend_entry = NULL, *pitch_bends = NULL;
	const uint8_t *sound_set = NULL;
	struct voice *voice = NULL, *voice_2 = NULL, *voice_field = NULL;
	struct voice *pushed_voice_field = NULL, *pushed_music_voice = NULL;
	uint8_t saved_channel = 0, saved_parts_left = 0;
	uint8_t negated_bend = 0, negated_step = 0, modulation_wheel = 0, wheel_halved = 0, wheel_quartered = 0, part_volume = 0, music_volume = 0;

	first_data_byte = (uint8_t)message_byte;
	event = sound->screen_1_midi_status & ~0xFu;
	if (event == 0x90u)
	{
		if (first_data_byte >> 7)
		{
			read_midi_byte_screen_1(&midi_byte_copy, &ignored8);
			first_data_byte = (uint8_t)midi_byte_copy;
		}
		midi_note = first_data_byte;
		transposed_note = part->transpose + first_data_byte;
		sound->note_number = transposed_note;
		sound->note_code = note_codes[transposed_note];
		read_midi_byte_screen_1(&velocity_copy, &midi_byte);
		if (midi_byte == 0u)
		{
			release_note_screen_1(part);
			return;
		}
		velocity_index = midi_byte;
		sound->note_level = velocity_levels[velocity_index];
		part_program = part->program;
		if (part_program < 0xF0u)
		{
			instrument = instruments[part_program];
			if (((instrument[0] >> 1) & 1u) != 0u)
			{
				sound->sample_or_patch = instrument[2];
				voice = &sound->voices[24];
				voice_size = 9u;
				voices_left = 6u;
				while (voice->flags != 0u)
				{
					voice++;
					voices_left--;
					if (voices_left == 0u)
						return;
				}
				voice->flags = 0x40u;
				sound->synth_voice = voice->layer_voice & 7u;
				stored_note = sound->note_code;
				voice->note = stored_note;
				voice_note = stored_note;
				channel = sound->screen_1_midi_status & 0xFu;
				voice->midi_channel = channel;
				voice_channel = channel;
				level = sound->note_level;
				voice->level = level;
				level_product = (uint32_t)level << 8;
				effective_volume = part->effective_volume;
				level_product = multiply_bytes(effective_volume, level_product);
				sound->note_level = 0x7Fu - ((uint16_t)((uint32_t)((level_product >> 8) >> 1) << 8) >> 8);
				channel_offset = voice_channel;
				sound->voice_modulation = (sound->screen_1_channel_controls[channel_offset] & 0xFu) | 0x40u;
				pitch_bends = &sound->screen_1_pitch_bends[0];
				note = voice_note;
				start_synth_note(note, channel_offset, pitch_bends);
				return;
			}
			for (;;)
			{
				instrument++;
				if (sound->note_number <= instrument[0])
					break;
				instrument += 3;
			}
			instrument++;
			sound->sample_or_patch = instrument[0];
			instrument++;
			sound->split_tune = instrument[0];
			sound->split_octave = instrument[1];
			take_voice_screen_1((uint8_t)velocity_copy, part);
			return;
		}
		part_program += 0x10u;
		kit_note = drum_kits[part_program];
		note_index = midi_note;
		kit_note = kit_note + note_index * 3u;
		sound->drum_pitch = kit_note[0];
		kit_note++;
		velocity_then_timeout = kit_note[0];
		sample = kit_note[1];
		sound->sample_or_patch = sample;
		if (sample == 0xFFu)
			return;
		if ((sound->screen_1_midi_status & 0xFu) == 0xFu)
		{
			drum_note = midi_note;
			if (drum_note == 0x2Cu || drum_note == 0x2Au)
			{
				velocity_then_timeout_2 = velocity_then_timeout;
				cut_open_hi_hat_screen_1(velocity_then_timeout_2, part);
				return;
			}
		}
		velocity_then_timeout_2 = velocity_then_timeout;
		take_voice_screen_1(velocity_then_timeout_2, part);
		return;
	}
	if (event == 0x80u)
	{
		if (first_data_byte >> 7)
		{
			read_midi_byte_screen_1(&midi_byte_copy, &ignored8);
			first_data_byte = (uint8_t)midi_byte_copy;
		}
		sound->note_code = note_codes[(uint8_t)(part->transpose + first_data_byte)];
		sound->screen_1_midi_read++;
		release_note_screen_1(part);
		return;
	}
	if (event == 0xE0u)
	{
		if (first_data_byte >> 7)
		{
			read_midi_byte_screen_1(&midi_byte_copy, &ignored8);
			first_data_byte = (uint8_t)midi_byte_copy;
		}
		bend_low = first_data_byte;
		read_midi_byte_screen_1(&ignored16, &midi_byte);
		carry = midi_byte & 1u;
		bend_sign = midi_byte >> 1;
		bend = bend_low;
		if (carry)
			bend |= 0x80u;
		carry = bend_sign & 1u;
		bend_sign = bend_sign >> 1;
		bend = (bend >> 1) | (carry << 7);
		carry = bend_sign & 1u;
		bend_sign = bend_sign >> 1;
		bend = (bend >> 1) | (carry << 7);
		carry = bend_sign & 1u;
		bend_sign = bend_sign >> 1;
		bend = (bend >> 1) | (carry << 7);
		carry = bend_sign & 1u;
		bend_sign = bend_sign >> 1;
		bend = (bend >> 1) | (carry << 7);
		carry = bend_sign & 1u;
		bend_sign = bend_sign >> 1;
		bend = (bend >> 1) | (carry << 7);
		if ((bend_sign & 1u) == 0u)
		{
			negated_bend = ~bend + 1u;
			bend = negated_bend;
			if (negated_bend == 0u)
				bend--;
		}
		bend_index = bend;
		bend_range = part->bend_range;
		step_table = bend_range_tables[bend_range];
		bend_steps = step_table[bend_index];
		carry = bend_sign & 1u;
		bend_sign = bend_sign >> 1;
		if (carry == 0u)
		{
			bend_sign--;
			negated_step = ~bend_steps + 1u;
			bend_steps = negated_step;
			if (negated_step == 0u)
				bend_steps--;
		}
		pitch_bend_high = bend_sign;
		pitch_bend_low = bend_steps;
		sound->pitch_bend = ((uint32_t)pitch_bend_high << 8) | pitch_bend_low;
		bend_entry = &sound->screen_1_pitch_bends[sound->screen_1_midi_status & 0xFu];
		bend_entry[0] = pitch_bend_low | ((uint32_t)pitch_bend_high << 8);
		voice_2 = &sound->voices[0];
		voices_left = 0x1Eu;
		channel = sound->screen_1_midi_status & 0xFu;
		do
		{
			if (channel == voice_2->midi_channel)
			{
				saved_channel = channel;
				flags = voice_2->flags;
				if (((flags >> 3) & 1u) == 0u && (flags & 0x7Fu) != 0u)
					retune_voice_screen_1(voice_2);
				channel = saved_channel;
			}
			voice_2++;
			voices_left--;
		} while (voices_left != 0u);
		return;
	}
	if (event == 0xB0u)
	{
		if (first_data_byte >> 7)
		{
			read_midi_byte_screen_1(&midi_byte_copy, &ignored8);
			first_data_byte = (uint8_t)midi_byte_copy;
		}
		controller_number = first_data_byte;
		read_midi_byte_screen_1(&midi_byte_copy, &ignored8);
		control_value = (uint8_t)midi_byte_copy;
		controller = controller_number;
		carry = controller == 0u;
		if (controller == 1u)
		{
			modulation_wheel = control_value;
			depth = (modulation_wheel >> 1) | (carry << 7);
			carry = modulation_wheel & 1u;
			wheel_halved = depth;
			depth = (wheel_halved >> 1) | (carry << 7);
			carry = wheel_halved & 1u;
			wheel_quartered = depth;
			depth = (wheel_quartered >> 1) | (carry << 7);
			carry = wheel_quartered & 1u;
			depth = ((depth >> 1) | (carry << 7)) & 7u;
			modulation_depth = depth;
			sound->voice_modulation = depth;
			controls_entry = &sound->screen_1_channel_controls[sound->screen_1_midi_status & 0xFu];
			controls = controls_entry[0];
			old_controls = controls;
			if ((controls & 0x7Fu) == modulation_depth)
				return;
			controls_entry[0] = (old_controls & 0x80u) | modulation_depth;
			voice = &sound->voices[0];
			voices_left = 0x1Eu;
			channel = sound->screen_1_midi_status & 0xFu;
			do
			{
				if (channel == voice->midi_channel)
				{
					kept_channel = (uint32_t)channel << 8;
					flags = voice->flags;
					if (((flags >> 3) & 1u) == 0u && (flags & 0x7Fu) != 0u)
					{
						voices_left_pair = (uint32_t)voices_left << 8;
						set_voice_modulation_screen_1(voice, part, &voices_left_pair, &voice);
						voices_left = (uint8_t)(voices_left_pair >> 8);
					}
					channel = (uint8_t)(kept_channel >> 8);
				}
				voice++;
				voices_left--;
			} while (voices_left != 0u);
			return;
		}
		if (controller == 7u)
		{
			part_volume = control_value * 2u;
			volume = part_volume;
			if (part_volume != 0u)
				volume++;
			part->volume = volume;
			scaled_part_volume = (uint32_t)volume << 8;
			volume_scale = 0xFFu;
			if ((part->flags & 1u) == 0u)
				volume_scale = sound->screen_1_music_volume;
			factor = volume_scale;
			scaled_part_volume = multiply_bytes(factor, scaled_part_volume);
			rounded_volume = (uint8_t)(scaled_part_volume >> 8);
			if (rounded_volume != 0u)
				rounded_volume++;
			part->effective_volume = rounded_volume;
			voice_field = &sound->voices[0];
			voices_left = 0x1Eu;
			do
			{
				pushed_voice_field = voice_field;
				if ((voice_field->flags >> 6) & 1u && ((voice_field->flags >> 3) & 1u) == 0u)
				{
					if ((sound->screen_1_midi_status & 0xFu) == voice_field->midi_channel)
					{
						sounding_voice = voice_field->layer_voice;
						if (sounding_voice >> 7 == 0u)
							sampled_level(sounding_voice, (uint16_t)((uint32_t)voice_field->level << 8) >> 8, part->effective_volume);
						else
						{
							layer_voice = sounding_voice;
							apply_synth_channel_volume(layer_voice, voice_field, part);
						}
					}
				}
				voice_field = pushed_voice_field + 1;
				voices_left--;
			} while (voices_left != 0u);
			return;
		}
		if (controller == 0x10u)
		{
			music_volume = control_value * 2u;
			volume = music_volume;
			if (music_volume != 0u)
				volume++;
			sound->screen_1_music_volume = volume;
			music_part = &sound->midi_parts[0];
			parts_left = 8u;
			do
			{
				saved_parts_left = parts_left;
				scaled_part_volume = (uint32_t)music_part->volume << 8;
				volume_scale = 0xFFu;
				if ((music_part->flags & 1u) == 0u)
					volume_scale = sound->screen_1_music_volume;
				factor = volume_scale;
				scaled_part_volume = multiply_bytes(factor, scaled_part_volume);
				rounded_volume = (uint8_t)(scaled_part_volume >> 8);
				if (rounded_volume != 0u)
					rounded_volume++;
				music_part->effective_volume = rounded_volume;
				voice_field = &sound->voices[0];
				voices_left = 0x1Eu;
				do
				{
					pushed_music_voice = voice_field;
					if (music_part->midi_channel == voice_field->midi_channel)
					{
						if ((voice_field->flags >> 6) & 1u && ((voice_field->flags >> 3) & 1u) == 0u)
						{
							sounding_voice = voice_field->layer_voice;
							if (sounding_voice >> 7 == 0u)
								sampled_level(sounding_voice, (uint16_t)((uint32_t)voice_field->level << 8) >> 8, music_part->effective_volume);
							else
							{
								layer_voice = sounding_voice;
								apply_synth_music_volume(layer_voice, voice_field, music_part);
							}
						}
					}
					voice_field = pushed_music_voice + 1;
					voices_left--;
				} while (voices_left != 0u);
				music_part++;
				parts_left = saved_parts_left - 1u;
			} while (parts_left != 0u);
			return;
		}
		if (controller == 0x40u)
		{
			if (control_value >= 0x40u)
			{
				controls_entry = &sound->screen_1_channel_controls[sound->screen_1_midi_status & 0xFu];
				controls_entry[0] |= 0x80u;
				return;
			}
			voice_2 = &sound->voices[0];
			voice_size = 9u;
			voices_left = 0x1Eu;
			channel = sound->screen_1_midi_status & 0xFu;
			do
			{
				if (channel == voice_2->midi_channel)
				{
					channel_index = channel;
					flags = voice_2->flags;
					if ((flags >> 1) & 1u && ((flags >> 3) & 1u) == 0u)
					{
						if (voice_2->layer_voice >> 7 == 0u)
							voice_2->flags |= 1u;
						else
							stop_synth_voice(voice_2);
					}
					channel = (uint8_t)channel_index;
				}
				voice_2++;
				voices_left--;
			} while (voices_left != 0u);
			controls_entry = &sound->screen_1_channel_controls[sound->screen_1_midi_status & 0xFu];
			controls_entry[0] &= 0x7Fu;
			return;
		}
		if (controller == 0x7Bu)
		{
			channel = sound->screen_1_midi_status & 0xFu;
			voice = &sound->voices[0];
			voice_size = 9u;
			voices_left = 0x18u;
			do
			{
				if ((voice->flags >> 6) & 1u && ((voice->flags >> 3) & 1u) == 0u)
				{
					if (channel != voice->midi_channel)
					{
					}
					else
						voice->flags |= 1u;
				}
				voice++;
				voices_left--;
			} while (voices_left != 0u);
			return;
		}
		if (controller == 0x50u)
		{
			if (control_value == 0x7Eu)
			{
				voice = &sound->voices[0];
				voice_size = 9u;
				voices_left = 0x18u;
				do
				{
					if (((voice->flags >> 3) & 1u) == 0u && (voice->flags >> 6) & 1u)
					{
						if (((voice->flags >> 4) & 1u) == 0u)
							voice->flags |= 1u;
						else
						{
							midi_channel = voice->midi_channel;
							if (midi_channel == 0xFu)
								voice->flags |= 1u;
						}
					}
					voice++;
					voices_left--;
				} while (voices_left != 0u);
			}
			else
			{
				voice = &sound->voices[0];
				voice_size = 9u;
				voices_left = 0x18u;
				do
				{
					if (((voice->flags >> 3) & 1u) == 0u && (voice->flags >> 6) & 1u)
						voice->flags |= 1u;
					voice++;
					voices_left--;
				} while (voices_left != 0u);
			}
			controls_entry = &sound->screen_1_channel_controls[0];
			channels_left = 0x10u;
			do
			{
				controls_entry[0] = 0u;
				controls_entry++;
				channels_left--;
			} while (channels_left != 0u);
			bend_byte = 0u;
			channels_left = 0x10u;
			do
			{
				set_halfword_byte(sound->screen_1_pitch_bends, bend_byte, 0u);
				bend_byte++;
				channels_left--;
			} while (channels_left != 0u);
			return;
		}
		if (controller == 0x20u)
		{
			sound_set = part_templates[control_value];
			copy_from_data(&sound->midi_parts[0], sound_set, 0x50u);
			new_sets = (sound->sets_by_screen & 0x38u) | sound_set[80];
			sample_sets(new_sets);
			sound->sets_by_screen = new_sets;
			music_part = &sound->midi_parts[0];
			parts_left = 8u;
			do
			{
				volume_product = (uint32_t)music_part->volume << 8;
				volume_scale = 0xFFu;
				if ((music_part->flags & 1u) == 0u)
					volume_scale = sound->screen_1_music_volume;
				factor = volume_scale;
				volume_product = multiply_bytes(factor, volume_product);
				rounded_volume = (uint8_t)(volume_product >> 8);
				if (rounded_volume != 0u)
					rounded_volume++;
				music_part->effective_volume = rounded_volume;
				music_part++;
				parts_left--;
			} while (parts_left != 0u);
			return;
		}
		if (controller != 0x51u)
			return;
		note_to_mark = note_codes[control_value];
		voice = &sound->voices[0];
		voices_left = 0x18u;
		do
		{
			if ((voice->flags >> 6) & 1u && ((voice->flags >> 3) & 1u) == 0u)
			{
				if (note_to_mark != voice->note)
				{
				}
				else
				{
					if ((sound->screen_1_midi_status & 0xFu) != voice->midi_channel)
					{
					}
					else
						voice->flags |= 1u;
				}
			}
			voice++;
			voices_left--;
		} while (voices_left != 0u);
		return;
	}
	if (event == 0xC0u)
	{
		if (first_data_byte >> 7)
		{
			read_midi_byte_screen_1(&midi_byte_copy, &ignored8);
			first_data_byte = (uint8_t)midi_byte_copy;
		}
		part->program = first_data_byte;
		return;
	}
	if (event == 0xD0u || event == 0xA0u)
	{
		skip_midi_data_screen_1(message_byte);
		return;
	}
}

/* A closed or pedal hi-hat (notes 2A and 2C on channel 15) stops screen 1's open hi-hat: each sampled
   voice of screen 1 (flags bit 6, not bit 3) on channel 15 playing note code CA gets the stop flag (bit
   0); then take_voice_screen_1 for the new note. */
void cut_open_hi_hat_screen_1(uint8_t velocity_then_timeout, struct midi_part *part)
{
	uint8_t midi_channel = 0, voices_left = 0;
	uint16_t voice_size = 0;
	struct voice *voice = NULL;

	voice = &sound->voices[0];
	voice_size = 9u;
	voices_left = 0x18u;
	do
	{
		if (voice->note == 0xCAu)
		{
			midi_channel = voice->midi_channel;
			if (midi_channel == 0xFu)
			{
				if ((voice->flags >> 6) & 1u && ((voice->flags >> 3) & 1u) == 0u)
					voice->flags |= 1u;
			}
		}
		voice++;
		voices_left--;
	} while (voices_left != 0u);
	take_voice_screen_1(velocity_then_timeout, part);
}

/* A sampled voice for a note of screen 1 (play_midi_message_screen_1 and cut_open_hi_hat_screen_1 go on
   to it): the next free one from next_voice (reset_next_voice past the last), or else the oldest
   (allocation_order 0) taken over, the others' orders one down (none: no note); its record (flags 40, +
   10 and the drum_timeout for a drum note), then the pitch (an instrument's through sample_pitch_tables,
   with its channel's pitch bend, split_tune and split_octave; a drum's drum_pitch), the sample, the
   level (x the part's effective_volume), pan 70 (right) and key on. */
void take_voice_screen_1(uint8_t velocity_then_timeout, struct midi_part *part)
{
	uint8_t channel = 0, drum_timeout = 0, layer_voice = 0, oldest_order = 0, order = 0, pitch_octave = 0, stored_note = 0, voice_channel = 0, voice_note = 0, voices_left = 0;
	uint16_t pitch = 0, tune = 0, voice_size = 0;
	uint16_t *bend_entry = NULL;
	const uint16_t *const *pitch_table_entry = NULL;
	const uint16_t *pitch_entry = NULL;
	struct voice *new_voice_field = NULL, *ordered_voice = NULL, *voice = NULL;
	struct voice *pushed_voice = NULL, *pushed_oldest = NULL;
	uint16_t bent_pitch = 0;
	uint8_t event_sample = 0;
	uint16_t event_pitch = 0;

	drum_timeout = (uint8_t)velocity_then_timeout;
	voice = sound_host->next_voice;
	voice_size = 9u;
	voices_left = 0x18u;
	for (;;)
	{
		if (voice == &sound->voices[24])
			voice = reset_next_voice();
		oldest_order = 0u;
		if (0u == voice->flags)
		{
			pushed_voice = voice;
			sound_host->next_voice = voice + 1;
			new_voice_field = pushed_voice;
			break;
		}
		voice++;
		voices_left--;
		if (voices_left != 0u)
			continue;
		ordered_voice = &sound->voices[0];
		voices_left = 0x18u;
		for (;;)
		{
			if (oldest_order == ordered_voice->allocation_order)
			{
				ordered_voice->allocation_order = 0x18u;
				pushed_oldest = ordered_voice;
				ordered_voice = &sound->voices[0];
				voices_left = 0x18u;
				break;
			}
			ordered_voice++;
			voices_left--;
			if (voices_left == 0u)
				return;
		}
		do
		{
			ordered_voice->allocation_order--;
			ordered_voice++;
			voices_left--;
		} while (voices_left != 0u);
		sound->sampled_voices_used--;
		new_voice_field = pushed_oldest;
		break;
	}
	new_voice_field->flags = 0x40u;
	if (part->program < 0xF0u)
	{
		layer_voice = new_voice_field->layer_voice;
		stored_note = sound->note_code;
		new_voice_field->note = stored_note;
		voice_note = stored_note;
		channel = sound->screen_1_midi_status & 0xFu;
		new_voice_field->midi_channel = channel;
		voice_channel = channel;
		new_voice_field->level = sound->note_level;
		order = sound->sampled_voices_used;
		new_voice_field->allocation_order = order;
		sound->sampled_voices_used = order + 1u;
		new_voice_field->tune = sound->split_tune;
		new_voice_field->octave_shift = sound->split_octave;
		bend_entry = &sound->screen_1_pitch_bends[voice_channel & 0x7Fu];
		tune = sound->split_tune;
		bent_pitch = bend_entry[0] + tune;
		pitch_table_entry = &sample_pitch_tables[voice_note & 0xFu];
		pitch_entry = pitch_table_entry[0] + (int16_t)bent_pitch;
		pitch = pitch_entry[0];
		pitch = (pitch & 0xFFu) | ((uint32_t)(uint8_t)((voice_note & ~0xFu) + (pitch >> 8)) << 8);
		pitch_octave = sound->split_octave + (pitch >> 8);
	}
	else
	{
		new_voice_field->flags |= 0x10u;
		layer_voice = new_voice_field->layer_voice;
		new_voice_field->note = sound->note_code;
		new_voice_field->midi_channel = sound->screen_1_midi_status & 0xFu;
		new_voice_field->drum_timeout = drum_timeout;
		new_voice_field->level = sound->note_level;
		if ((sound->screen_1_midi_status & 0xFu) == 0xFu)
		{
			order = sound->sampled_voices_used;
			new_voice_field->allocation_order = order;
			sound->sampled_voices_used = order + 1u;
		}
		else
			new_voice_field->allocation_order = 0xFFu;
		pitch_octave = sound->drum_pitch;
		pitch = 0u;
	}
	event_pitch = ((uint32_t)pitch_octave << 8) | (uint8_t)pitch;
	event_sample = sound->sample_or_patch;
	sampled_note_on(layer_voice, 0u, event_pitch, event_sample, sound->note_level, part->effective_volume);
}

/* Releases a note of screen 1 (note off, or a note on at velocity 0: play_midi_message_screen_1 goes on
   to it): drum notes (program F0 on) ignore it; the voice playing the note on its channel (a synthesizer
   voice for a synthesizer instrument, else a sampled one; screen 1's, sounding, not held) is held (flags
   bit 1) while the channel's sustain pedal is down, else the sampled voice gets the stop flag (bit 0)
   and the synthesizer voice is freed and keyed off. */
void release_note_screen_1(struct midi_part *part)
{
	uint8_t channel = 0, channel_index = 0, flags = 0, program = 0, voices_left = 0;
	uint16_t voice_size = 0;
	const uint8_t *instrument = NULL;
	struct voice *voice = NULL;

	program = part->program;
	if (program >= 0xF0u)
		return;
	instrument = instruments[program];
	if (((instrument[0] >> 1) & 1u) != 0u)
	{
		voice = &sound->voices[24];
		voice_size = 9u;
		voices_left = 6u;
		channel = sound->screen_1_midi_status & 0xFu;
		for (;;)
		{
			if (channel == voice->midi_channel)
			{
				channel_index = channel;
				if (sound->note_code == voice->note)
				{
					flags = voice->flags;
					if (((flags >> 1) & 1u) == 0u && ((flags >> 3) & 1u) == 0u && (flags & 0x7Fu) != 0u)
						break;
				}
				channel = (uint8_t)channel_index;
			}
			voice++;
			voices_left--;
			if (voices_left == 0u)
				return;
		}
		if (sound->screen_1_channel_controls[channel_index] >> 7 == 0u)
		{
			voice->flags = 0u;
			voice->midi_channel = 0u;
			synth_note_off(voice->layer_voice & 7u);
			return;
		}
		voice->flags |= 2u;
		return;
	}
	voice = &sound->voices[0];
	voice_size = 9u;
	voices_left = 0x18u;
	channel = sound->screen_1_midi_status & 0xFu;
	for (;;)
	{
		if (channel == voice->midi_channel)
		{
			channel_index = channel;
			if (sound->note_code == voice->note)
			{
				flags = voice->flags;
				if (((flags >> 1) & 1u) == 0u && ((flags >> 3) & 1u) == 0u && (flags & 0x7Fu) != 0u)
					break;
			}
			channel = (uint8_t)channel_index;
		}
		voice++;
		voices_left--;
		if (voices_left == 0u)
			return;
	}
	if (sound->screen_1_channel_controls[channel_index] >> 7 == 0u)
	{
		voice->flags |= 1u;
		return;
	}
	voice->flags |= 2u;
}

/* Retunes a sounding voice after a pitch bend of screen 1: a synthesizer voice through
   retune_synth_voice; a sampled voice gets its note's pitch again from sample_pitch_tables[semitone] at
   pitch_bend + its tune, its octave + octave_shift. The same code as retune_voice_screen_2. */
void retune_voice_screen_1(struct voice *voice)
{
	uint8_t layer_voice = 0, note = 0;
	uint16_t bend = 0, pitch = 0, tune = 0;
	const uint16_t *const *pitch_table_entry = NULL;
	const uint16_t *pitch_entry = NULL;

	layer_voice = voice->layer_voice;
	if (layer_voice >> 7 != 0u)
	{
		retune_synth_voice(voice, layer_voice);
		return;
	}
	note = voice->note;
	pitch_table_entry = &sample_pitch_tables[note & 0xFu];
	bend = sound->pitch_bend;
	pitch_entry = pitch_table_entry[0] + (int16_t)bend;
	tune = voice->tune;
	pitch_entry = pitch_entry + (int16_t)tune;
	pitch = pitch_entry[0];
	pitch = (pitch & 0xFFu) | ((uint32_t)(uint8_t)((note & ~0xFu) + (pitch >> 8)) << 8);
	sampled_retune(voice->layer_voice, (uint16_t)(((uint32_t)(uint8_t)(voice->octave_shift + (pitch >> 8)) << 8) | (uint8_t)pitch));
}

/* CC 1 of screen 1 for a sounding voice of the channel: a sampled voice gets the vibrato
   voice_modulation | the part's lfo_frequency. For a synthesizer voice the program means the right side
   (40) | the depth, but takes the channel from voices_left, the caller's count of voices left, instead
   of the voice's layer_voice, and leaves that value where the count was, so the caller's walk goes on
   past the 30 voices. */
void set_voice_modulation_screen_1(struct voice *voice, struct midi_part *part, uint16_t *p_voices_left, struct voice **p_voice)
{
	uint16_t voices_left = (uint16_t)*p_voices_left;
	uint8_t count_as_channel = 0, count_left = 0, handed_back = 0, layer_voice = 0, sampled_count_low = 0, sides_and_depth = 0, synth_count_low = 0;
	uint8_t event_voice = 0, event_voice_2 = 0;

	count_left = (uint8_t)(voices_left >> 8);
	layer_voice = voice->layer_voice;
	if (layer_voice >> 7 != 0u)
	{
		count_as_channel = count_left;
		event_voice = count_as_channel;
		sound->synth_voice = count_as_channel;
		synth_count_low = (count_as_channel & 3u) - 0x4Cu;
		sides_and_depth = (sound->voice_modulation & 0x3Fu) | 0x40u;
		handed_back = sides_and_depth;
		synth_modulation(event_voice, sides_and_depth);
		voices_left = ((uint32_t)handed_back << 8) | synth_count_low;
	}
	else
	{
		event_voice_2 = layer_voice;
		sampled_count_low = 6u;
		sampled_vibrato(event_voice_2, sound->voice_modulation | part->lfo_frequency);
		voices_left = ((uint32_t)count_left << 8) | sampled_count_low;
	}
	*p_voices_left = voices_left;
	*p_voice = voice;
}

/* Moves screen_1_midi_read on by one and hands back the byte of screen 1's MIDI queue (midi_queues[0])
   there. */
void read_midi_byte_screen_1(uint16_t *p_midi_byte_copy, uint8_t *p_midi_byte)
{
	uint8_t midi_byte = 0;
	uint16_t midi_byte_copy = 0;

	sound->screen_1_midi_read++;
	midi_byte = sound->midi_queues[0].bytes[sound->screen_1_midi_read];
	midi_byte_copy = midi_byte;
	*p_midi_byte_copy = (*p_midi_byte_copy & 0xFF00u) | midi_byte_copy;
	*p_midi_byte = midi_byte;
}

/* Stops the sampled voices flagged to stop (flags bit 0), first thing each main loop pass: the voice is
   freed (flags and midi_channel 0) and keyed off; unless it was a drum note on a channel other than 15
   (which has no allocation order), sampled_voices_used goes down by one and the voices allocated after
   it move one down. */
void stop_flagged_voices(void)
{
	uint8_t key_off_value = 0, midi_channel = 0, own_order = 0, voice_flags = 0, voices_left = 0;
	uint16_t voice_size = 0;
	struct voice *voice = NULL, *voice_field = NULL;
	struct voice *pushed_voice = NULL;
	uint8_t saved_flags = 0, saved_voices_left = 0;
	uint8_t event_voice = 0;

	voice_field = &sound->voices[0];
	voice_size = 9u;
	voices_left = 0x18u;
	do
	{
		if (voice_field->flags & 1u)
		{
			saved_voices_left = voices_left;
			pushed_voice = voice_field;
			saved_flags = voice_field->flags;
			voice_field->flags = 0u;
			event_voice = voice_field->layer_voice;
			key_off_value = 0u;
			sampled_note_off(event_voice);
			midi_channel = voice_field->midi_channel;
			voice_field->midi_channel = key_off_value;
			voice_flags = saved_flags;
			if (midi_channel == 0xFu || ((voice_flags >> 4) & 1u) == 0u)
			{
				own_order = voice_field->allocation_order;
				sound->sampled_voices_used--;
				voice = &sound->voices[0];
				voice_size = 9u;
				voices_left = 0x18u;
				do
				{
					if (own_order < voice->allocation_order)
						voice->allocation_order--;
					voice++;
					voices_left--;
				} while (voices_left != 0u);
			}
			voice_field = pushed_voice;
			voices_left = saved_voices_left;
			voice_size = 9u;
		}
		voice_field++;
		voices_left--;
	} while (voices_left != 0u);
}

/* Hands back the high byte of value times the low byte of factor (8 x 8 bits, shift and add); the
   callers keep the product's high byte: a level or a volume scaled by another. */
uint16_t multiply_bytes(uint16_t factor, uint16_t value)
{
	uint32_t carry = 0;

	factor &= 0xFFu;
	value &= ~0xFFu;
	carry = (int16_t)value < 0;
	value = value * 2u;
	if (carry)
		value += factor;
	carry = (int16_t)value < 0;
	value = value * 2u;
	if (carry)
		value += factor;
	carry = (int16_t)value < 0;
	value = value * 2u;
	if (carry)
		value += factor;
	carry = (int16_t)value < 0;
	value = value * 2u;
	if (carry)
		value += factor;
	carry = (int16_t)value < 0;
	value = value * 2u;
	if (carry)
		value += factor;
	carry = (int16_t)value < 0;
	value = value * 2u;
	if (carry)
		value += factor;
	carry = (int16_t)value < 0;
	value = value * 2u;
	if (carry)
		value += factor;
	carry = (int16_t)value < 0;
	value = value * 2u;
	if (carry == 0u)
		return value;
	value += factor;
	return value;
}

/* Puts next_voice back on the first voice and hands it back: the free voice search wraps after the 24
   sampled voices. */
struct voice *reset_next_voice(void)
{
	struct voice *first_voice = NULL;

	first_voice = &sound->voices[0];
	sound_host->next_voice = &sound->voices[0];
	return first_voice;
}

/* As handle_midi_message_screen_1 for screen 2: screen_2_midi_count, screen_2_midi_status,
   screen_2_midi_read, screen 2's parts (midi_part 13-25), play_midi_message_screen_2 and
   skip_midi_data_screen_2. */
void handle_midi_message_screen_2(void)
{
	uint8_t parts_left = 0, status = 0;
	uint16_t channel_and_index = 0, message_byte = 0;
	struct midi_part *part = NULL;
	uint8_t saved_parts_left = 0, saved_message_byte = 0;
	uint16_t saved_channel_and_index = 0;

	if (sound->screen_pages[1].midi_count == 0u)
		return;
	sound->screen_pages[1].midi_count--;
	read_midi_byte_screen_2(&message_byte, &status);
	if (status >> 7 == 0u)
		status = sound->screen_2_midi_status;
	else
		sound->screen_2_midi_status = status;
	channel_and_index = ((status & 0xFu) << 8) | sound->screen_2_midi_read;
	parts_left = 0xDu;
	part = &sound->midi_parts[13];
	do
	{
		if (part->flags >> 7 && channel_and_index >> 8 == part->midi_channel)
		{
			saved_parts_left = parts_left;
			saved_message_byte = (uint8_t)message_byte;
			saved_channel_and_index = channel_and_index;
			play_midi_message_screen_2((uint8_t)message_byte, part);
			channel_and_index = saved_channel_and_index;
			message_byte = saved_message_byte;
			parts_left = saved_parts_left;
			sound->screen_2_midi_read = (uint8_t)channel_and_index;
		}
		part++;
		parts_left--;
	} while (parts_left != 0u);
	skip_midi_data_screen_2((uint8_t)message_byte);
}

/* As skip_midi_data_screen_1 on screen_2_midi_read and screen_2_midi_status. */
void skip_midi_data_screen_2(uint8_t first_byte)
{
	uint8_t event = 0;

	if ((uint8_t)first_byte >> 7 != 0u)
	{
		event = first_byte & 0xF0u;
		sound->screen_2_midi_read++;
	}
	else
		event = sound->screen_2_midi_status & ~0xFu;
	if (event == 0xC0u)
		return;
	if (event == 0xD0u)
		return;
	sound->screen_2_midi_read++;
}

/* As play_midi_message_screen_1 for screen 2's queue and parts: its voices get flags bit 3 (48), and it
   only touches voices with that bit (screen 1's only those without); its notes play its own set of the
   samples, on the left; its channels' state is screen_2_channel_controls and screen_2_pitch_bends; CC 10
   sets screen_2_music_volume and CC 20 screen 2's set of the samples (sets_by_screen bits 3-5). */
void play_midi_message_screen_2(uint8_t message_byte, struct midi_part *part)
{
	uint32_t carry = 0;
	uint8_t bend = 0, bend_low = 0, bend_range = 0, bend_sign = 0, bend_steps = 0, channel = 0, channel_index = 0, channels_left = 0, control_value = 0, controller = 0, controller_number = 0, controls = 0, depth = 0, drum_note = 0, effective_volume = 0, event = 0, factor = 0, first_data_byte = 0, flags = 0, ignored8 = 0, layer_voice = 0, level = 0, midi_byte = 0, midi_channel = 0, midi_note = 0, modulation_depth = 0, new_sets = 0, note = 0, note_to_mark = 0, old_controls = 0, part_program = 0, parts_left = 0, pitch_bend_high = 0, pitch_bend_low = 0, rounded_volume = 0, sample = 0, sounding_voice = 0, stored_note = 0, transposed_note = 0, velocity_then_timeout = 0, velocity_then_timeout_2 = 0, voice_channel = 0, voice_note = 0, voices_left = 0, volume = 0, volume_scale = 0;
	uint16_t bend_byte = 0, bend_index = 0, channel_offset = 0, ignored16 = 0, kept_channel = 0, level_product = 0, midi_byte_copy = 0, note_index = 0, scaled_part_volume = 0, velocity_copy = 0, velocity_index = 0, voice_size = 0, voices_left_pair = 0, volume_product = 0;
	const uint8_t *step_table = NULL;
	uint8_t *controls_entry = NULL;
	const uint8_t *kit_note = NULL;
	const uint8_t *instrument = NULL;
	struct midi_part *music_part = NULL;
	uint16_t *bend_entry = NULL, *pitch_bends = NULL;
	const uint8_t *sound_set = NULL;
	struct voice *voice = NULL, *voice_2 = NULL, *voice_field = NULL;
	struct voice *pushed_voice_field = NULL, *pushed_music_voice = NULL;
	uint8_t saved_channel = 0, saved_parts_left = 0;
	uint8_t negated_bend = 0, negated_step = 0, modulation_wheel = 0, wheel_halved = 0, wheel_quartered = 0, part_volume = 0, music_volume = 0;

	first_data_byte = (uint8_t)message_byte;
	event = sound->screen_2_midi_status & ~0xFu;
	if (event == 0x90u)
	{
		if (first_data_byte >> 7)
		{
			read_midi_byte_screen_2(&midi_byte_copy, &ignored8);
			first_data_byte = (uint8_t)midi_byte_copy;
		}
		midi_note = first_data_byte;
		transposed_note = part->transpose + first_data_byte;
		sound->note_number = transposed_note;
		sound->note_code = note_codes[transposed_note];
		read_midi_byte_screen_2(&velocity_copy, &midi_byte);
		if (midi_byte == 0u)
		{
			release_note_screen_2(part);
			return;
		}
		velocity_index = midi_byte;
		sound->note_level = velocity_levels[velocity_index];
		part_program = part->program;
		if (part_program < 0xF0u)
		{
			instrument = instruments[part_program];
			if (((instrument[0] >> 1) & 1u) != 0u)
			{
				sound->sample_or_patch = instrument[2];
				voice = &sound->voices[24];
				voice_size = 9u;
				voices_left = 6u;
				while (voice->flags != 0u)
				{
					voice++;
					voices_left--;
					if (voices_left == 0u)
						return;
				}
				voice->flags = 0x48u;
				sound->synth_voice = voice->layer_voice & 7u;
				stored_note = sound->note_code;
				voice->note = stored_note;
				voice_note = stored_note;
				channel = sound->screen_2_midi_status & 0xFu;
				voice->midi_channel = channel;
				voice_channel = channel;
				level = sound->note_level;
				voice->level = level;
				level_product = (uint32_t)level << 8;
				effective_volume = part->effective_volume;
				level_product = multiply_bytes(effective_volume, level_product);
				sound->note_level = 0x7Fu - ((uint16_t)((uint32_t)((level_product >> 8) >> 1) << 8) >> 8);
				channel_offset = voice_channel;
				sound->voice_modulation = (sound->screen_2_channel_controls[channel_offset] & 0xFu) | 0x80u;
				pitch_bends = &sound->screen_2_pitch_bends[0];
				note = voice_note;
				start_synth_note(note, channel_offset, pitch_bends);
				return;
			}
			for (;;)
			{
				instrument++;
				if (sound->note_number <= instrument[0])
					break;
				instrument += 3;
			}
			instrument++;
			sound->sample_or_patch = instrument[0];
			instrument++;
			sound->split_tune = instrument[0];
			sound->split_octave = instrument[1];
			take_voice_screen_2((uint8_t)velocity_copy, part);
			return;
		}
		part_program += 0x10u;
		kit_note = drum_kits[part_program];
		note_index = midi_note;
		kit_note = kit_note + note_index * 3u;
		sound->drum_pitch = kit_note[0];
		kit_note++;
		velocity_then_timeout = kit_note[0];
		sample = kit_note[1];
		sound->sample_or_patch = sample;
		if (sample == 0xFFu)
			return;
		if ((sound->screen_2_midi_status & 0xFu) == 0xFu)
		{
			drum_note = midi_note;
			if (drum_note == 0x2Cu || drum_note == 0x2Au)
			{
				velocity_then_timeout_2 = velocity_then_timeout;
				cut_open_hi_hat_screen_2(velocity_then_timeout_2, part);
				return;
			}
		}
		velocity_then_timeout_2 = velocity_then_timeout;
		take_voice_screen_2(velocity_then_timeout_2, part);
		return;
	}
	if (event == 0x80u)
	{
		if (first_data_byte >> 7)
		{
			read_midi_byte_screen_2(&midi_byte_copy, &ignored8);
			first_data_byte = (uint8_t)midi_byte_copy;
		}
		sound->note_code = note_codes[(uint8_t)(part->transpose + first_data_byte)];
		sound->screen_2_midi_read++;
		release_note_screen_2(part);
		return;
	}
	if (event == 0xE0u)
	{
		if (first_data_byte >> 7)
		{
			read_midi_byte_screen_2(&midi_byte_copy, &ignored8);
			first_data_byte = (uint8_t)midi_byte_copy;
		}
		bend_low = first_data_byte;
		read_midi_byte_screen_2(&ignored16, &midi_byte);
		carry = midi_byte & 1u;
		bend_sign = midi_byte >> 1;
		bend = bend_low;
		if (carry)
			bend |= 0x80u;
		carry = bend_sign & 1u;
		bend_sign = bend_sign >> 1;
		bend = (bend >> 1) | (carry << 7);
		carry = bend_sign & 1u;
		bend_sign = bend_sign >> 1;
		bend = (bend >> 1) | (carry << 7);
		carry = bend_sign & 1u;
		bend_sign = bend_sign >> 1;
		bend = (bend >> 1) | (carry << 7);
		carry = bend_sign & 1u;
		bend_sign = bend_sign >> 1;
		bend = (bend >> 1) | (carry << 7);
		carry = bend_sign & 1u;
		bend_sign = bend_sign >> 1;
		bend = (bend >> 1) | (carry << 7);
		if ((bend_sign & 1u) == 0u)
		{
			negated_bend = ~bend + 1u;
			bend = negated_bend;
			if (negated_bend == 0u)
				bend--;
		}
		bend_index = bend;
		bend_range = part->bend_range;
		step_table = bend_range_tables[bend_range];
		bend_steps = step_table[bend_index];
		carry = bend_sign & 1u;
		bend_sign = bend_sign >> 1;
		if (carry == 0u)
		{
			bend_sign--;
			negated_step = ~bend_steps + 1u;
			bend_steps = negated_step;
			if (negated_step == 0u)
				bend_steps--;
		}
		pitch_bend_high = bend_sign;
		pitch_bend_low = bend_steps;
		sound->pitch_bend = ((uint32_t)pitch_bend_high << 8) | pitch_bend_low;
		bend_entry = &sound->screen_2_pitch_bends[sound->screen_2_midi_status & 0xFu];
		bend_entry[0] = pitch_bend_low | ((uint32_t)pitch_bend_high << 8);
		voice_2 = &sound->voices[0];
		voices_left = 0x1Eu;
		channel = sound->screen_2_midi_status & 0xFu;
		do
		{
			if (channel == voice_2->midi_channel)
			{
				saved_channel = channel;
				flags = voice_2->flags;
				if ((flags >> 3) & 1u && (flags & 0x7Fu) != 0u)
					retune_voice_screen_2(voice_2);
				channel = saved_channel;
			}
			voice_2++;
			voices_left--;
		} while (voices_left != 0u);
		return;
	}
	if (event == 0xB0u)
	{
		if (first_data_byte >> 7)
		{
			read_midi_byte_screen_2(&midi_byte_copy, &ignored8);
			first_data_byte = (uint8_t)midi_byte_copy;
		}
		controller_number = first_data_byte;
		read_midi_byte_screen_2(&midi_byte_copy, &ignored8);
		control_value = (uint8_t)midi_byte_copy;
		controller = controller_number;
		carry = controller == 0u;
		if (controller == 1u)
		{
			modulation_wheel = control_value;
			depth = (modulation_wheel >> 1) | (carry << 7);
			carry = modulation_wheel & 1u;
			wheel_halved = depth;
			depth = (wheel_halved >> 1) | (carry << 7);
			carry = wheel_halved & 1u;
			wheel_quartered = depth;
			depth = (wheel_quartered >> 1) | (carry << 7);
			carry = wheel_quartered & 1u;
			depth = ((depth >> 1) | (carry << 7)) & 7u;
			modulation_depth = depth;
			sound->voice_modulation = depth;
			controls_entry = &sound->screen_2_channel_controls[sound->screen_2_midi_status & 0xFu];
			controls = controls_entry[0];
			old_controls = controls;
			if ((controls & 0x7Fu) == modulation_depth)
				return;
			controls_entry[0] = (old_controls & 0x80u) | modulation_depth;
			voice = &sound->voices[0];
			voices_left = 0x1Eu;
			channel = sound->screen_2_midi_status & 0xFu;
			do
			{
				if (channel == voice->midi_channel)
				{
					kept_channel = (uint32_t)channel << 8;
					flags = voice->flags;
					if ((flags >> 3) & 1u && (flags & 0x7Fu) != 0u)
					{
						voices_left_pair = (uint32_t)voices_left << 8;
						set_voice_modulation_screen_2(voice, part, &voices_left_pair, &voice);
						voices_left = (uint8_t)(voices_left_pair >> 8);
					}
					channel = (uint8_t)(kept_channel >> 8);
				}
				voice++;
				voices_left--;
			} while (voices_left != 0u);
			return;
		}
		if (controller == 7u)
		{
			part_volume = control_value * 2u;
			volume = part_volume;
			if (part_volume != 0u)
				volume++;
			part->volume = volume;
			scaled_part_volume = (uint32_t)volume << 8;
			volume_scale = 0xFFu;
			if ((part->flags & 1u) == 0u)
				volume_scale = sound->screen_2_music_volume;
			factor = volume_scale;
			scaled_part_volume = multiply_bytes(factor, scaled_part_volume);
			rounded_volume = (uint8_t)(scaled_part_volume >> 8);
			if (rounded_volume != 0u)
				rounded_volume++;
			part->effective_volume = rounded_volume;
			voice_field = &sound->voices[0];
			voices_left = 0x1Eu;
			do
			{
				pushed_voice_field = voice_field;
				if ((voice_field->flags >> 6) & 1u && (voice_field->flags >> 3) & 1u)
				{
					if ((sound->screen_2_midi_status & 0xFu) == voice_field->midi_channel)
					{
						sounding_voice = voice_field->layer_voice;
						if (sounding_voice >> 7 == 0u)
							sampled_level(sounding_voice, (uint16_t)((uint32_t)voice_field->level << 8) >> 8, part->effective_volume);
						else
						{
							layer_voice = sounding_voice;
							apply_synth_channel_volume(layer_voice, voice_field, part);
						}
					}
				}
				voice_field = pushed_voice_field + 1;
				voices_left--;
			} while (voices_left != 0u);
			return;
		}
		if (controller == 0x10u)
		{
			music_volume = control_value * 2u;
			volume = music_volume;
			if (music_volume != 0u)
				volume++;
			sound->screen_2_music_volume = volume;
			music_part = &sound->midi_parts[13];
			parts_left = 8u;
			do
			{
				saved_parts_left = parts_left;
				scaled_part_volume = (uint32_t)music_part->volume << 8;
				volume_scale = 0xFFu;
				if ((music_part->flags & 1u) == 0u)
					volume_scale = sound->screen_2_music_volume;
				factor = volume_scale;
				scaled_part_volume = multiply_bytes(factor, scaled_part_volume);
				rounded_volume = (uint8_t)(scaled_part_volume >> 8);
				if (rounded_volume != 0u)
					rounded_volume++;
				music_part->effective_volume = rounded_volume;
				voice_field = &sound->voices[0];
				voices_left = 0x1Eu;
				do
				{
					pushed_music_voice = voice_field;
					if (music_part->midi_channel == voice_field->midi_channel)
					{
						if ((voice_field->flags >> 6) & 1u && (voice_field->flags >> 3) & 1u)
						{
							sounding_voice = voice_field->layer_voice;
							if (sounding_voice >> 7 == 0u)
								sampled_level(sounding_voice, (uint16_t)((uint32_t)voice_field->level << 8) >> 8, music_part->effective_volume);
							else
							{
								layer_voice = sounding_voice;
								apply_synth_music_volume(layer_voice, voice_field, music_part);
							}
						}
					}
					voice_field = pushed_music_voice + 1;
					voices_left--;
				} while (voices_left != 0u);
				music_part++;
				parts_left = saved_parts_left - 1u;
			} while (parts_left != 0u);
			return;
		}
		if (controller == 0x40u)
		{
			if (control_value >= 0x40u)
			{
				controls_entry = &sound->screen_2_channel_controls[sound->screen_2_midi_status & 0xFu];
				controls_entry[0] |= 0x80u;
				return;
			}
			voice_2 = &sound->voices[0];
			voice_size = 9u;
			voices_left = 0x1Eu;
			channel = sound->screen_2_midi_status & 0xFu;
			do
			{
				if (channel == voice_2->midi_channel)
				{
					channel_index = channel;
					flags = voice_2->flags;
					if ((flags >> 1) & 1u && (flags >> 3) & 1u)
					{
						if (voice_2->layer_voice >> 7 == 0u)
							voice_2->flags |= 1u;
						else
							stop_synth_voice(voice_2);
					}
					channel = (uint8_t)channel_index;
				}
				voice_2++;
				voices_left--;
			} while (voices_left != 0u);
			controls_entry = &sound->screen_2_channel_controls[sound->screen_2_midi_status & 0xFu];
			controls_entry[0] &= 0x7Fu;
			return;
		}
		if (controller == 0x7Bu)
		{
			channel = sound->screen_2_midi_status & 0xFu;
			voice = &sound->voices[0];
			voice_size = 9u;
			voices_left = 0x18u;
			do
			{
				if ((voice->flags >> 6) & 1u && (voice->flags >> 3) & 1u)
				{
					if (channel != voice->midi_channel)
					{
					}
					else
						voice->flags |= 1u;
				}
				voice++;
				voices_left--;
			} while (voices_left != 0u);
			return;
		}
		if (controller == 0x50u)
		{
			if (control_value == 0x7Eu)
			{
				voice = &sound->voices[0];
				voice_size = 9u;
				voices_left = 0x18u;
				do
				{
					if ((voice->flags >> 3) & 1u && (voice->flags >> 6) & 1u)
					{
						if (((voice->flags >> 4) & 1u) == 0u)
							voice->flags |= 1u;
						else
						{
							midi_channel = voice->midi_channel;
							if (midi_channel == 0xFu)
								voice->flags |= 1u;
						}
					}
					voice++;
					voices_left--;
				} while (voices_left != 0u);
			}
			else
			{
				voice = &sound->voices[0];
				voice_size = 9u;
				voices_left = 0x18u;
				do
				{
					if ((voice->flags >> 3) & 1u && (voice->flags >> 6) & 1u)
						voice->flags |= 1u;
					voice++;
					voices_left--;
				} while (voices_left != 0u);
			}
			controls_entry = &sound->screen_2_channel_controls[0];
			channels_left = 0x10u;
			do
			{
				controls_entry[0] = 0u;
				controls_entry++;
				channels_left--;
			} while (channels_left != 0u);
			bend_byte = 0u;
			channels_left = 0x10u;
			do
			{
				set_halfword_byte(sound->screen_2_pitch_bends, bend_byte, 0u);
				bend_byte++;
				channels_left--;
			} while (channels_left != 0u);
			return;
		}
		if (controller == 0x20u)
		{
			sound_set = part_templates[control_value];
			copy_from_data(&sound->midi_parts[13], sound_set, 0x50u);
			new_sets = (sound->sets_by_screen & 7u) | ((((uint32_t)sound_set[80] << 1) << 1) << 1);
			sample_sets(new_sets);
			sound->sets_by_screen = new_sets;
			music_part = &sound->midi_parts[13];
			parts_left = 8u;
			do
			{
				volume_product = (uint32_t)music_part->volume << 8;
				volume_scale = 0xFFu;
				if ((music_part->flags & 1u) == 0u)
					volume_scale = sound->screen_2_music_volume;
				factor = volume_scale;
				volume_product = multiply_bytes(factor, volume_product);
				rounded_volume = (uint8_t)(volume_product >> 8);
				if (rounded_volume != 0u)
					rounded_volume++;
				music_part->effective_volume = rounded_volume;
				music_part++;
				parts_left--;
			} while (parts_left != 0u);
			return;
		}
		if (controller != 0x51u)
			return;
		note_to_mark = note_codes[control_value];
		voice = &sound->voices[0];
		voices_left = 0x18u;
		do
		{
			if ((voice->flags >> 6) & 1u && (voice->flags >> 3) & 1u)
			{
				if (note_to_mark != voice->note)
				{
				}
				else
				{
					if ((sound->screen_2_midi_status & 0xFu) != voice->midi_channel)
					{
					}
					else
						voice->flags |= 1u;
				}
			}
			voice++;
			voices_left--;
		} while (voices_left != 0u);
		return;
	}
	if (event == 0xC0u)
	{
		if (first_data_byte >> 7)
		{
			read_midi_byte_screen_2(&midi_byte_copy, &ignored8);
			first_data_byte = (uint8_t)midi_byte_copy;
		}
		part->program = first_data_byte;
		return;
	}
	if (event == 0xD0u || event == 0xA0u)
	{
		skip_midi_data_screen_2(message_byte);
		return;
	}
}

/* As cut_open_hi_hat_screen_1 for screen 2's voices (flags bit 3); then take_voice_screen_2. */
void cut_open_hi_hat_screen_2(uint8_t velocity_then_timeout, struct midi_part *part)
{
	uint8_t midi_channel = 0, voices_left = 0;
	uint16_t voice_size = 0;
	struct voice *voice = NULL;

	voice = &sound->voices[0];
	voice_size = 9u;
	voices_left = 0x18u;
	do
	{
		if (voice->note == 0xCAu)
		{
			midi_channel = voice->midi_channel;
			if (midi_channel == 0xFu)
			{
				if ((voice->flags >> 6) & 1u && (voice->flags >> 3) & 1u)
					voice->flags |= 1u;
			}
		}
		voice++;
		voices_left--;
	} while (voices_left != 0u);
	take_voice_screen_2(velocity_then_timeout, part);
}

/* As take_voice_screen_1 for a note of screen 2 (play_midi_message_screen_2 and cut_open_hi_hat_screen_2
   go on to it): its voice gets flags bit 3 (48), plays the samples from 100 on and pans left (90). */
void take_voice_screen_2(uint8_t velocity_then_timeout, struct midi_part *part)
{
	uint8_t channel = 0, drum_timeout = 0, layer_voice = 0, oldest_order = 0, order = 0, pitch_octave = 0, stored_note = 0, voice_channel = 0, voice_note = 0, voices_left = 0;
	uint16_t pitch = 0, tune = 0, voice_size = 0;
	uint16_t *bend_entry = NULL;
	const uint16_t *const *pitch_table_entry = NULL;
	const uint16_t *pitch_entry = NULL;
	struct voice *new_voice_field = NULL, *ordered_voice = NULL, *voice = NULL;
	struct voice *pushed_voice = NULL, *pushed_oldest = NULL;
	uint16_t bent_pitch = 0;
	uint8_t event_sample = 0;
	uint16_t event_pitch = 0;

	drum_timeout = (uint8_t)velocity_then_timeout;
	voice = sound_host->next_voice;
	voice_size = 9u;
	voices_left = 0x18u;
	for (;;)
	{
		if (voice == &sound->voices[24])
			voice = reset_next_voice();
		oldest_order = 0u;
		if (0u == voice->flags)
		{
			pushed_voice = voice;
			sound_host->next_voice = voice + 1;
			new_voice_field = pushed_voice;
			break;
		}
		voice++;
		voices_left--;
		if (voices_left != 0u)
			continue;
		ordered_voice = &sound->voices[0];
		voices_left = 0x18u;
		for (;;)
		{
			if (oldest_order == ordered_voice->allocation_order)
			{
				ordered_voice->allocation_order = 0x18u;
				pushed_oldest = ordered_voice;
				ordered_voice = &sound->voices[0];
				voices_left = 0x18u;
				break;
			}
			ordered_voice++;
			voices_left--;
			if (voices_left == 0u)
				return;
		}
		do
		{
			ordered_voice->allocation_order--;
			ordered_voice++;
			voices_left--;
		} while (voices_left != 0u);
		sound->sampled_voices_used--;
		new_voice_field = pushed_oldest;
		break;
	}
	new_voice_field->flags = 0x48u;
	if (part->program < 0xF0u)
	{
		layer_voice = new_voice_field->layer_voice;
		stored_note = sound->note_code;
		new_voice_field->note = stored_note;
		voice_note = stored_note;
		channel = sound->screen_2_midi_status & 0xFu;
		new_voice_field->midi_channel = channel;
		voice_channel = channel;
		new_voice_field->level = sound->note_level;
		order = sound->sampled_voices_used;
		new_voice_field->allocation_order = order;
		sound->sampled_voices_used = order + 1u;
		new_voice_field->tune = sound->split_tune;
		new_voice_field->octave_shift = sound->split_octave;
		bend_entry = &sound->screen_2_pitch_bends[voice_channel & 0x7Fu];
		tune = sound->split_tune;
		bent_pitch = bend_entry[0] + tune;
		pitch_table_entry = &sample_pitch_tables[voice_note & 0xFu];
		pitch_entry = pitch_table_entry[0] + (int16_t)bent_pitch;
		pitch = pitch_entry[0];
		pitch = (pitch & 0xFFu) | ((uint32_t)(uint8_t)((voice_note & ~0xFu) + (pitch >> 8)) << 8);
		pitch_octave = sound->split_octave + (pitch >> 8);
	}
	else
	{
		new_voice_field->flags |= 0x10u;
		layer_voice = new_voice_field->layer_voice;
		new_voice_field->note = sound->note_code;
		new_voice_field->midi_channel = sound->screen_2_midi_status & 0xFu;
		new_voice_field->drum_timeout = drum_timeout;
		new_voice_field->level = sound->note_level;
		if ((sound->screen_2_midi_status & 0xFu) == 0xFu)
		{
			order = sound->sampled_voices_used;
			new_voice_field->allocation_order = order;
			sound->sampled_voices_used = order + 1u;
		}
		else
			new_voice_field->allocation_order = 0xFFu;
		pitch_octave = sound->drum_pitch;
		pitch = 0u;
	}
	event_pitch = ((uint32_t)pitch_octave << 8) | (uint8_t)pitch;
	event_sample = sound->sample_or_patch;
	sampled_note_on(layer_voice, 1u, event_pitch, event_sample, sound->note_level, part->effective_volume);
}

/* As release_note_screen_1 for screen 2's voices (flags bit 3) (play_midi_message_screen_2 goes on to
   it). */
void release_note_screen_2(struct midi_part *part)
{
	uint8_t channel = 0, channel_index = 0, flags = 0, program = 0, voices_left = 0;
	uint16_t voice_size = 0;
	const uint8_t *instrument = NULL;
	struct voice *voice = NULL;

	program = part->program;
	if (program >= 0xF0u)
		return;
	instrument = instruments[program];
	if (((instrument[0] >> 1) & 1u) != 0u)
	{
		voice = &sound->voices[24];
		voice_size = 9u;
		voices_left = 6u;
		channel = sound->screen_2_midi_status & 0xFu;
		for (;;)
		{
			if (channel == voice->midi_channel)
			{
				channel_index = channel;
				if (sound->note_code == voice->note)
				{
					flags = voice->flags;
					if (((flags >> 1) & 1u) == 0u && (flags >> 3) & 1u && (flags & 0x7Fu) != 0u)
						break;
				}
				channel = (uint8_t)channel_index;
			}
			voice++;
			voices_left--;
			if (voices_left == 0u)
				return;
		}
		if (sound->screen_2_channel_controls[channel_index] >> 7 == 0u)
		{
			voice->flags = 0u;
			voice->midi_channel = 0u;
			synth_note_off(voice->layer_voice & 7u);
			return;
		}
		voice->flags |= 2u;
		return;
	}
	voice = &sound->voices[0];
	voice_size = 9u;
	voices_left = 0x18u;
	channel = sound->screen_2_midi_status & 0xFu;
	for (;;)
	{
		if (channel == voice->midi_channel)
		{
			channel_index = channel;
			if (sound->note_code == voice->note)
			{
				flags = voice->flags;
				if (((flags >> 1) & 1u) == 0u && (flags >> 3) & 1u && (flags & 0x7Fu) != 0u)
					break;
			}
			channel = (uint8_t)channel_index;
		}
		voice++;
		voices_left--;
		if (voices_left == 0u)
			return;
	}
	if (sound->screen_2_channel_controls[channel_index] >> 7 == 0u)
	{
		voice->flags |= 1u;
		return;
	}
	voice->flags |= 2u;
}

/* The same code as retune_voice_screen_1, for screen 2's pitch bend. */
void retune_voice_screen_2(struct voice *voice)
{
	uint8_t layer_voice = 0, note = 0;
	uint16_t bend = 0, pitch = 0, tune = 0;
	const uint16_t *const *pitch_table_entry = NULL;
	const uint16_t *pitch_entry = NULL;

	layer_voice = voice->layer_voice;
	if (layer_voice >> 7 != 0u)
	{
		retune_synth_voice(voice, layer_voice);
		return;
	}
	note = voice->note;
	pitch_table_entry = &sample_pitch_tables[note & 0xFu];
	bend = sound->pitch_bend;
	pitch_entry = pitch_table_entry[0] + (int16_t)bend;
	tune = voice->tune;
	pitch_entry = pitch_entry + (int16_t)tune;
	pitch = pitch_entry[0];
	pitch = (pitch & 0xFFu) | ((uint32_t)(uint8_t)((note & ~0xFu) + (pitch >> 8)) << 8);
	sampled_retune(voice->layer_voice, (uint16_t)(((uint32_t)(uint8_t)(voice->octave_shift + (pitch >> 8)) << 8) | (uint8_t)pitch));
}

/* As set_voice_modulation_screen_1 for screen 2 (synthesizer: 80 | the depth, with the same mistake over
   the channel and the caller's count). */
void set_voice_modulation_screen_2(struct voice *voice, struct midi_part *part, uint16_t *p_voices_left, struct voice **p_voice)
{
	uint16_t voices_left = (uint16_t)*p_voices_left;
	uint8_t count_as_channel = 0, count_left = 0, handed_back = 0, layer_voice = 0, sampled_count_low = 0, sides_and_depth = 0, synth_count_low = 0;
	uint8_t event_voice = 0, event_voice_2 = 0;

	count_left = (uint8_t)(voices_left >> 8);
	layer_voice = voice->layer_voice;
	if (layer_voice >> 7 != 0u)
	{
		count_as_channel = count_left;
		event_voice = count_as_channel;
		sound->synth_voice = count_as_channel;
		synth_count_low = (count_as_channel & 3u) - 0x4Cu;
		sides_and_depth = (sound->voice_modulation & 0x3Fu) | 0x80u;
		handed_back = sides_and_depth;
		synth_modulation(event_voice, sides_and_depth);
		voices_left = ((uint32_t)handed_back << 8) | synth_count_low;
	}
	else
	{
		event_voice_2 = layer_voice;
		sampled_count_low = 6u;
		sampled_vibrato(event_voice_2, sound->voice_modulation | part->lfo_frequency);
		voices_left = ((uint32_t)count_left << 8) | sampled_count_low;
	}
	*p_voices_left = voices_left;
	*p_voice = voice;
}

/* Moves screen_2_midi_read on by one and hands back the byte of screen 2's MIDI queue (midi_queues[1])
   there. */
void read_midi_byte_screen_2(uint16_t *p_midi_byte_copy, uint8_t *p_midi_byte)
{
	uint8_t midi_byte = 0;
	uint16_t midi_byte_copy = 0;

	sound->screen_2_midi_read++;
	midi_byte = sound->midi_queues[1].bytes[sound->screen_2_midi_read];
	midi_byte_copy = midi_byte;
	*p_midi_byte_copy = (*p_midi_byte_copy & 0xFF00u) | midi_byte_copy;
	*p_midi_byte = midi_byte;
}
