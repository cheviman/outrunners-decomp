/**
 *    Name:        arcade/memory_test.c
 *    Description: the memory test of the board's RAM chips, MEMORY TEST in the test mode's menu: the arcade's own, kept as the original and not translated (the measures leave arcade/ out)
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    16-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the game's V70 program decompiled into C by
 *    tools/decompile.py, with the names of symbols.txt.
 */
#include "game.h"

/* The memory test's results, each frame: TEST goes back to the menu; PUSH TEST BUTTON TO EXIT blinks
   (test_mode_blink_prompt). */
void test_mode_memory_test_run(uint16_t character)
{
	if ((world->test_mode_buttons_pressed & 2u) != 0u)
		world->test_mode_routine = FUNCTION_test_mode_menu;
	test_mode_blink_prompt(character);
}

/* Draws the memory test's page (MEMORY TEST, 837-8890 <ROM> and its four chips, 837-8676 <RAM> and its
   21, NOW TESTING) and each chip's result from memory_test_results beside its name: ---- (not yet),
   TEST, GOOD or BAD. */
uint16_t test_mode_memory_test_draw(uint16_t cell_value)
{
	uint16_t cell_contents = 0;
	uint32_t results_left = 0;
	uint8_t *result_place = NULL;
	const struct memory_test_result_text *result_text = NULL;
	uint16_t *const *result_cells = NULL;
	const struct test_mode_text_line *text = NULL;
	uint16_t *text_place = NULL;
	uint16_t *cell = NULL;
	uint8_t colour = 0, character = 0, character_1 = 0, character_2 = 0;

	text = memory_test_page_text;
	test_mode_draw_texts(cell_value, text);
	result_place = &game->memory_test_results[0];
	result_cells = memory_test_result_cells;
	text_place = &video->text_layer[TEXT_CELL(0, 0)];
	results_left = 0x19u;
	do
	{
		result_text = &memory_test_result_texts[result_place[0]];
		colour = result_text->colour;
		cell = result_cells[0];
		result_cells++;
		text_place = cell;
		character = result_text->character_0;
		cell_contents = (uint16_t)((uint16_t)((uint32_t)colour << 8) | character);
		text_place[0] = cell_contents;
		text_place++;
		character_1 = result_text->character_1;
		cell_contents = (uint16_t)((cell_contents & ~0xFFu) | character_1);
		text_place[0] = cell_contents;
		text_place++;
		character_2 = result_text->character_2;
		cell_contents = (uint16_t)((cell_contents & ~0xFFu) | character_2);
		text_place[0] = cell_contents;
		text_place++;
		cell_contents = (uint16_t)((cell_contents & ~0xFFu) | result_text->character_3);
		text_place[0] = cell_contents;
		text_place++;
		results_left--;
		result_place++;
	} while (results_left != 0u);
	return cell_contents;
}
