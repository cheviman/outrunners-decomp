/**
 *    Name:        midi.c
 *    Description: the MIDI messages of each screen's queue for its parts: note on and off, pitch bend, controllers, programs; the voices they take
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    14-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the sound program decompiled into C by
 *    tools/decompile_sound.py, with the names of sound_symbols.txt.
 */
#include "sound.h"

/* Takes one message off the screen's MIDI queue each main loop pass, while the screen's midi_count is
   not 0: its first byte (read_midi_byte) is a new midi_status, or a data byte under the last one; every
   part of the screen (the 13 from midi_parts[13 x screen]) that plays (flags bit 7) on the message's
   channel gets it (play_midi_message), each reading from the same place (midi_read is put back after
   each); then skip_midi_data moves past the message. */
void handle_midi_message(uint8_t screen)
{
	uint8_t parts_left = 0, status = 0;
	struct midi_part *part = NULL;
	uint8_t message_byte = 0;
	uint8_t channel = 0, midi_read = 0;

	if (sound_screens[screen].midi_count == 0u)
		return;
	sound_screens[screen].midi_count--;
	status = read_midi_byte(screen);
	message_byte = status;
	if (status >> 7 == 0u)
		status = sound->midi_screens[screen].midi_status;
	else
		sound->midi_screens[screen].midi_status = status;
	channel = status & 0xFu;
	midi_read = sound->midi_screens[screen].midi_read;
	parts_left = 0xDu;
	part = &sound->midi_parts[0xDu * screen];
	do
	{
		if (part->flags >> 7 && channel == part->midi_channel)
		{
			play_midi_message(screen, message_byte, part);
			sound->midi_screens[screen].midi_read = midi_read;
		}
		part++;
		parts_left--;
	} while (parts_left != 0u);
	skip_midi_data(screen, message_byte);
}

/* Moves the screen's midi_read to the last byte of the message that starts with first_byte: past a
   status byte, then past one data byte for C0 and D0 (program change, channel pressure) and two for the
   others. play_midi_message does the same for A0 and D0, which play nothing (handle_midi_message puts
   the place back and skips the message itself). */
void skip_midi_data(uint8_t screen, uint8_t first_byte)
{
	uint8_t event = 0;

	if (first_byte >> 7 != 0u)
	{
		event = first_byte & 0xF0u;
		sound->midi_screens[screen].midi_read++;
	}
	else
		event = sound->midi_screens[screen].midi_status & ~0xFu;
	if (event == 0xC0u)
		return;
	if (event == 0xD0u)
		return;
	sound->midi_screens[screen].midi_read++;
}

/* Plays one MIDI message of the screen's queue for part, by midi_status: 90 note on (velocity 0: note
   off): note_number (+ transpose) and its note_code, note_level from the velocity; a drum kit (program
   F0 on, drum_kits) gives drum_pitch, the drum_timeout and the sample (FF: no sound), and on channel 15
   notes 2A and 2C (closed and pedal hi-hat) stop the screen's open hi-hat (note code CA); a synthesizer
   instrument (instruments' flags bit 1) takes a free synthesizer voice for start_synth_note, on the
   screen's sides (voice_modulation 40 << screen); else the instrument's key split for note_number gives
   sample_or_patch, split_tune and split_octave; the sampled voice is the next free one from next_voice,
   or the oldest (allocation_order 0) taken over; its record (flags 40 + 8 x screen, + 10 for a drum
   note), then the pitch, the sample, the level (x the part's effective_volume), on the screen's side
   (sampled_note_on's screen). 80 note off: drum notes ignore it; the sounding voice of the note on the
   channel gets the stop flag (a synthesizer one is freed and stopped), or is held (flags bit 1) while
   the sustain pedal is down. E0 pitch bend: through bend_range_tables[bend_range] into pitch_bend and
   the screen's pitch_bends, the channel's sounding voices retuned. B0 control change: 1 modulation
   (set_voice_modulation), 7 the part's volume, 10 the screen's music_volume for the 8 music parts, 40
   sustain pedal, 7B all notes off, 50 stops all of the screen's sampled voices (7E: all but drum notes
   on channels other than 15) and clears its channels' controls and half of their pitch bends, 20 a sound
   set (part_templates: the 8 music parts and the screen's set of the samples), 51 stops one note; a new
   volume reaches the sounding voices at once. C0 program change. A0 and D0 skipped. Each voice keeps its
   screen in flags bit 3: the walks over the voices take the screen's alone. */
