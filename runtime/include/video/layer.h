/**
 *    Name:        layer.h
 *    Description: the video layer: the memories the game draws into, with no board in them
 *    Version:     0.1.0
 *    Created:     14-12-2026
 *    Modified:    15-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The decompiled game (src/) draws by writing the layer's records: the sprite list's entries (struct
 *    sprite_entry, src/ram.h's struct sprite_ram), the text layer's cells, the tiles' pixels and pages, the layers'
 *    scrolls and line tables (struct video_ram). Its areas `video` and `sprites` (runtime/src/layer_memories.c,
 *    memory.BOARD_AREAS) are these memories, and so is every address of theirs it reads or writes (board(),
 *    s32_read16 and the rest). runtime/src/video_layer.c is the PC's back-end: it hands them to the board's devices
 *    when they read them, as their bytes; a port gives them to its own hardware.
 */
#ifndef VIDEO_LAYER_H
#define VIDEO_LAYER_H

#include <stdint.h>

#include "s32/machine.h"

/* The layer's memories, laid out as the board's video RAM and sprite RAM are (16-bit words, each in the order
   s32/byte_order.h keeps), so that the game's structures lie over them as they did over the board's */
struct video_layer
{
	_Alignas(16) uint8_t video_ram[S32_VIDEO_RAM_SIZE];
	_Alignas(16) uint8_t sprite_ram[S32_SPRITE_RAM_SIZE];
};

extern struct video_layer video_layer;

/* The PC's back-end. video_layer_start: the layer as the board powers on (its memories' power-on contents);
   video_layer_show: the layer's memories into the board's, at the moments its devices read them (VBLANK, before
   the frame is drawn; the sprite chip taking the list; the state's hash). Between those moments nothing reads the
   board's memories but the game, which reads the layer's */
void video_layer_start(void);
void video_layer_show(void);

/* What the game sets of the picture besides its memories, by the layer's calls (memory.DEVICE_CALLS); the PC's back-end
   (runtime/src/video_devices.c, with the game) writes the board's device at each call. A place is a device's number and
   the offset in it (DEVICE_PLACE: the screen's palette or mixer and the colour's or register's place there), a name a
   register's (enum device_register), a colour the board's 15-bit colour. */
/* the palettes: a screen's background colour (BACKGROUND_COLOUR_1, _2); a colour at its place; two colours, the first
   at the place and the second after it (the low and high halves of 'colours'); 'count' places from 'place' in one
   colour; 'count' colours of a table: each fill and copy gives back the place past its last colour */
void video_background(uint32_t name, uint16_t colour);
void video_colour(uint32_t place, uint16_t colour);
void video_colours(uint32_t place, uint32_t colours);
uint32_t video_colour_fill(uint32_t place, uint32_t count, uint32_t colour);
uint32_t video_colour_copy(uint32_t place, const uint16_t *colours, uint32_t count);
/* the mixers: two registers by the first's name (the colour offsets, MIXER_1_OFFSET_0_RED...), the low half the first;
   one register at its place; 'count' of the settings the game keeps (struct mixer_register_set) from 'place' up;
   'count' settings of a table (the defaults), the last first, down to 'place' */
void video_mixer_pair(uint32_t name, uint32_t values);
void video_mixer(uint32_t place, uint16_t value);
void video_mixer_copy(uint32_t place, uint16_t *values, uint32_t count);
void video_mixer_table_down(uint32_t place, const uint16_t *table, uint32_t count);
/* the sprite chip: a control register by its name (SPRITE_RENDER_REQUEST: draw or erase a frame), or at its place */
void video_sprite_chip(uint32_t name, uint16_t value);
void video_sprite_chip_at(uint32_t place, uint16_t value);
/* the sprite list's links (memory.RECORD_LINKS): the group of entries the game has drawn ends with a jump on to the
   group drawn before it in the same depth layer, whose link the layer gives (video_sprite_link: 0 is none) and the
   game keeps (its depth layers' heads); the halfway copy of the list jumps to the copy of that group */
