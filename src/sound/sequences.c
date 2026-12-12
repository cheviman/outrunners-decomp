/**
 *    Name:        sequences.c
 *    Description: the sequence players and the playlist: their tick, their events into the MIDI queues, the sound commands, the music's fade
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the Z80 sound program decompiled into C by
 *    tools/decompile_sound.py, with the names of sound_symbols.txt.
 */
#include "sound.h"

/* The sequence players' step, on every timer tick: screen_1_tick_countdown runs 4 to 1 and picks a
   group, each stepped once in four ticks (step_player): at its wrap screen 2's seven effect players
   (fade_player_volume on the first of them before), at 3 screen 2's music player (fade_music_volume
   before), at 2 screen 1's seven effect players, at 1 screen 1's music player; a group waits while its
   screen's MIDI queue holds 64 messages or more. */
void sequence_tick(void)
{
	uint8_t write_index = 0;
	struct midi_queue *queue = NULL;
	struct screen_page *page = NULL, *screen_page = NULL;
	struct sequence_player *first_player = NULL, *player_address = NULL;
	uint8_t countdown = 0;

	screen_page = &sound->screen_pages[0];
	countdown = sound->screen_pages[0].tick_countdown;
	sound->screen_pages[0].tick_countdown = countdown - 1u;
	if (countdown == 1u)
	{
		sound->screen_pages[0].tick_countdown = 4u;
		page = &sound->screen_pages[1];
		if (sound->screen_pages[1].midi_count >= 0x40u)
			return;
		first_player = &sound->sequence_players[9];
		queue = &sound->midi_queues[1];
		write_index = sound->screen_pages[1].midi_write;
		write_index = fade_player_volume(first_player, page, write_index, queue);
		write_index = step_player(first_player, page, write_index, queue);
		player_address = &sound->sequence_players[10];
		write_index = step_player(player_address, page, write_index, queue);
		player_address = &sound->sequence_players[11];
		write_index = step_player(player_address, page, write_index, queue);
		player_address = &sound->sequence_players[12];
		write_index = step_player(player_address, page, write_index, queue);
		player_address = &sound->sequence_players[13];
		write_index = step_player(player_address, page, write_index, queue);
		player_address = &sound->sequence_players[14];
		write_index = step_player(player_address, page, write_index, queue);
		player_address = &sound->sequence_players[15];
		step_player(player_address, page, write_index, queue);
		return;
	}
	if (3u == screen_page->tick_countdown)
	{
		page = &sound->screen_pages[1];
		if (sound->screen_pages[1].midi_count >= 0x40u)
			return;
		first_player = &sound->sequence_players[8];
		queue = &sound->midi_queues[1];
		write_index = sound->screen_pages[1].midi_write;
		write_index = fade_music_volume(first_player, page, write_index, queue);
		step_player(first_player, page, write_index, queue);
		return;
	}
	if (2u == screen_page->tick_countdown)
	{
		page = &sound->screen_pages[0];
		if (sound->screen_pages[0].midi_count >= 0x40u)
			return;
		first_player = &sound->sequence_players[1];
		queue = &sound->midi_queues[0];
		write_index = sound->screen_pages[0].midi_write;
		write_index = fade_player_volume(first_player, page, write_index, queue);
		write_index = step_player(first_player, page, write_index, queue);
		player_address = &sound->sequence_players[2];
		write_index = step_player(player_address, page, write_index, queue);
		player_address = &sound->sequence_players[3];
		write_index = step_player(player_address, page, write_index, queue);
		player_address = &sound->sequence_players[4];
		write_index = step_player(player_address, page, write_index, queue);
		player_address = &sound->sequence_players[5];
		write_index = step_player(player_address, page, write_index, queue);
		player_address = &sound->sequence_players[6];
		write_index = step_player(player_address, page, write_index, queue);
		player_address = &sound->sequence_players[7];
		step_player(player_address, page, write_index, queue);
		return;
	}
	if (1u != screen_page->tick_countdown)
		return;
	page = &sound->screen_pages[0];
	if (sound->screen_pages[0].midi_count >= 0x40u)
		return;
	first_player = &sound->sequence_players[0];
	queue = &sound->midi_queues[0];
	write_index = sound->screen_pages[0].midi_write;
	write_index = fade_music_volume(first_player, page, write_index, queue);
	step_player(first_player, page, write_index, queue);
}