void play_midi_message(uint8_t screen, uint8_t message_byte, struct midi_part *part)
{
	uint32_t carry = 0;
	uint8_t bend = 0, bend_low = 0, bend_range = 0, bend_sign = 0, bend_steps = 0, channel = 0, channel_index = 0, channels_left = 0, control_value = 0, controller = 0, controller_number = 0, controls = 0, depth = 0, drum_note = 0, effective_volume = 0, event = 0, factor = 0, first_data_byte = 0, flags = 0, layer_voice = 0, level = 0, midi_byte = 0, midi_channel = 0, midi_note = 0, modulation_depth = 0, new_sets = 0, note = 0, note_to_mark = 0, old_controls = 0, part_program = 0, parts_left = 0, pitch_bend_high = 0, pitch_bend_low = 0, rounded_volume = 0, sample = 0, sounding_voice = 0, stored_note = 0, transposed_note = 0, velocity_then_timeout = 0, voice_channel = 0, voice_note = 0, voices_left = 0, volume = 0, volume_scale = 0;
	uint16_t bend_byte = 0, bend_index = 0, channel_offset = 0, level_product = 0, note_index = 0, scaled_part_volume = 0, velocity_index = 0, volume_product = 0;
	const uint8_t *step_table = NULL;
	uint8_t *controls_entry = NULL;
	const struct drum_note *kit_note = NULL;
	const struct instrument *instrument = NULL;
	const struct key_split *split = NULL;
	struct midi_part *music_part = NULL;
	uint16_t *bend_entry = NULL, *pitch_bends = NULL;
	const uint8_t *sound_set = NULL;
	struct voice *voice = NULL, *voice_2 = NULL, *voice_field = NULL;
	uint8_t negated_bend = 0, negated_step = 0, part_volume = 0, music_volume = 0;

	first_data_byte = message_byte;
	event = sound->midi_screens[screen].midi_status & ~0xFu;
	if (event == 0x90u)
	{
		if (first_data_byte >> 7)
		{
			first_data_byte = read_midi_byte(screen);
		}
		midi_note = first_data_byte;
		transposed_note = part->transpose + first_data_byte;
		sound->note_number = transposed_note;
		sound->note_code = note_codes[transposed_note];
		midi_byte = read_midi_byte(screen);
		if (midi_byte == 0u)
		{
			release_note(screen, part);
			return;
		}
		velocity_index = midi_byte;
		sound->note_level = velocity_levels[velocity_index];
		part_program = part->program;
		if (part_program < 0xF0u)
		{
			instrument = instruments[part_program];
			if (((instrument->flags >> 1) & 1u) != 0u)
			{
				sound->sample_or_patch = instrument->splits[0].sample;
				voice = &sound->voices[24];
				voices_left = 6u;
				while (voice->flags != 0u)
				{
					voice++;
					voices_left--;
					if (voices_left == 0u)
						return;
				}
				voice->flags = 0x40u | (screen << 3);
				sound->synth_voice = voice->layer_voice & 7u;
				stored_note = sound->note_code;
				voice->note = stored_note;
				voice_note = stored_note;
				channel = sound->midi_screens[screen].midi_status & 0xFu;
				voice->midi_channel = channel;
				voice_channel = channel;
				level = sound->note_level;
				voice->level = level;
				effective_volume = part->effective_volume;
				level_product = multiply_bytes(effective_volume, level);
				sound->note_level = 0x7Fu - (uint8_t)((level_product >> 8) >> 1);
				channel_offset = voice_channel;
				sound->voice_modulation = (sound->midi_screens[screen].channel_controls[channel_offset] & 0xFu) | (0x40u << screen);
				pitch_bends = &sound->midi_screens[screen].pitch_bends[0];
				note = voice_note;
				start_synth_note(note, channel_offset, pitch_bends);
				return;
			}
			split = instrument->splits;
			while (sound->note_number > split->top)
				split++;
			sound->sample_or_patch = split->sample;
			sound->split_tune = split->tune;
			sound->split_octave = split->octave;
			take_voice(screen, midi_byte, part);
			return;
		}
		part_program += 0x10u;
		kit_note = drum_kits[part_program];
		note_index = midi_note;
		kit_note += note_index;
		sound->drum_pitch = kit_note->pitch;
		velocity_then_timeout = kit_note->timeout;
		sample = kit_note->sample;
		sound->sample_or_patch = sample;
		if (sample == 0xFFu)
			return;
		if ((sound->midi_screens[screen].midi_status & 0xFu) == 0xFu)
		{
			drum_note = midi_note;
			if (drum_note == 0x2Cu || drum_note == 0x2Au)
			{
				cut_open_hi_hat(screen, velocity_then_timeout, part);
				return;
			}
		}
		take_voice(screen, velocity_then_timeout, part);
		return;
	}
	if (event == 0x80u)
	{
		if (first_data_byte >> 7)
		{
			first_data_byte = read_midi_byte(screen);
		}
		sound->note_code = note_codes[(uint8_t)(part->transpose + first_data_byte)];
		sound->midi_screens[screen].midi_read++;
		release_note(screen, part);
		return;
	}
	if (event == 0xE0u)
	{
		if (first_data_byte >> 7)
		{
			first_data_byte = read_midi_byte(screen);
		}
		bend_low = first_data_byte;
		midi_byte = read_midi_byte(screen);
		bend_sign = midi_byte >> 6;
		bend = (((midi_byte & 0x3Fu) << 7) | bend_low) >> 5;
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
		bend_entry = &sound->midi_screens[screen].pitch_bends[sound->midi_screens[screen].midi_status & 0xFu];
		bend_entry[0] = pitch_bend_low | ((uint32_t)pitch_bend_high << 8);
		voice_2 = &sound->voices[0];
		voices_left = 0x1Eu;
		channel = sound->midi_screens[screen].midi_status & 0xFu;
		do
		{
			if (channel == voice_2->midi_channel)
			{
				flags = voice_2->flags;
				if (((flags >> 3) & 1u) == screen && (flags & 0x7Fu) != 0u)
					retune_voice(voice_2);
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
			first_data_byte = read_midi_byte(screen);
		}
		controller_number = first_data_byte;
		control_value = read_midi_byte(screen);
		controller = controller_number;
		if (controller == 1u)
		{
			depth = (control_value >> 4) & 7u;
			modulation_depth = depth;
			sound->voice_modulation = depth;
			controls_entry = &sound->midi_screens[screen].channel_controls[sound->midi_screens[screen].midi_status & 0xFu];
			controls = controls_entry[0];
			old_controls = controls;
			if ((controls & 0x7Fu) == modulation_depth)
				return;
			controls_entry[0] = (old_controls & 0x80u) | modulation_depth;
			voice = &sound->voices[0];
			voices_left = 0x1Eu;
			channel = sound->midi_screens[screen].midi_status & 0xFu;
			do
			{
				if (channel == voice->midi_channel)
				{
					flags = voice->flags;
					if (((flags >> 3) & 1u) == screen && (flags & 0x7Fu) != 0u)
					{
						set_voice_modulation(screen, voice, part, voices_left);
					}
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
			volume_scale = 0xFFu;
			if ((part->flags & 1u) == 0u)
				volume_scale = sound->midi_screens[screen].music_volume;
			factor = volume_scale;
			scaled_part_volume = multiply_bytes(factor, volume);
			rounded_volume = (uint8_t)(scaled_part_volume >> 8);
			if (rounded_volume != 0u)
				rounded_volume++;
			part->effective_volume = rounded_volume;
			voice_field = &sound->voices[0];
			voices_left = 0x1Eu;
			do
			{
				if ((voice_field->flags >> 6) & 1u && ((voice_field->flags >> 3) & 1u) == screen && (sound->midi_screens[screen].midi_status & 0xFu) == voice_field->midi_channel)
				{
					sounding_voice = voice_field->layer_voice;
					if (sounding_voice >> 7 == 0u)
						sampled_level(sounding_voice, (uint8_t)voice_field->level, part->effective_volume);
					else
					{
						layer_voice = sounding_voice;
						apply_synth_channel_volume(layer_voice, voice_field, part);
					}
				}
				voice_field++;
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
			sound->midi_screens[screen].music_volume = volume;
			music_part = &sound->midi_parts[0xDu * screen];
			parts_left = 8u;
			do
			{
				volume_scale = 0xFFu;
				if ((music_part->flags & 1u) == 0u)
					volume_scale = sound->midi_screens[screen].music_volume;
				factor = volume_scale;
				scaled_part_volume = multiply_bytes(factor, music_part->volume);
				rounded_volume = (uint8_t)(scaled_part_volume >> 8);
				if (rounded_volume != 0u)
					rounded_volume++;
				music_part->effective_volume = rounded_volume;
				voice_field = &sound->voices[0];
				voices_left = 0x1Eu;
				do
				{
					if (music_part->midi_channel == voice_field->midi_channel && (voice_field->flags >> 6) & 1u && ((voice_field->flags >> 3) & 1u) == screen)
					{
						sounding_voice = voice_field->layer_voice;
						if (sounding_voice >> 7 == 0u)
							sampled_level(sounding_voice, (uint8_t)voice_field->level, music_part->effective_volume);
						else
						{
							layer_voice = sounding_voice;
							apply_synth_music_volume(layer_voice, voice_field, music_part);
						}
					}
					voice_field++;
					voices_left--;
				} while (voices_left != 0u);
				music_part++;
				parts_left--;
			} while (parts_left != 0u);
			return;
		}
		if (controller == 0x40u)
		{
			if (control_value >= 0x40u)
			{
				controls_entry = &sound->midi_screens[screen].channel_controls[sound->midi_screens[screen].midi_status & 0xFu];
				controls_entry[0] |= 0x80u;
				return;
			}
			voice_2 = &sound->voices[0];
			voices_left = 0x1Eu;
			channel = sound->midi_screens[screen].midi_status & 0xFu;
			do
			{
				if (channel == voice_2->midi_channel)
				{
					channel_index = channel;
					flags = voice_2->flags;
					if ((flags >> 1) & 1u && ((flags >> 3) & 1u) == screen)
					{
						if (voice_2->layer_voice >> 7 == 0u)
							voice_2->flags |= 1u;
						else
							stop_synth_voice(voice_2);
					}
					channel = channel_index;
				}
				voice_2++;
				voices_left--;
			} while (voices_left != 0u);
			controls_entry = &sound->midi_screens[screen].channel_controls[sound->midi_screens[screen].midi_status & 0xFu];
			controls_entry[0] &= 0x7Fu;
			return;
		}
		if (controller == 0x7Bu)
		{
			channel = sound->midi_screens[screen].midi_status & 0xFu;
			voice = &sound->voices[0];
			voices_left = 0x18u;
			do
			{
				if ((voice->flags >> 6) & 1u && ((voice->flags >> 3) & 1u) == screen && channel == voice->midi_channel)
					voice->flags |= 1u;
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
				voices_left = 0x18u;
				do
				{
					if (((voice->flags >> 3) & 1u) == screen && (voice->flags >> 6) & 1u)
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
				voices_left = 0x18u;
				do
				{
					if (((voice->flags >> 3) & 1u) == screen && (voice->flags >> 6) & 1u)
						voice->flags |= 1u;
					voice++;
					voices_left--;
				} while (voices_left != 0u);
			}
			controls_entry = &sound->midi_screens[screen].channel_controls[0];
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
				set_halfword_byte(sound->midi_screens[screen].pitch_bends, bend_byte, 0u);
				bend_byte++;
				channels_left--;
			} while (channels_left != 0u);
			return;
		}
		if (controller == 0x20u)
		{
			sound_set = part_templates[control_value];
			copy_from_data(&sound->midi_parts[0xDu * screen], sound_set, 0x50u);
			new_sets = (sound->sets_by_screen & (0x38u >> 3u * screen)) | sound_set[80] << 3u * screen;
			sample_sets(new_sets);
			sound->sets_by_screen = new_sets;
			music_part = &sound->midi_parts[0xDu * screen];
			parts_left = 8u;
			do
			{
				volume_scale = 0xFFu;
				if ((music_part->flags & 1u) == 0u)
					volume_scale = sound->midi_screens[screen].music_volume;
				factor = volume_scale;
				volume_product = multiply_bytes(factor, music_part->volume);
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
			if ((voice->flags >> 6) & 1u && ((voice->flags >> 3) & 1u) == screen && note_to_mark == voice->note && (sound->midi_screens[screen].midi_status & 0xFu) == voice->midi_channel)
				voice->flags |= 1u;
			voice++;
			voices_left--;
		} while (voices_left != 0u);
		return;
	}
	if (event == 0xC0u)
	{
		if (first_data_byte >> 7)
		{
			first_data_byte = read_midi_byte(screen);
		}
		part->program = first_data_byte;
		return;
	}
	if (event == 0xD0u || event == 0xA0u)
	{
		skip_midi_data(screen, message_byte);
		return;
	}
}

/* A closed or pedal hi-hat (notes 2A and 2C on channel 15) stops the screen's open hi-hat: each sampled
   voice of the screen (flags bit 6, bit 3 the screen) on channel 15 playing note code CA gets the stop
   flag (bit 0); then take_voice for the new note. */
void cut_open_hi_hat(uint8_t screen, uint8_t velocity_then_timeout, struct midi_part *part)
{
	uint8_t midi_channel = 0, voices_left = 0;
	struct voice *voice = NULL;

	voice = &sound->voices[0];
	voices_left = 0x18u;
	do
	{
		if (voice->note == 0xCAu)
		{
			midi_channel = voice->midi_channel;
			if (midi_channel == 0xFu && (voice->flags >> 6) & 1u && ((voice->flags >> 3) & 1u) == screen)
				voice->flags |= 1u;
		}
		voice++;
		voices_left--;
	} while (voices_left != 0u);
	take_voice(screen, velocity_then_timeout, part);
}

/* A sampled voice for a note of the screen (play_midi_message and cut_open_hi_hat go on to it): the next
   free one from next_voice (reset_next_voice past the last), or else the oldest (allocation_order 0)
   taken over, the others' orders one down (none: no note); its record (flags 40 + 8 x screen, + 10 and
   the drum_timeout for a drum note), then the pitch (an instrument's through sample_pitch_tables, with
   its channel's pitch bend, split_tune and split_octave; a drum's drum_pitch), the sample, the level (x
   the part's effective_volume), on the screen's side (sampled_note_on's screen). */
void take_voice(uint8_t screen, uint8_t velocity_then_timeout, struct midi_part *part)
{
	uint8_t channel = 0, drum_timeout = 0, layer_voice = 0, oldest_order = 0, order = 0, pitch_octave = 0, stored_note = 0, voice_channel = 0, voice_note = 0, voices_left = 0;
	uint16_t pitch = 0, tune = 0;
	uint16_t *bend_entry = NULL;
	const uint16_t *const *pitch_table_entry = NULL;
	const uint16_t *pitch_entry = NULL;
	struct voice *new_voice_field = NULL, *ordered_voice = NULL, *voice = NULL;
	struct voice *oldest_voice = NULL;
	uint16_t bent_pitch = 0;
	uint8_t event_sample = 0;
	uint16_t event_pitch = 0;

	drum_timeout = velocity_then_timeout;
	voice = sound->next_voice;
	voices_left = 0x18u;
	for (;;)
	{
		if (voice == &sound->voices[24])
			voice = reset_next_voice();
		oldest_order = 0u;
		if (0u == voice->flags)
		{
			sound->next_voice = voice + 1;
			new_voice_field = voice;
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
				oldest_voice = ordered_voice;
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
		new_voice_field = oldest_voice;
		break;
	}
	new_voice_field->flags = 0x40u | (screen << 3);
	if (part->program < 0xF0u)
	{
		layer_voice = new_voice_field->layer_voice;
		stored_note = sound->note_code;
		new_voice_field->note = stored_note;
		voice_note = stored_note;
		channel = sound->midi_screens[screen].midi_status & 0xFu;
		new_voice_field->midi_channel = channel;
		voice_channel = channel;
		new_voice_field->level = sound->note_level;
		order = sound->sampled_voices_used;
		new_voice_field->allocation_order = order;
		sound->sampled_voices_used = order + 1u;
		new_voice_field->tune = sound->split_tune;
		new_voice_field->octave_shift = sound->split_octave;
		bend_entry = &sound->midi_screens[screen].pitch_bends[voice_channel & 0x7Fu];
		tune = sound->split_tune;
		bent_pitch = bend_entry[0] + tune;
		pitch_table_entry = &sample_pitch_tables[voice_note & 0xFu];
		pitch_entry = pitch_table_entry[0] + (int16_t)bent_pitch;
		pitch = pitch_entry[0];
		pitch += (voice_note & ~0xFu) << 8;
		pitch_octave = sound->split_octave + (pitch >> 8);
	}
	else
	{
		new_voice_field->flags |= 0x10u;
		layer_voice = new_voice_field->layer_voice;
		new_voice_field->note = sound->note_code;
		new_voice_field->midi_channel = sound->midi_screens[screen].midi_status & 0xFu;
		new_voice_field->drum_timeout = drum_timeout;
		new_voice_field->level = sound->note_level;
		if ((sound->midi_screens[screen].midi_status & 0xFu) == 0xFu)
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
	sampled_note_on(layer_voice, screen, event_pitch, event_sample, sound->note_level, part->effective_volume);
}

/* Releases a note of the screen (note off, or a note on at velocity 0: play_midi_message goes on to it):
   drum notes (program F0 on) ignore it; the voice playing the note on its channel (a synthesizer voice
   for a synthesizer instrument, else a sampled one; the screen's, sounding, not held) is held (flags bit
   1) while the channel's sustain pedal is down, else the sampled voice gets the stop flag (bit 0) and
   the synthesizer voice is freed and stopped. */
void release_note(uint8_t screen, struct midi_part *part)
{
	uint8_t channel = 0, channel_index = 0, flags = 0, program = 0, voices_left = 0;
	const struct instrument *instrument = NULL;
	struct voice *voice = NULL;

	program = part->program;
	if (program >= 0xF0u)
		return;
	instrument = instruments[program];
	if (((instrument->flags >> 1) & 1u) != 0u)
	{
		voice = &sound->voices[24];
		voices_left = 6u;
		channel = sound->midi_screens[screen].midi_status & 0xFu;
		for (;;)
		{
			if (channel == voice->midi_channel)
			{
				channel_index = channel;
				if (sound->note_code == voice->note)
				{
					flags = voice->flags;
					if (((flags >> 1) & 1u) == 0u && ((flags >> 3) & 1u) == screen && (flags & 0x7Fu) != 0u)
						break;
				}
				channel = channel_index;
			}
			voice++;
			voices_left--;
			if (voices_left == 0u)
				return;
		}
		if (sound->midi_screens[screen].channel_controls[channel_index] >> 7 == 0u)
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
	voices_left = 0x18u;
	channel = sound->midi_screens[screen].midi_status & 0xFu;
	for (;;)
	{
		if (channel == voice->midi_channel)
		{
			channel_index = channel;
			if (sound->note_code == voice->note)
			{
				flags = voice->flags;
				if (((flags >> 1) & 1u) == 0u && ((flags >> 3) & 1u) == screen && (flags & 0x7Fu) != 0u)
					break;
			}
			channel = channel_index;
		}
		voice++;
		voices_left--;
		if (voices_left == 0u)
			return;
	}
	if (sound->midi_screens[screen].channel_controls[channel_index] >> 7 == 0u)
	{
		voice->flags |= 1u;
		return;
	}
	voice->flags |= 2u;
}

/* Retunes a sounding voice after a pitch bend: a synthesizer voice through retune_synth_voice; a sampled
   voice gets its note's pitch again from sample_pitch_tables[semitone] at pitch_bend + its tune, its
   octave + octave_shift. The same code for both screens. */
void retune_voice(struct voice *voice)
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
	pitch += (note & ~0xFu) << 8;
	sampled_retune(voice->layer_voice, (uint16_t)(pitch + (voice->octave_shift << 8)));
}

/* CC 1 of the screen for a sounding voice of the channel: a sampled voice gets the vibrato
   voice_modulation | the part's lfo_frequency, a synthesizer voice the screen's side (40 << screen) |
   the depth on channel count_left, the caller's count of voices left, instead of the voice's
   layer_voice. (The original also leaves that value where the count was, so its walk goes on past the 30
   voices; this C's walk ends at the last one.) */
void set_voice_modulation(uint8_t screen, struct voice *voice, struct midi_part *part, uint8_t count_left)
{
	uint8_t count_as_channel = 0, layer_voice = 0, sides_and_depth = 0;

	layer_voice = voice->layer_voice;
	if (layer_voice >> 7 != 0u)
	{
		count_as_channel = count_left;
		sound->synth_voice = count_as_channel;
		sides_and_depth = (sound->voice_modulation & 0x3Fu) | (0x40u << screen);
		synth_modulation(count_as_channel, sides_and_depth);
	}
	else
	{
		sampled_vibrato(layer_voice, sound->voice_modulation | part->lfo_frequency);
	}
}

/* Moves the screen's midi_read on by one and hands back the byte of the screen's MIDI queue
   (midi_queues[screen]) there. */
uint8_t read_midi_byte(uint8_t screen)
{
	uint8_t midi_byte = 0;

	sound->midi_screens[screen].midi_read++;
	midi_byte = sound->midi_queues[screen].bytes[sound->midi_screens[screen].midi_read];
	return midi_byte;
}

/* Stops the sampled voices flagged to stop (flags bit 0), first thing each main loop pass: the voice is
   freed (flags and midi_channel 0) and stopped; unless it was a drum note on a channel other than 15
   (which has no allocation order), sampled_voices_used goes down by one and the voices allocated after
   it move one down. */
void stop_flagged_voices(void)
{
	uint8_t midi_channel = 0, orders_left = 0, own_order = 0, stop_value = 0, voices_left = 0;
	struct voice *voice = NULL, *voice_field = NULL;
	uint8_t stopped_flags = 0;
	uint8_t event_voice = 0;

	voice_field = &sound->voices[0];
	voices_left = 0x18u;
	do
	{
		if (voice_field->flags & 1u)
		{
			stopped_flags = voice_field->flags;
			voice_field->flags = 0u;
			event_voice = voice_field->layer_voice;
			stop_value = 0u;
			sampled_note_off(event_voice);
			midi_channel = voice_field->midi_channel;
			voice_field->midi_channel = stop_value;
			if (midi_channel == 0xFu || ((stopped_flags >> 4) & 1u) == 0u)
			{
				own_order = voice_field->allocation_order;
				sound->sampled_voices_used--;
				voice = &sound->voices[0];
				orders_left = 0x18u;
				do
				{
					if (own_order < voice->allocation_order)
						voice->allocation_order--;
					voice++;
					orders_left--;
				} while (orders_left != 0u);
			}
		}
		voice_field++;
		voices_left--;
	} while (voices_left != 0u);
}

/* Hands back value times factor, two bytes; the callers keep the product's high byte: a level or a
   volume scaled by another. */
uint16_t multiply_bytes(uint8_t factor, uint8_t value)
{
	return (uint16_t)(value * factor);
}

/* Puts next_voice back on the first voice and hands it back: the free voice search wraps after the 24
   sampled voices. */
struct voice *reset_next_voice(void)
{
	struct voice *first_voice = NULL;

	first_voice = &sound->voices[0];
	sound->next_voice = &sound->voices[0];
	return first_voice;
}