struct sprite_entry;
void video_sprite_jump(struct sprite_entry *entry, uint32_t link);
void video_sprite_copy_jump(struct sprite_entry *copy, uint32_t link);
uint16_t video_sprite_link(const struct sprite_entry *entry);
/* the end of a sprite list: the entry after a screen's last group when the frame draws nothing (init_sprite_lists) */
void video_sprite_end(struct sprite_entry *entry);
/* an entry drawn as nothing: a draw command with no flags and an image of no size (the chip's first two words cleared),
   the rest of the entry as it was (memory.DRAW_HANDED: the halfway copy of the road's branch, fork_branch_draw) */
void video_sprite_none(struct sprite_entry *entry);
/* the sprite lists' start, from the list's first record on: the chip's start commands (the clip, the origin, the jumps
   to the two screens' lists, an end), the program's table sprite_ram_start_entries (memory.TABLE_CALLS) */
void video_sprite_lists_start(struct sprite_entry *entries);
/* the chip's colour tables in sprite RAM, outside the lists, from the given record on (memory.TABLE_CALLS:
   load_sprite_ram_tables at boot): the solid colour blocks (30 records), the indirect colour tables sprites take
   from sprite RAM (576 records), and the last twelve tables of sixteen halfwords (24 records) */
void video_sprite_solid_colours(struct sprite_entry *entries);
void video_sprite_indirect_colours(struct sprite_entry *entries);
void video_sprite_last_colours(struct sprite_entry *entries);
/* a jump of the sprite list from an entry on to another (memory.BOARD_JUMP_MEMBERS: a list's end on to entry 3 or 4,
   entries 2 and 3 on to the lists just finished), the entry the program's record says (the loader's pointer) */
void video_sprite_jump_to(struct sprite_entry *entry, const struct sprite_entry *to);
/* a sprite the game draws (memory.DRAW_CALLS), into the list's entry: its flags (the program's piece attributes with
   the object's flips xor-ed in: flip x bit 6, flip y bit 7, the alignment bits 0-3, 8 bits a pixel bit 9...), its height
   and width on the screen, its place, its image (the program's record of the image at one size: where the image is in
   the sprite ROM and how big it is there, which only the back-end reads; the game reads the image's height and width
   on the screen from it), its palette (the colour its pens start at) and the screen's bit the game keeps (0 or 0x800) */
struct sprite_size_step;
void video_sprite(struct sprite_entry *entry, uint16_t flags, uint16_t height, uint16_t width, uint16_t y, uint16_t x,
	const struct sprite_size_step *image, uint16_t palette, uint16_t screen_bit);
/* a sprite of a text the game draws (memory.TEXT_SPRITE_CALLS), into the list's entry: the font's 8x8 piece of the
   character (the font is the program's: its words are the back-end's), at its place, with its palette (the text's
   attribute) and the screen's bit the game keeps (0 or 0x800) */
void video_text_sprite(struct sprite_entry *entry, uint16_t y, uint16_t x, uint16_t character, uint16_t palette,
	uint16_t screen_bit);
/* the video chip's registers (memory.BLOCK_CALLS), by their numbers (enum video_register: video_control,
   nbg0_scroll_x...), with the values the game keeps of them (game->video_registers): one register; one or-ed or and-ed
   with a mask; two from the first (a tile layer's 16.16 scroll, the fraction the first); the high byte of one (the
   line control's); 'count' of them from the first, from the game's copy or the program's table */
void video_register(uint32_t number, uint16_t value);
void video_register_or(uint32_t number, uint16_t mask);
void video_register_and(uint32_t number, uint16_t mask);
void video_register_pair(uint32_t number, uint32_t values);
void video_register_high_byte(uint32_t number, uint8_t value);
void video_registers_send(uint32_t number, const uint16_t *values, uint32_t count);

/* step 9, v9h: the tile pages (memory.DEVICE_CALLS, DEVICE_READ_CALLS): the tilemaps' pages the game unpacks into the
   layer's tile memory, a byte at a time, at a place of it (DEVICE_PLACE(TILE_PAGES, offset): the page at 0x400 * page,
   a page 512 tiles of 16 bits, the program's packed data's format); and a byte of it read back, where the unpacker
   copies a match from what it has unpacked. A byte is the one at its place in the 16-bit words the layer keeps in the
   host's order (the back-end finds its lane) */
