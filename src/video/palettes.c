/**
 *    Name:        video/palettes.c
 *    Description: the palettes: the boot's, the stages', the upload queue, the screen fades and the palette fades
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    21-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the game's V70 program decompiled into C by
 *    tools/decompile.py, with the names of symbols.txt.
 */
#include "game.h"

/* Uploads three blocks of colours straight into the screen's palette RAM at boot (upload_palette): 256
   colours at 9E00 (03153C), 16 at 9C00 (031740) and 2560 at 8000 (153904). */
void upload_boot_palettes(void)
{
	const struct palette_block *colour_block = NULL;

	colour_block = boot_palette_9e00;
	upload_palette(colour_block);
	colour_block = black_background_palette;
	upload_palette(colour_block);
	colour_block = boot_palette_8000;
	upload_palette(colour_block);
}

/* Queues the palette of the stage the screen goes to (scene_palettes by screen route_stage) through
   queue_palette (the palette queue at screen + 900). Used by player_car_extend_course and the game's
   code (002E74). */
void queue_stage_load(void)
{
	const struct palette_block *colour_block = NULL;

	colour_block = scene_palettes[screen->route_stage];
	queue_palette(colour_block);
}

/* Queues a block of colours (record R19: its place in the palette, its length in bytes, the colours) for
   the screen's palette RAM, copied in the vertical blank (upload_queued_palettes). */
void queue_palette(const struct palette_block *colour_block)
{
	uint32_t list_flag = 0;

	list_flag = 0u;
	queue_palette_upload(list_flag, colour_block);
}

/* Queues a list of colour blocks (record R19: its length in bytes, then 8-byte entries: the colours'
   address, their place in the palette, how many blocks of 16) for the screen's palette RAM, copied in
   the vertical blank (upload_queued_palettes). */
void queue_palette_list(const struct palette_block_list *colour_list)
{
	uint32_t list_flag = 0;

	list_flag = 0x80000000u;
	queue_palette_upload(list_flag, colour_list);
}

/* Adds R19 (bit 31 from R8: a list, not a block) to the screen's queue of palette uploads (the count at
   palette_upload_count, the entries after it, up to 128). */
void queue_palette_upload(uint32_t list_flag, const void *colour_record)
{
	uint32_t upload_count = 0;
	struct screen *upload_queue = NULL;

	upload_queue = screen;
	if ((int32_t)upload_queue->palette_upload_count < 0x80)
	{
		upload_count = upload_queue->palette_upload_count + 1u;
		host_of(&upload_queue->palette_uploads[(int32_t)(upload_count - 1u)])->colour_record = colour_record;
		host_of(&upload_queue->palette_uploads[(int32_t)(upload_count - 1u)])->list_flag = list_flag;
		upload_queue->palette_upload_count = upload_count;
	}
}

/* Copies the queued palette uploads (queue_palette, queue_palette_list) into the screen's palette RAM in
   the vertical blank and empties the queue. */
void upload_queued_palettes(void)
{
	uint32_t uploads_left = 0;
	const void *colour_record = NULL;
	struct palette_upload *upload = NULL;
	struct screen *upload_queue = NULL;
	uint32_t queued_upload = 0;

	upload_queue = screen;
	uploads_left = upload_queue->palette_upload_count;
	upload = upload_queue->palette_uploads;
	for (;;)
	{
		queued_upload = host_of(upload)->list_flag;
		colour_record = host_of(upload)->colour_record;
		upload++;
		if ((queued_upload & 0x80000000u) == 0u)
		{
			upload_palette(colour_record);
			uploads_left--;
			if (uploads_left == 0u)
				break;
			continue;
		}
		upload_palette_list(colour_record);
		uploads_left--;
		if (uploads_left == 0u)
			break;
	}
	screen->palette_upload_count = uploads_left;
}

/* Copies a block of colours (place, length in bytes, colours) into the screen's palette RAM (600000 for
   screen 1, 680000 for screen 2). */