/* A playlist byte F0-FF, through playlist_command_table by its low nibble: F0 (and F3-FD) jumps to the
   playlist address that follows and hands back the byte there (the next song); F1 and F2 hand back song
   90 + (playlist_choice_1 or playlist_choice_2 & 7); FE clears the player (it stops); FF clears all 8 of
   the screen's players (the screen by the queue's page) and hands back 0, which stops it. */
void playlist_command(const uint8_t *playlist, struct sequence_player *player, struct screen_page *page, struct midi_queue *queue, const uint8_t **p_next_playlist, uint8_t *p_playlist_byte)
{
	uint8_t playlist_byte = (uint8_t)*p_playlist_byte;
	struct sequence_player *cleared_player = NULL;
	struct sequence_player *pushed_player = NULL;
	const uint8_t *saved_playlist = NULL;

	saved_playlist = playlist;
	playlist_byte &= 0xFu;
	switch (playlist_byte)
	{
	case 0:
	case 3:
	case 4:
	case 5:
	case 6:
	case 7:
	case 8:
	case 9:
	case 10:
	case 11:
	case 12:
	case 13:
		playlist = sound_data_link(saved_playlist, 0u);
		playlist_byte = playlist[0];
		playlist++;
		break;
	case 1:
		playlist = saved_playlist;
		playlist_byte = (page->playlist_choice_1 & 7u) | 0x90u;
		break;
	case 2:
		playlist = saved_playlist;
		playlist_byte = (page->playlist_choice_2 & 7u) | 0x90u;
		break;
	case 14:
		pushed_player = player;
		cleared_player = pushed_player;
		playlist_byte = 0u;
		fill_block(cleared_player, 0u, 0x31u);
		sequence_player_host(cleared_player)->position = NULL;
		sequence_player_host(cleared_player)->playlist = NULL;
		playlist = saved_playlist;
		break;
	case 15:
		if (queue == &sound->midi_queues[1])
		{
			playlist_byte = 0u;
			fill_block(&sound->sequence_players[8], 0u, 8u * sizeof sound->sequence_players[8]);
			for (size_t n = 8u; n < sizeof sound_host->sequence_players / sizeof sound_host->sequence_players[0]; n++)
				sound_host->sequence_players[n] = (struct sequence_player_host){0};
		}
		else
		{
			playlist_byte = 0u;
			fill_block(&sound->sequence_players[0], 0u, 8u * sizeof sound->sequence_players[0]);
			for (size_t n = 0; n < 8u; n++)
				sound_host->sequence_players[n] = (struct sequence_player_host){0};
		}
		playlist = saved_playlist;
		break;
	}
	*p_next_playlist = playlist;
	*p_playlist_byte = playlist_byte;
}

/* Steps a playing sequence player (flags bit 7): its delta time (delta_time_high, delta_time_low) counts
   down, and at 0 the events from position on, in its bank (ROM_BANK), go into the screen's MIDI queue
   (queue) at write_index, one more in the page's midi_count for each: a status byte is kept in
   running_status (a data byte reuses it); 80 note off with velocity 7F; B0 control change, controller
   10's value kept in fade_volume or, while a fade runs, replaced by it; C0 and D0 two bytes; 90, A0 and
   E0 three. FF meta events: 2F ends the sequence, 51 its value into meta_51_value, the others are
   skipped; F0 and F7 system exclusive are skipped but counted as a message; F1-FE end the sequence.
   After an event a data byte with bit 7 (chain_next_event) or a delta of 0 reads the next one at once;
   else the delta (one byte, or two with bit 7: 7 bits each) waits. At the end a player with a playlist
   (flags bit 5) starts its next playlist entry at once (playlist_command for F0-FF; start_song, or
   start_sound with flags bit 4); 0, or no playlist, stops it. */