void video_tile_byte(uint32_t place, uint8_t value);
uint8_t video_tile_byte_at(uint32_t place);
/* and a tile page cleared, 'count' halfwords of 'value' from its place (clear_tile_page, which only unused code
   calls): the place past the last */
uint32_t video_tile_halfwords_set(uint32_t place, uint32_t count, uint32_t value);

/* step 9, t9h: a cell of the text layer as the layer keeps it (memory.TEXT_CELL_STORAGE: video->text_layer's values):
   its character of the text font (0-511) and its colour (its palette, 0-127), a halfword wide like the chip's cell, so
   the layer's memory keeps the board's places. The game reaches it only through the calls below; the back-end packs
   the chip's halfword (the character in the low 9 bits, the colour above) where it shows the layer to the board
   (video_layer_show), so the cell's bits in memory are the host compiler's, never read as a word */
struct text_cell
{
	uint16_t character : 9;
	uint16_t colour : 7;
};
_Static_assert(sizeof(struct text_cell) == 2, "a text cell is a halfword wide, as the chip's");

/* the text layer's cells (memory.TEXT_CELL_CALLS, step 9 t9): a cell of the game's text layer (video->text_layer) shows
   'character' of the text font (0-511) in 'colour' (its palette, 0-127); the game passes them apart, the back-end
   writes the board's halfword */
void video_text(struct text_cell *cell, uint16_t character, uint16_t colour);
/* a cell's character and colour each xor-ed with those given (the cursor's blink): not 0 if the cell then shows
   something (its character or its colour is not 0); a cell given 'colour', its character kept */
uint16_t video_text_flip(struct text_cell *cell, uint16_t character, uint16_t colour);
void video_text_colour(struct text_cell *cell, uint16_t colour);

/* step 9, v9i: a move of the layer's tile memory, 'count' halfwords from the place 'from' to the place 'to', from the
   first up (road_tiles_change_update: a tile page into another, or 16 halfwords of it a frame); the places as
   video_tile_byte's (memory.DEVICE_MOVES) */
void video_tile_halfwords_move(uint32_t to, uint32_t from, uint32_t count);

/* step 9, v9i: an entry of the sprite list that is a clip command an object keeps ready in its fields (crest_clip's
   clip, src/ram.h's struct sprite_clip_command: 7000 and the area's bottom, left and right), its 8 words as the object
   has them (draw_object_command, draw mode 6: the list's entry and its halfway copy; memory.DRAW_RECORD_COPIES) */
struct sprite_clip_command;
void video_sprite_command(struct sprite_entry *entry, const struct sprite_clip_command *command);

/* the text layer's cells filled (TEXT_CELL_CALLS' fill, step 9 t9b): 'count' cells from 'cell' on each given 'character'
   in 'colour' (the test mode's clears with a blank cell) */
void video_text_fill(struct text_cell *cell, uint32_t count, uint16_t character, uint16_t colour);

/* step 9, t9d: a cell's character and colour each and-ed with those given (TEXT_CELL_CALLS' mask: the test mode's
   colour_line clears the colour's three low bits): not 0 if the cell then shows something (its character or its colour
   is not 0); and a colour or-ed into a cell's, its character kept (colour_or: the line's new colour) */
uint16_t video_text_mask(struct text_cell *cell, uint16_t character, uint16_t colour);
void video_text_colour_or(struct text_cell *cell, uint16_t colour);

/* step 9, t9h: a cell read back: not 0 if it shows something (its character or its colour is not 0); its character
   (0-511). And the board's word of a cell, from the code that is not translated (memory.TEXT_CELL_WORDS: the unused
   print_text_layer_halfwords, the arcade's memory test): the character in its low 9 bits, the colour above; and the
   cell's word as the chip has it (the back-end packs its own: video_layer_show) */
uint16_t video_text_shows(const struct text_cell *cell);
uint16_t video_text_character(const struct text_cell *cell);
void video_text_word(struct text_cell *cell, uint16_t word);
uint16_t video_text_cell_word(const struct text_cell *cell);

#endif