void upload_palette(const struct palette_block *colour_block)
{
	uint32_t blocks_left = 0, palette_address = 0;
	const uint16_t *colours = NULL;
	uint32_t colours_0_place = 0, colours_2 = 0, colours_4_place = 0, colours_6 = 0, colours_8_place = 0, colours_10 = 0, colours_12_place = 0, colours_14 = 0;

	palette_address = screen->index;
	palette_address = DEVICE_PLACE(PALETTE_1 + palette_address, colour_block->place);
	blocks_left = colour_block->length;
	blocks_left = blocks_left >> 5;
	colours = colour_block->colours;
	do
	{
		colours_0_place = palette_address;
		palette_address += 8u;
		colours_2 = (colours[2] | ((uint32_t)colours[3] << 16u));
		video_colours(colours_0_place, (colours[0] | ((uint32_t)colours[1] << 16u)));
		video_colours(colours_0_place + 4u, colours_2);
		colours += 4;
		colours_4_place = palette_address;
		palette_address += 8u;
		colours_6 = (colours[2] | ((uint32_t)colours[3] << 16u));
		video_colours(colours_4_place, (colours[0] | ((uint32_t)colours[1] << 16u)));
		video_colours(colours_4_place + 4u, colours_6);
		colours += 4;
		colours_8_place = palette_address;
		palette_address += 8u;
		colours_10 = (colours[2] | ((uint32_t)colours[3] << 16u));
		video_colours(colours_8_place, (colours[0] | ((uint32_t)colours[1] << 16u)));
		video_colours(colours_8_place + 4u, colours_10);
		colours += 4;
		colours_12_place = palette_address;
		palette_address += 8u;
		colours_14 = (colours[2] | ((uint32_t)colours[3] << 16u));
		video_colours(colours_12_place, (colours[0] | ((uint32_t)colours[1] << 16u)));
		video_colours(colours_12_place + 4u, colours_14);
		blocks_left--;
		colours += 4;
	} while (blocks_left != 0u);
}

/* Copies a list of colour blocks (the list's length in bytes, then the address, place and number of
   32-byte blocks of each) into the screen's palette RAM. */
void upload_palette_list(const struct palette_block_list *colour_list)
{
	uint32_t blocks_left = 0, entries_left = 0, palette_address = 0;
	const struct palette_block_entry *entry = NULL;
	const uint16_t *colour_source = NULL;
	uint32_t colours_2 = 0, colours_6 = 0, colours_10 = 0, colours_14 = 0;

	palette_address = screen->index;
	palette_address = DEVICE_PLACE(PALETTE_1 + palette_address, 0u);
	entries_left = (colour_list->length | ((uint32_t)colour_list->length_high << 16u)) >> 3;
	entry = colour_list->entries;
	do
	{
		colour_source = entry->colours;
		palette_address = PLACE_AT(palette_address, entry->place);
		blocks_left = entry->blocks;
		entry++;
		do
		{
			colours_2 = (colour_source[2] | ((uint32_t)colour_source[3] << 16u));
			video_colours(palette_address, (colour_source[0] | ((uint32_t)colour_source[1] << 16u)));
			video_colours(palette_address + 4u, colours_2);
			palette_address += 8u;
			colours_6 = (colour_source[6] | ((uint32_t)colour_source[7] << 16u));
			video_colours(palette_address, (colour_source[4] | ((uint32_t)colour_source[5] << 16u)));
			video_colours(palette_address + 4u, colours_6);
			palette_address += 8u;
			colours_10 = (colour_source[10] | ((uint32_t)colour_source[11] << 16u));
			video_colours(palette_address, (colour_source[8] | ((uint32_t)colour_source[9] << 16u)));
			video_colours(palette_address + 4u, colours_10);
			palette_address += 8u;
			colours_14 = (colour_source[14] | ((uint32_t)colour_source[15] << 16u));
			video_colours(palette_address, (colour_source[12] | ((uint32_t)colour_source[13] << 16u)));
			video_colours(palette_address + 4u, colours_14);
			blocks_left--;
			palette_address += 8u;
		} while (blocks_left != 0u);
		entries_left--;
	} while (entries_left != 0u);
}