uint8_t step_player(struct sequence_player *player_address, struct screen_page *page, uint8_t write_index, struct midi_queue *queue)
{
	uint32_t carry = 0;
	uint8_t control_value = 0, controller_number = 0, data_byte = 0, delta_byte = 0, delta_time_left_high = 0, delta_time_left_low = 0, delta_time_low = 0, meta_51_value = 0, meta_bytes_left = 0, meta_type = 0, new_delta_high = 0, playlist_byte = 0, queued_byte = 0, status = 0, sysex_byte = 0, sysex_bytes_left = 0, system_status = 0, volume_value = 0, zero_delta = 0;
	struct sequence_player *delta_time_at = NULL, *player = NULL, *playlist_player = NULL, *sequence_player = NULL;
	const uint8_t *playlist = NULL, *position = NULL;
	struct sequence_player *player_start = NULL, *pushed_player = NULL;
	uint8_t controller = 0;
	uint16_t delta_time_left = 0;

	if (player_address->flags >> 7 == 0u)
		return write_index;
	sequence_player = player_address;
	delta_time_low = sequence_player->delta_time_low;
	delta_time_left = (((uint32_t)sequence_player->delta_time_high << 8) | delta_time_low) - 1u;
	delta_time_left_high = (uint8_t)(delta_time_left >> 8);
	delta_time_left_low = (uint8_t)delta_time_left;
	zero_delta = 0u;
	if (0u != delta_time_left_low || zero_delta != delta_time_left_high)
	{
		delta_time_at = sequence_player;
		delta_time_at->delta_time_low = delta_time_left_low;
		delta_time_at->delta_time_high = delta_time_left_high;
		return write_index;
	}
	player_start = sequence_player;
	player = player_start;
	for (;;)
	{
		position = sequence_player_host(player)->position;
		for (;;)
		{
			player->flags &= 0xBFu;
			status = position[0];
			if (status >> 7 == 0u)
			{
				status = player->running_status;
				position--;
			}
			else
				player->running_status = status;
			if (status == 0xFFu)
			{
				position = next_sequence_byte(position, player);
				meta_type = position[0];
				if (meta_type == 0x2Fu)
					break;
				if (meta_type == 0x51u)
				{
					position = next_sequence_byte(position, player);
					position = next_sequence_byte(position, player);
					meta_51_value = position[0];
					if (meta_51_value >> 7)
						meta_51_value = (0u - meta_51_value) | 0x80u;
					player->meta_51_value = meta_51_value;
					position = next_sequence_byte(position, player);
				}
				else
				{
					position = next_sequence_byte(position, player);
					meta_bytes_left = position[0];
					do
					{
						position = next_sequence_byte(position, player);
						meta_bytes_left--;
					} while (meta_bytes_left != 0u);
					position = next_sequence_byte(position, player);
				}
			}
			else
			{
				queued_byte = status;
				status &= ~0xFu;
				if (status == 0xF0u)
				{
					system_status = queued_byte;
					position = next_sequence_byte(position, player);
					if (system_status == 0xF7u)
					{
						sysex_bytes_left = position[0];
						do
						{
							position = next_sequence_byte(position, player);
							sysex_bytes_left--;
						} while (sysex_bytes_left != 0u);
					}
					else
					{
						if (system_status != 0xF0u)
							break;
						do
						{
							sysex_byte = position[0];
							position = next_sequence_byte(position, player);
						} while (sysex_byte != 0xF7u);
					}
					page->midi_count++;
				}
				else if (status == 0x80u)
				{
					queue->bytes[write_index] = queued_byte;
					write_index++;
					position = next_sequence_byte(position, player);
					data_byte = position[0];
					if (data_byte >> 7 != 0u)
						data_byte = chain_next_event(player, data_byte);
					queue->bytes[write_index] = data_byte;
					write_index++;
					position = next_sequence_byte(position, player);
					queue->bytes[write_index] = 0x7Fu;
					write_index++;
					page->midi_count++;
				}
				else if (status == 0xB0u)
				{
					queue->bytes[write_index] = queued_byte;
					write_index++;
					position = next_sequence_byte(position, player);
					controller_number = position[0];
					queue->bytes[write_index] = controller_number;
					write_index++;
					position = next_sequence_byte(position, player);
					controller = controller_number;
					control_value = position[0];
					if (controller == 0x10u)
					{
						volume_value = control_value;
						if (player->fade_speed == 0u)
						{
							control_value = volume_value;
							player->fade_volume = volume_value & 0x7Fu;
						}
						else
							control_value = player->fade_volume;
					}
					if (control_value >> 7 != 0u)
						control_value = chain_next_event(player, control_value);
					queue->bytes[write_index] = control_value;
					write_index++;
					position = next_sequence_byte(position, player);
					page->midi_count++;
				}
				else
				{
					if (status != 0xC0u && status != 0xD0u)
					{
						queue->bytes[write_index] = queued_byte;
						write_index++;
						position = next_sequence_byte(position, player);
						queued_byte = position[0];
					}
					queue->bytes[write_index] = queued_byte;
					write_index++;
					position = next_sequence_byte(position, player);
					data_byte = position[0];
					if (data_byte >> 7 != 0u)
						data_byte = chain_next_event(player, data_byte);
					queue->bytes[write_index] = data_byte;
					write_index++;
					position = next_sequence_byte(position, player);
					page->midi_count++;
				}
			}
			if (((player->flags >> 6) & 1u) != 0u)
				continue;
			delta_byte = position[0];
			position = next_sequence_byte(position, player);
			if (delta_byte == 0u)
				continue;
			if (delta_byte >> 7 == 0u)
			{
				player->delta_time_low = delta_byte;
				sequence_player_host(player)->position = position;
				page->midi_write = write_index;
				return write_index;
			}
			delta_byte &= 0x7Fu;
			carry = delta_byte & 1u;
			new_delta_high = delta_byte >> 1;
			delta_byte = position[0];
			if (carry)
				delta_byte |= 0x80u;
			position = next_sequence_byte(position, player);
			player->delta_time_high = new_delta_high;
			player->delta_time_low = delta_byte;
			sequence_player_host(player)->position = position;
			page->midi_write = write_index;
			return write_index;
		}
		if (((player->flags >> 5) & 1u) == 0u)
		{
			if (((player->flags >> 4) & 1u) != 0u)
				clear_player_end_flag(page);
			player->flags = 0u;
			page->midi_write = write_index;
			return write_index;
		}
		playlist = sequence_player_host(player)->playlist;
		playlist_byte = playlist[0];
		playlist = next_sequence_byte(playlist, player);
		if (playlist_byte >= 0xF0u)
			playlist_command(playlist, player, page, queue, &playlist, &playlist_byte);
		if (playlist_byte == 0u)
		{
			if (((player->flags >> 4) & 1u) != 0u)
				clear_player_end_flag(page);
			player->flags = 0u;
			page->midi_write = write_index;
			return write_index;
		}
		sequence_player_host(player)->playlist = playlist;
		pushed_player = player;
		playlist_player = pushed_player;
		if (((player->flags >> 4) & 1u) != 0u)
		{
			start_sound(playlist_player, playlist_byte);
			continue;
		}
		start_song(playlist_player, playlist_byte);
	}
}

