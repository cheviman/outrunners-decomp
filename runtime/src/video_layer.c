/**
 *    Name:        video_layer.c
 *    Description: the video layer's back-end for the PC: the board's video RAM and sprite RAM from the layer's
 *    Version:     0.1.0
 *    Created:     14-12-2026
 *    Modified:    19-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The game draws into the layer's memories (video/layer.h). The board's devices (the renderer, runtime/src/video.c;
 *    the sprite chip; the state's hash, which the comparison with the reference reads) read the board's memories only
 *    at the game's waits (runtime/src/machine.c: VBLANK, the sprite update, the hash), so the back-end copies the
 *    layer's into them there: at each of those moments they hold what the original's had, byte for byte. The text
 *    layer's cells are the layer's records (struct text_cell): the copy packs each one's chip halfword.
 */
#include <string.h>

#include "video/layer.h"

struct video_layer video_layer;

/* (the text layer's cells, 31F000-31FEFF: the layer keeps them as struct text_cell (step 9 t9h), the board's memory as
   the chip's halfwords in the host's order; the rest of the video RAM is the same in both) */
#define TEXT_PLACE 0x1F000u
#define TEXT_CELLS 0x780u

static struct text_cell *text_cells(void)
{
	return (struct text_cell *)&video_layer.video_ram[TEXT_PLACE];
}

/* a cell from the chip's halfword (the character in its low 9 bits, the colour above), and the chip's halfword of a
   cell: the back-end's own packing, so the board's runtime needs nothing of the game's (runtime/src/video_devices.c's
   video_text_word and video_text_cell_word are the game's, for the code that is not translated; the reference tools
   link this library without the game) */
static void cell_from_word(struct text_cell *cell, uint16_t word)
{
	cell->character = (uint16_t)(word & 0x1FFu);
	cell->colour = (uint16_t)(word >> 9u);
}

static uint16_t cell_word(const struct text_cell *cell)
{
	return (uint16_t)(cell->character | ((uint32_t)cell->colour << 9u));
}

void video_layer_start(void)
{
	/* (the board's power-on contents: MAME's video start sets a register of the video RAM) */
	memcpy(video_layer.video_ram, s32_board.video_ram, sizeof(video_layer.video_ram));
	memcpy(video_layer.sprite_ram, s32_board.sprite_ram, sizeof(video_layer.sprite_ram));
	for (uint32_t number = 0; number < TEXT_CELLS; number++)
	{
		uint16_t word;

		memcpy(&word, &s32_board.video_ram[TEXT_PLACE + number * 2u], sizeof word);
		cell_from_word(&text_cells()[number], word);
	}
}

void video_layer_show(void)
{
	memcpy(s32_board.video_ram, video_layer.video_ram, sizeof(s32_board.video_ram));
	memcpy(s32_board.sprite_ram, video_layer.sprite_ram, sizeof(s32_board.sprite_ram));
	for (uint32_t number = 0; number < TEXT_CELLS; number++)
	{
		const uint16_t word = cell_word(&text_cells()[number]);

		memcpy(&s32_board.video_ram[TEXT_PLACE + number * 2u], &word, sizeof word);
	}
}