/* Steps the screen's fade while the screen's flags bit 0 is set (vblank_update_mixer, every other
   vertical blank): a fade asked for by fade_kind (0 to black, 1 from black, 2 to white, 3 from white, 4
   to a red tint, 5 back from it; records at 01173A) sets fade_level, fade_step, fade_end and
   fade_channels and fade_kind 6 (under way); then each time the level moves a step (6 bits: 20 is -32,
   black; 1F is +31, white) and goes into the mixer's colour offset 0 in mixer_values (registers 40-44:
   red, green, blue, those fade_channels has; register 3E's high byte C0), which vblank_update_mixer
   copies to the mixer; flags bit 0 is cleared when the level reaches fade_end. */
void step_screen_fade(void)
{
	uint32_t carry = 0;
	uint8_t channels = 0;
	uint16_t level = 0;
	uint32_t channels_left = 0;
	uint16_t *mixer_register = NULL;
	const struct screen_fade_start *fade_start = NULL;

	switch (screen->fade_kind)
	{
	case 0:
		fade_start = screen_fade_starts;
		screen->fade_level = fade_start->level;
		screen->fade_step = fade_start->step;
		screen->fade_end = fade_start->end;
		screen->fade_channels = fade_start->channels;
		screen->fade_kind = 6u;
		break;
	case 1:
		fade_start = screen_fade_from_black;
		screen->fade_level = fade_start->level;
		screen->fade_step = fade_start->step;
		screen->fade_end = fade_start->end;
		screen->fade_channels = fade_start->channels;
		screen->fade_kind = 6u;
		break;
	case 2:
		fade_start = screen_fade_to_white;
		screen->fade_level = fade_start->level;
		screen->fade_step = fade_start->step;
		screen->fade_end = fade_start->end;
		screen->fade_channels = fade_start->channels;
		screen->fade_kind = 6u;
		break;
	case 3:
		fade_start = screen_fade_from_white;
		screen->fade_level = fade_start->level;
		screen->fade_step = fade_start->step;
		screen->fade_end = fade_start->end;
		screen->fade_channels = fade_start->channels;
		screen->fade_kind = 6u;
		break;
	case 4:
		fade_start = screen_fade_to_red_tint;
		screen->fade_level = fade_start->level;
		screen->fade_step = fade_start->step;
		screen->fade_end = fade_start->end;
		screen->fade_channels = fade_start->channels;
		screen->fade_kind = 6u;
		break;
	case 5:
		fade_start = screen_fade_from_red_tint;
		screen->fade_level = fade_start->level;
		screen->fade_step = fade_start->step;
		screen->fade_end = fade_start->end;
		screen->fade_channels = fade_start->channels;
		screen->fade_kind = 6u;
		break;
	case 6:
		break;
	}
	level = (uint8_t)(screen->fade_level + screen->fade_step) & 0x3Fu;
	screen->fade_level = (uint8_t)level;
	screen->mixer_values.colour_offset_select = (screen->mixer_values.colour_offset_select & 0xFFu) | 0xC000u;
	channels = screen->fade_channels;
	channels_left = 3u;
	mixer_register = &screen->mixer_values.colour_offsets[0];
	do
	{
		carry = (uint8_t)(channels * 2u) < channels;
		channels = (uint8_t)(channels * 2u);
		if (carry)
		{
			mixer_register[0] = level;
			mixer_register++;
		}
		channels_left--;
	} while (channels_left != 0u);
	if (level == screen->fade_end)
		screen->flags &= ~1u;
}

/* Starts a palette_fade for each 12-byte record of list R19 (a 32-bit length in bytes, then records:
   from, to, palette offset, blocks, period). */