/* A data byte with bit 7 set: hands it back without the bit and sets the player's flags bit 6, so that
   the next event is read at once, with no delta time. */
uint8_t chain_next_event(struct sequence_player *player, uint8_t data_byte)
{
	data_byte &= 0x7Fu;
	player->flags |= 0x40u;
	return data_byte;
}

/* Clears the screen page's player_end_flag as a player with flags bit 4 stops; nothing reads it, nothing
   sets it. */
void clear_player_end_flag(struct screen_page *page)
{
	page->player_end_flag = 0u;
}

/* Each main loop pass: a sound command in screen_1_command starts from screen 1's music player, one in
   screen_2_command from screen 2's (take_sound_command). */
void poll_sound_commands(void)
{
	uint8_t command = 0;
	struct screen_page *page = NULL;
	struct sequence_player *player_address = NULL;

	page = &sound->screen_pages[0];
	command = sound->screen_pages[0].command;
	if (command != 0u)
	{
		player_address = &sound->sequence_players[0];
		take_sound_command(player_address, page, command);
	}
	page = &sound->screen_pages[1];
	command = sound->screen_pages[1].command;
	if (command != 0u)
	{
		player_address = &sound->sequence_players[8];
		take_sound_command(player_address, page, command);
	}
}

/* Clears the screen's command byte and starts the command (start_sound). */
void take_sound_command(struct sequence_player *player_address, struct screen_page *page, uint8_t command)
{
	page->command = 0u;
	start_sound(player_address, command);
}

