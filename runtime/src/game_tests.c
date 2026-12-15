/**
 *    Name:        game_tests.c
 *    Description: the test mode's pages that test the board's chips, the game's own (memory.BOARD_TESTS)
 *    Version:     0.1.0
 *    Created:     13-12-2026
 *    Modified:    13-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 */
#include "game.h"

#include <string.h>

/* The MEMORY TEST (memory.BOARD_TESTS): the board's measures its 4 ROM and 21 RAM chips, one after another, and shows
   each one's result. The game has none, so its page comes up at once with all of them GOOD, and PUSH TEST BUTTON TO
   EXIT; the screens it blanks are set up again, as there */
void test_mode_memory_test(void)
{
	enum { MEMORY_TEST_GOOD = 2 };    /* (memory_test_result_texts') */

	test_mode_clear_text();
	init_video();
	init_sprite_lists();
	test_mode_set_up_colours();
	memset(game->memory_test_results, MEMORY_TEST_GOOD, sizeof(game->memory_test_results));
	test_mode_memory_test_draw(0);
	test_mode_show_exit_prompt();
	world->test_mode_routine = FUNCTION_test_mode_memory_test_run;
	test_mode_memory_test_run(0);
}
