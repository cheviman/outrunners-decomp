/**
 *    Name:        video_devices.c
 *    Description: the video layer's back-end for the PC: the colours, the mixers' settings and the sprite chip's mode
 *                 the game hands the layer, written to the board's devices
 *    Version:     0.1.0
 *    Created:     14-12-2026
 *    Modified:    15-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The game's C hands the layer what it sets of the picture by the layer's calls (video/layer.h: video_colour,
 *    video_mixer_copy, video_sprite_chip...; memory.DEVICE_CALLS writes them). On the PC each call writes the board's
 *    device at once, at the place or the register the game names, as the original wrote it there: the palette's own
 *    behaviour (the mirror into the other half while blending, the alternate format) and the mixer's stay the board's
 *    (runtime/src/machine.c), and the state compared with the reference is the same byte for byte. A port writes
 *    its own back-end: the place is the device's number and the offset in it (DEVICE_PLACE), the colour the board's
 *    15-bit colour. The video chip's registers are the layer's memory (video->registers), written where the game
 *    names them. The sprite list's links are the sprite chip's words: a jump is 0x8000 and the entry's number, its
 *    first two fields the 32 bits of the link (command, and source_size its high half).
 */
#include "game.h"

/* ---- the palettes ---- */

void video_background(uint32_t name, uint16_t colour)
{
	mem_write16(device_address(name), colour);
}

void video_colour(uint32_t place, uint16_t colour)
{
	mem_write16(device_address_of(place), colour);
}

void video_colours(uint32_t place, uint32_t colours)
{
	mem_write32(device_address_of(place), colours);
}

uint32_t video_colour_fill(uint32_t place, uint32_t count, uint32_t colour)
{
	return place_after(place, set_halfwords(device_address_of(place), count, colour));
}

uint32_t video_colour_copy(uint32_t place, const uint16_t *colours, uint32_t count)
{
	return place_after(place, copy_table_halfwords(device_address_of(place), colours, count));
}

/* ---- the mixers ---- */

void video_mixer_pair(uint32_t name, uint32_t values)
{
	mem_write32(device_address(name), values);
}

void video_mixer(uint32_t place, uint16_t value)
{
	mem_write16(device_address_of(place), value);
}

void video_mixer_copy(uint32_t place, uint16_t *values, uint32_t count)
{
	copy_table_halfwords(device_address_of(place), values, count);
}

void video_mixer_table_down(uint32_t place, const uint16_t *table, uint32_t count)
{
	copy_table_backward(device_address_of(place), table, count);
}

/* ---- the sprite chip ---- */

void video_sprite_chip(uint32_t name, uint16_t value)
{
	mem_write16(device_address(name), value);
}

void video_sprite_chip_at(uint32_t place, uint16_t value)
{
	mem_write16(device_address_of(place), value);
}

/* ---- the sprite list's links ---- */

void video_sprite_jump(struct sprite_entry *entry, uint32_t link)
{
	entry->command = (uint16_t)link;
	entry->source_size = (uint16_t)(link >> 16u);
}

void video_sprite_copy_jump(struct sprite_entry *copy, uint32_t link)
{
	/* (the copy of the group SPRITE_HALFWAY entries on, the link as the 16 bits the chip reads) */
	copy->command = (uint16_t)(link + SPRITE_HALFWAY);
	copy->source_size = 0u;
}

uint16_t video_sprite_link(const struct sprite_entry *entry)
{
	return (uint16_t)((uint16_t)(entry - sprites->entries) | 0x8000u);
}

void video_sprite_end(struct sprite_entry *entry)
{
	entry->command = 0xFFFFu;    /* (the chip's end of the list) */
}

void video_sprite_lists_start(struct sprite_entry *entries)
{
	memcpy(entries, sprite_ram_start_entries, 5u * sizeof entries[0]);    /* (five records, the table's 40 halfwords) */
}

void video_sprite_solid_colours(struct sprite_entry *entries)
{
	memcpy(entries, solid_colour_blocks, 30u * sizeof entries[0]);    /* (the table's 240 halfwords) */
}