void start_palette_fades(const struct palette_fade_list *fade_list)
{
	uint8_t blocks = 0, period = 0;
	uint16_t palette_offset = 0;
	uint32_t fades_left = 0;
	const uint16_t *from = NULL, *to = NULL;
	const struct palette_fade_entry *fade = NULL;
	uint32_t fade_count = 0;

	fade_count = fade_list->length / 0xCu;
	fades_left = fade_count;
	fade = fade_list->fades;
	if (fade_count != 0u)
	{
		do
		{
			from = fade->from;
			to = fade->to;
			palette_offset = fade->palette_offset;
			blocks = fade->blocks;
			period = fade->period;
			fade++;
			start_palette_fade(blocks, period, from, to, palette_offset);
			fades_left--;
		} while (fades_left != 0u);
	}
}

/* Starts the palette fades of list R19 backwards (start_palette_fade from each record's second palette
   to its first): the road's colours back after a change of page set. */
void road_surface_fade_back(const struct palette_fade_list *fade_list)
{
	uint8_t blocks = 0, period = 0;
	uint16_t palette_offset = 0;
	uint32_t fades_left = 0;
	const uint16_t *from = NULL, *to = NULL;
	const struct palette_fade_entry *fade = NULL;
	uint32_t fade_count = 0;

	fade_count = fade_list->length / 0xCu;
	fades_left = fade_count;
	fade = fade_list->fades;
	if (fade_count != 0u)
	{
		do
		{
			to = fade->from;
			from = fade->to;
			palette_offset = fade->palette_offset;
			blocks = fade->blocks;
			period = fade->period;
			fade++;
			start_palette_fade(blocks, period, from, to, palette_offset);
			fades_left--;
		} while (fades_left != 0u);
	}
}

/* Starts the palette fades of list R19 (start_palette_fade for each record) and a
   race_background_fade_watch that keeps them; with an empty list clears screen background_fading (the
   background's palettes are changing) at once. */
void race_background_fade_palettes(const struct palette_fade_list *fade_list)
{
	uint8_t blocks = 0, period = 0;
	uint16_t palette_offset = 0;
	uint32_t fades_left = 0;
	struct object **fade_slot = NULL;
	struct object *object = NULL;
	const uint16_t *from = NULL, *to = NULL;
	const struct palette_fade_entry *fade = NULL;
	uint32_t fade_count = 0;

	fade_count = fade_list->length / 0xCu;
	fades_left = fade_count;
	fade = fade_list->fades;
	if (fade_count == 0u)
	{
		screen->background_fading = 0u;
		return;
	}
	object = start_object();
	object->handler = FUNCTION_race_background_fade_watch_update;
	host_of(object)->race_background_fade_watch.background = current_object;
	object->race_background_fade_watch.count = fades_left;
	fade_slot = &host_of(object)->race_background_fade_watch.fades[0];
	do
	{
		from = fade->from;
		to = fade->to;
		palette_offset = fade->palette_offset;
		blocks = fade->blocks;
		period = fade->period;
		fade++;
		fade_slot[0] = start_palette_fade(blocks, period, from, to, palette_offset);
		fades_left--;
		fade_slot++;
	} while (fades_left != 0u);
}

/* Waits for the background's palette fades (fades, count of them) to end, forgetting each as it ends
   (its flags bit 0 clear); then clears screen background_fading (the background's palettes are changing)
   and ends. */
void race_background_fade_watch_update(void)
{
	uint8_t all_flags = 0, fade_flags = 0;
	uint32_t fades_left = 0;
	struct object **fade_slot = NULL;
	struct object *fade = NULL;

	all_flags = 0u;
	fade_slot = &host_of(current_object)->race_background_fade_watch.fades[0];
	fades_left = current_object->race_background_fade_watch.count;
	do
	{
		fade = fade_slot[0];
		fade_slot++;
		if (fade != NULL)
		{
			fade_flags = (uint8_t)(fade->flags | ((uint32_t)fade->flags_high << 8u) | ((uint32_t)fade->flags_upper << 16u));
			all_flags |= fade_flags;
			if ((fade_flags & 1u) == 0u)
				fade_slot[-1] = NULL;
		}
		fades_left--;
	} while (fades_left != 0u);
	if ((all_flags & 1u) == 0u)
	{
		screen->background_fading = 0u;
		current_object->flags = 0u;
	}
}