/* Starts sound command 'command' (sound_commands) from the screen's music player at player_address, by
   its header's flags: an effect (bit 7) goes to the screen's effect player two pages on or, with bit 6,
   to the channel player its first event's channel picks (select_channel_player), unless that player
   plays one of higher priority (flags bits 0-3): it is cleared, takes the header's flags and plays the
   sequence right after them; bit 6 alone plays that on the music player as it is (no command has it);
   bit 5 a sequence (start_sequence: the header's bank and address); else a playlist: the player cleared,
   flags bit 5, the playlist after its first song, which start_song starts. The game's commands: 00-1D
   and E0-FB playlists, 1E stops the music, 1F silences the screen, 20-8F an effect note on channel E,
   90-BF the channel players' effects, C0-CF sequences, D0-DB a sound set (CC 20), DC-DF and FC-FE
   channel A's and stop controls. */
void start_sound(struct sequence_player *player, uint8_t command)
{
	uint8_t header_flags = 0, priority = 0, song = 0;
	struct sequence_player *playlist_player = NULL, *sequence_player = NULL;
	const uint8_t *command_header = NULL, *header = NULL;
	struct sequence_player *swapped_player = NULL;

	command_header = sound_commands[command];
	swapped_player = player;
	header = command_header;
	sequence_player = swapped_player;
	header_flags = header[0];
	if (header_flags >> 7 != 0u)
	{
		if (((header_flags >> 6) & 1u) != 0u)
		{
			sequence_player++;
			sequence_player++;
			sequence_player++;
			select_channel_player(header, sequence_player, &header, &sequence_player);
			priority = header[0] & 0xFu;
			if (priority < (sequence_player->flags & 0xFu))
				return;
			sequence_player = clear_player(sequence_player);
			sequence_player->flags = priority;
			sequence_player_host(sequence_player)->position = header + 1;
			sequence_player->delta_time_low = 1u;
			sequence_player->flags |= 0x80u;
			return;
		}
		sequence_player++;
		sequence_player++;
		priority = header[0] & 0xFu;
		if (priority < (sequence_player->flags & 0xFu))
			return;
		sequence_player = clear_player(sequence_player);
		sequence_player->flags = priority;
		sequence_player_host(sequence_player)->position = header + 1;
		sequence_player->delta_time_low = 1u;
		sequence_player->flags |= 0x80u;
		return;
	}
	if (((header_flags >> 6) & 1u) != 0u)
	{
		sequence_player_host(sequence_player)->position = header + 1;
		sequence_player->delta_time_low = 1u;
		sequence_player->flags |= 0x80u;
		return;
	}
	if (((header_flags >> 5) & 1u) != 0u)
	{
		start_sequence(header, sequence_player);
		return;
	}
	sequence_player = clear_player(sequence_player);
	header++;
	song = header[0];
	sequence_player->flags |= 0x20u;
	sequence_player_host(sequence_player)->playlist = header + 1;
	playlist_player = sequence_player;
	start_song(playlist_player, song);
}

/* Starts song 'song' (songs) on the player: start_sequence with its record. */
void start_song(struct sequence_player *player, uint8_t song)
{
	struct sequence_player *player_2 = NULL;
	const uint8_t *header = NULL, *song_record = NULL;
	struct sequence_player *swapped_player = NULL;

	song_record = songs[song];
	swapped_player = player;
	header = song_record;
	player_2 = swapped_player;
	start_sequence(header, player_2);
}

/* The player plays the sequence of a song record or of a sound header (its flags byte skipped): its bank
   (byte 1) and address (bytes 2-3), delta_time_low 1, flags bit 7; nothing else of the player changes. */
void start_sequence(const uint8_t *header, struct sequence_player *player)
{
	header++;
	player->bank = header[0];
	sequence_player_host(player)->position = sound_data_link(header + 1, player->bank);
	player->delta_time_low = 1u;
	player->flags |= 0x80u;
}