void video_sprite_indirect_colours(struct sprite_entry *entries)
{
	memcpy(entries, indirect_colour_tables, 576u * sizeof entries[0]);    /* (the table's 4608 halfwords) */
}

void video_sprite_last_colours(struct sprite_entry *entries)
{
	memcpy(entries, last_colour_tables, 24u * sizeof entries[0]);    /* (the table's 192 halfwords) */
}

void video_sprite_none(struct sprite_entry *entry)
{
	entry->command = 0u;    /* (a draw command with no flags...) */
	entry->source_size = 0u;    /* (...of an image of no size: the chip draws nothing) */
}

void video_sprite_jump_to(struct sprite_entry *entry, const struct sprite_entry *to)
{
	entry->command = video_sprite_link(to);    /* (the chip's jump: 0x8000 | the entry's number) */
}

/* ---- the sprites ---- */
/* (the sprite chip's 8 words of an entry from what the game draws: the program's image record holds the image's place
   in the sprite ROM and its size there as the chip takes them, the size in the second word, the place's bits 16-19 in
   the third word's top bits, its bank in the fourth's bits 13 and 15, its low 16 bits in the seventh; the screen's bit
   is the fourth word's bit 11) */

void video_sprite(struct sprite_entry *entry, uint16_t flags, uint16_t height, uint16_t width, uint16_t y, uint16_t x,
	const struct sprite_size_step *image, uint16_t palette, uint16_t screen_bit)
{
	entry->command = flags;
	entry->source_size = image->source_size;
	entry->height = (uint16_t)(height | image->height_bits);
	entry->width = (uint16_t)(width | image->width_bits | screen_bit);
	entry->y = y;
	entry->x = x;
	entry->image = image->rom_offset;
	entry->palette = palette;
}

/* (a text's sprite: the program's tables of the font hold its first two words, its size with the place's bits 16-19
   in the height's top bits, and the low 16 bits of its place in the sprite ROM, where the characters are 8 apart) */
void video_text_sprite(struct sprite_entry *entry, uint16_t y, uint16_t x, uint16_t character, uint16_t palette,
	uint16_t screen_bit)
{
	entry->command = (uint16_t)text_sprite_words_0_1;
	entry->source_size = (uint16_t)(text_sprite_words_0_1 >> 16u);
	entry->height = (uint16_t)text_sprite_size;
	entry->width = (uint16_t)((text_sprite_size >> 16u) | screen_bit);
	entry->y = y;
	entry->x = x;
	entry->image = (uint16_t)(text_sprite_font + 8u * character);
	entry->palette = palette;
}

/* ---- the video chip's registers ---- */
/* (the layer's memory, video->registers, which video_layer_show hands to the board where its video chip reads it; each
   register a halfword in the host's order, as the game's copy keeps it) */

void video_register(uint32_t number, uint16_t value)
{
	video->registers[number] = value;
}

void video_register_or(uint32_t number, uint16_t mask)
{
	video->registers[number] |= mask;
}

void video_register_and(uint32_t number, uint16_t mask)
{
	video->registers[number] &= mask;
}

void video_register_pair(uint32_t number, uint32_t values)
{
	video->registers[number] = (uint16_t)values;
	video->registers[number + 1u] = (uint16_t)(values >> 16u);
}

void video_register_high_byte(uint32_t number, uint8_t value)
{
	video->registers[number] = (uint16_t)((video->registers[number] & 0xFFu) | ((uint32_t)value << 8u));
}

void video_registers_send(uint32_t number, const uint16_t *values, uint32_t count)
{
	memcpy(&video->registers[number], values, count * sizeof values[0]);
}

/* ---- the tile pages (step 9, v9h) ---- */

void video_tile_byte(uint32_t place, uint8_t value)
{
	*board_byte(device_address_of(place)) = value;    /* (the layer's video RAM, the byte's lane: game/support.h) */
}