/* Starts a palette_fade of 16 colours from the palette at R10 to the one at R11, for palette offset R12
   (R0 blocks of 16 in its upload record), a step every R1 frames, the first after (screen
   palette_fades_started mod R1) + 1 (palette_fades_started counts the fades started); returns the
   object. */
struct object *start_palette_fade(uint8_t blocks, uint8_t period, const uint16_t *from, const uint16_t *to, uint16_t palette_offset)
{
	uint8_t phase = 0;
	struct object *object = NULL;

	object = start_object();
	object->handler = FUNCTION_palette_fade_prepare;
	host_of(object)->palette_fade.upload.list.length = 8u;
	host_of(object)->palette_fade.upload.list.entries = &host_of(object)->palette_fade.upload.entry;
	host_of(object)->palette_fade.upload.entry.colours = &object->palette_fade.colours[0];
	host_of(object)->palette_fade.upload.entry.place = palette_offset;
	host_of(object)->palette_fade.upload.entry.blocks = blocks;
	phase = remainder_u8(screen->palette_fades_started, period);
	screen->palette_fades_started++;
	object->palette_fade.delay = phase + 1u;
	object->palette_fade.period = period;
	host_of(object)->palette_fade.from = from;
	host_of(object)->palette_fade.to = to;
	host_of(object)->palette_fade.colour_place = &object->palette_fade.colours[0];
	host_of(object)->palette_fade.difference_place = &object->palette_fade.differences[0];
	object->palette_fade.colours_left = 0x10u;
	return object;
}

/* Prepares a palette fade, one colour a frame for its 16 (colours_left): the colour of the first palette
   (from) into its colours (34 on) and its red, green and blue (five bits each) less those of the second
   (to) into its differences (54 on); then palette_fade_step. */
void palette_fade_prepare(void)
{
	uint16_t from_colour = 0, to_colour = 0;
	const uint16_t *from = NULL, *to = NULL;
	uint16_t *colour_place = NULL;
	int8_t *difference_place = NULL;
	uint8_t colours_left = 0;

	from = host_of(current_object)->palette_fade.from;
	to = host_of(current_object)->palette_fade.to;
	colour_place = host_of(current_object)->palette_fade.colour_place;
	difference_place = host_of(current_object)->palette_fade.difference_place;
	from_colour = from[0];
	to_colour = to[0];
	colour_place[0] = from_colour;
	colour_place++;
	difference_place[0] = (from_colour & 0x1Fu) - (to_colour & 0x1Fu);
	difference_place++;
	from_colour = from_colour >> 5;
	to_colour = to_colour >> 5;
	difference_place[0] = (from_colour & 0x1Fu) - (to_colour & 0x1Fu);
	difference_place++;
	difference_place[0] = ((from_colour >> 5) & 0x1Fu) - ((to_colour >> 5) & 0x1Fu);
	difference_place++;
	colours_left = current_object->palette_fade.colours_left;
	current_object->palette_fade.colours_left = colours_left - 1u;
	from++;
	to++;
	if (colours_left == 1u)
	{
		current_object->handler = FUNCTION_palette_fade_step;
		palette_fade_step();
		return;
	}
	host_of(current_object)->palette_fade.from = from;
	host_of(current_object)->palette_fade.to = to;
	host_of(current_object)->palette_fade.colour_place = colour_place;
	host_of(current_object)->palette_fade.difference_place = difference_place;
}

/* Every period frames (delay; start_palette_fade staggers the first) moves each of the 16 colours one
   step of each of red, green and blue toward the second palette (by its differences, counted down to 0)
   and queues them (queue_palette_list with its record at 28: 8 bytes, the colours, palette_offset,
   blocks); ends when no colour moved, or when the screen fades out (screen flags bit 0, with fade_kind
   at most 5 and even). */