/* Moves player_address from the first channel player to the one of the effect's channel: as many pages
   on as the low nibble of the header's first event (its status byte, channel A-E) less 0A. */
void select_channel_player(const uint8_t *header, struct sequence_player *player, const uint8_t **p_effect_header, struct sequence_player **p_player)
{
	header++;
	player += (int8_t)((header[0] & 0xFu) - 0xAu);
	header--;
	*p_effect_header = header;
	*p_player = player;
}

/* Clears the player's bytes 00-30 (flags to playlist) and hands back its address. */
struct sequence_player *clear_player(struct sequence_player *player)
{
	fill_block(player, 0u, 0x31u);
	sequence_player_host(player)->position = NULL;
	sequence_player_host(player)->playlist = NULL;
	return player;
}

/* The music player's fade, while its fade_speed is set (the V70's fade_out_music_at writes it): every
   fade_speed + 1 calls (fade_wait) fade_volume goes down by one and out as CC 10 on channel E (the
   screen's music volume); at 0 the player stops (flags bit 7), fade_speed is cleared, and CC 50 7E (the
   music's voices stop) and CC 79 0 (which nothing handles) go out on channel E. */
uint8_t fade_music_volume(struct sequence_player *player, struct screen_page *page, uint8_t write_index, struct midi_queue *queue)
{
	if (player->fade_speed == 0u)
		return write_index;
	if (player->fade_wait != 0u)
	{
		player->fade_wait--;
		return write_index;
	}
	player->fade_volume--;
	if (player->fade_volume == 0u)
	{
		player->flags &= 0x7Fu;
		player->fade_speed = 0u;
		queue->bytes[write_index] = 0xBEu;
		write_index++;
		queue->bytes[write_index] = 0x50u;
		write_index++;
		queue->bytes[write_index] = 0x7Eu;
		write_index++;
		page->midi_count++;
		queue->bytes[write_index] = 0xBEu;
		write_index++;
		queue->bytes[write_index] = 0x79u;
		write_index++;
		queue->bytes[write_index] = 0u;
		write_index++;
		page->midi_count++;
		page->midi_write = write_index;
		return write_index;
	}
	queue->bytes[write_index] = 0xBEu;
	write_index++;
	queue->bytes[write_index] = 0x10u;
	write_index++;
	queue->bytes[write_index] = player->fade_volume;
	write_index++;
	page->midi_write = write_index;
	page->midi_count++;
	player->fade_wait = player->fade_speed;
	return write_index;
}

/* The same for the player after the music player, with fade_channel_volume going out as CC 7 on channel
   A; at 0 the player is cleared (flags 0) and CC 7B 0 (all notes off) goes out on channel A. Nothing
   sets that player's fade_speed, and no command starts that player. */
uint8_t fade_player_volume(struct sequence_player *player, struct screen_page *page, uint8_t write_index, struct midi_queue *queue)
{
	if (player->fade_speed == 0u)
		return write_index;
	if (player->fade_wait != 0u)
	{
		player->fade_wait--;
		return write_index;
	}
	player->fade_channel_volume--;
	if (player->fade_channel_volume == 0u)
	{
		player->flags = 0u;
		player->fade_speed = 0u;
		queue->bytes[write_index] = 0xBAu;
		write_index++;
		queue->bytes[write_index] = 0x7Bu;
		write_index++;
		queue->bytes[write_index] = 0u;
		write_index++;
		page->midi_count++;
		page->midi_write = write_index;
		return write_index;
	}
	queue->bytes[write_index] = 0xBAu;
	write_index++;
	queue->bytes[write_index] = 7u;
	write_index++;
	queue->bytes[write_index] = player->fade_channel_volume;
	write_index++;
	page->midi_write = write_index;
	page->midi_count++;
	player->fade_wait = player->fade_speed;
	return write_index;
}

/* Moves the sequence position on by one; at the end of the player's bank (C000, the window's end) the
   bank goes one on (ROM_BANK) and the position runs on into the next bank's data (the original's back to
   A000, the window's start). */
const uint8_t *next_sequence_byte(const uint8_t *position, struct sequence_player *player)
{
	position++;
	if (position == sound_bank_end(player->bank))
		player->bank++;
	return position;
}