uint8_t video_tile_byte_at(uint32_t place)
{
	return *board_byte(device_address_of(place));
}

uint32_t video_tile_halfwords_set(uint32_t place, uint32_t count, uint32_t value)
{
	return place_after(place, set_halfwords(device_address_of(place), count, value));
}

/* ---- the text layer's cells (step 9 t9) ---- */
/* (the chip's halfword of a cell: the character in the low 9 bits, the colour above; the sum cut to 16 bits is the
   word the original wrote for every value it wrote, the game having moved only the constants' high bits out. The layer
   keeps a cell as its character and its colour, struct text_cell (step 9 t9h): each call works out the word as the
   original's did and keeps its two parts, which give the word back whole) */

void video_text(struct text_cell *cell, uint16_t character, uint16_t colour)
{
	video_text_word(cell, (uint16_t)(character + ((uint32_t)colour << 9u)));
}

uint16_t video_text_flip(struct text_cell *cell, uint16_t character, uint16_t colour)
{
	video_text_word(cell, video_text_cell_word(cell) ^ (uint16_t)(character | ((uint32_t)colour << 9u)));
	return video_text_shows(cell);
}

void video_text_colour(struct text_cell *cell, uint16_t colour)
{
	video_text_word(cell, (uint16_t)((video_text_cell_word(cell) & 0x1FFu) | ((uint32_t)colour << 9u)));
}

/* ---- the tile pages' moves (step 9 v9i) ---- */
/* (the board's halfwords at the two places' addresses, a halfword at a time from the first up, as the original's
   string move did: in the host's order on both sides, so a big-endian host moves the same values) */

void video_tile_halfwords_move(uint32_t to, uint32_t from, uint32_t count)
{
	move_halfwords(device_address_of(to), device_address_of(from), count);
}

/* ---- a clip command an object keeps (step 9 v9i) ---- */
/* (the chip's 8 words of the entry from the record's fields, in their order, as the original's string move copied the
   object's halfwords: a value for each word, so a big-endian host writes the same entry) */

void video_sprite_command(struct sprite_entry *entry, const struct sprite_clip_command *command)
{
	entry->command = command->command;
	entry->source_size = command->bottom;
	entry->height = command->left;
	entry->width = command->right;
	entry->y = command->rest[0];
	entry->x = command->rest[1];
	entry->image = command->rest[2];
	entry->palette = command->rest[3];
}

/* ---- the text layer's cells filled (step 9 t9b) ---- */

void video_text_fill(struct text_cell *cell, uint32_t count, uint16_t character, uint16_t colour)
{
	uint16_t value = (uint16_t)(character + ((uint32_t)colour << 9u));

	while (count-- != 0u)
		video_text_word(cell++, value);
}

/* ---- the text layer's cells masked and recoloured (step 9 t9d) ---- */

uint16_t video_text_mask(struct text_cell *cell, uint16_t character, uint16_t colour)
{
	video_text_word(cell, video_text_cell_word(cell) & (uint16_t)(character | ((uint32_t)colour << 9u)));
	return video_text_shows(cell);
}

void video_text_colour_or(struct text_cell *cell, uint16_t colour)
{
	video_text_word(cell, video_text_cell_word(cell) | (uint16_t)((uint32_t)colour << 9u));
}

/* ---- a cell read back, and the board's word of a cell (step 9 t9h) ---- */
/* (the word is 0 exactly when the character and the colour both are; the character is its low 9 bits) */

uint16_t video_text_shows(const struct text_cell *cell)
{
	return (uint16_t)(cell->character != 0u || cell->colour != 0u);
}

uint16_t video_text_character(const struct text_cell *cell)
{
	return cell->character;
}

void video_text_word(struct text_cell *cell, uint16_t word)
{
	cell->character = (uint16_t)(word & 0x1FFu);
	cell->colour = (uint16_t)(word >> 9u);
}

uint16_t video_text_cell_word(const struct text_cell *cell)
{
	return (uint16_t)(cell->character | ((uint32_t)cell->colour << 9u));
}