void palette_fade_step(void)
{
	uint8_t fade_kind = 0;
	uint16_t colour_step = 0;
	uint32_t colours_left = 0;
	uint16_t *colour_place = NULL;
	int8_t *difference_place = NULL;
	uint8_t delay = 0;

	if ((screen->flags & 1u) != 0u)
	{
		fade_kind = screen->fade_kind;
		if ((int8_t)fade_kind <= 5 && (fade_kind & 1u) == 0u)
		{
			current_object->flags = 0u;
			return;
		}
	}
	delay = current_object->palette_fade.delay;
	current_object->palette_fade.delay = delay - 1u;
	if (delay != 1u)
		return;
	current_object->palette_fade.delay = current_object->palette_fade.period;
	difference_place = &current_object->palette_fade.differences[0];
	colour_place = &current_object->palette_fade.colours[0];
	colour_step = 0u;
	colours_left = 0x10u;
	for (;;)
	{
		if (difference_place[0] < 0)
		{
			difference_place[0]++;
			colour_step++;
			difference_place++;
			if (difference_place[0] < 0)
			{
				difference_place[0]++;
				colour_step += 0x20u;
				difference_place++;
			}
			else if (difference_place[0] > 0)
			{
				difference_place[0]--;
				colour_step -= 0x20u;
				difference_place++;
			}
			else
				difference_place++;
		}
		else if (difference_place[0] > 0)
		{
			difference_place[0]--;
			colour_step--;
			difference_place++;
			if (difference_place[0] < 0)
			{
				difference_place[0]++;
				colour_step += 0x20u;
				difference_place++;
			}
			else if (difference_place[0] > 0)
			{
				difference_place[0]--;
				colour_step -= 0x20u;
				difference_place++;
			}
			else
				difference_place++;
		}
		else
		{
			difference_place++;
			if (difference_place[0] < 0)
			{
				difference_place[0]++;
				colour_step += 0x20u;
				difference_place++;
			}
			else
			{
				if (difference_place[0] <= 0)
				{
					difference_place++;
					if (difference_place[0] >= 0)
					{
						if (difference_place[0] <= 0)
						{
							difference_place++;
							colour_place++;
							colours_left--;
							if (colours_left != 0u)
								continue;
							current_object->flags = 0u;
							return;
						}
						difference_place[0]--;
						colour_step -= 0x400u;
						difference_place++;
						break;
					}
					difference_place[0]++;
					colour_step += 0x400u;
					difference_place++;
					break;
				}
				difference_place[0]--;
				colour_step -= 0x20u;
				difference_place++;
			}
		}
		if (difference_place[0] < 0)
		{
			difference_place[0]++;
			colour_step += 0x400u;
			difference_place++;
			break;
		}
		if (difference_place[0] > 0)
		{
			difference_place[0]--;
			colour_step -= 0x400u;
			difference_place++;
			break;
		}
		difference_place++;
		break;
	}
	for (;;)
	{
		colour_place[0] += colour_step;
		colours_left--;
		colour_place++;
		if (colours_left == 0u)
			break;
		colour_step = 0u;
		if (difference_place[0] < 0)
		{
			difference_place[0]++;
			colour_step++;
			difference_place++;
		}
		else if (difference_place[0] > 0)
		{
			difference_place[0]--;
			colour_step--;
			difference_place++;
		}
		else
			difference_place++;
		if (difference_place[0] < 0)
		{
			difference_place[0]++;
			colour_step += 0x20u;
			difference_place++;
		}
		else if (difference_place[0] > 0)
		{
			difference_place[0]--;
			colour_step -= 0x20u;
			difference_place++;
		}
		else
			difference_place++;
		if (difference_place[0] < 0)
		{
			difference_place[0]++;
			colour_step += 0x400u;
			difference_place++;
			continue;
		}
		if (difference_place[0] > 0)
		{
			difference_place[0]--;
			colour_step -= 0x400u;
			difference_place++;
			continue;
		}
		difference_place++;
	}
	queue_palette_list(&host_of(current_object)->palette_fade.upload.list);
}
