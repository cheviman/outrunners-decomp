/**
 *    Name:        race/link.c
 *    Description: the link between the cabinets: the ISDN connection, the network check at boot, the race's entries and progress, the course records, the records sent and received
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    04-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the game's V70 program decompiled into C by
 *    tools/decompile.py, with the names of symbols.txt.
 */
#include "game.h"

/* Never runs in the scenarios (ISDN only): the players on this side and on the other (race_copy
   players_this_side, players_other_side) into isdn_players_this_side and isdn_players_other_side, their
   sum into player_count (the race's players) and half of it into machine_count (its cabinets). */
void isdn_count_players(void)
{
	uint8_t player_sum = 0, players_this_side = 0;

	players_this_side = host_of(screen)->race_copy->players_this_side;
	player_sum = host_of(screen)->race_copy->players_other_side;
	world->isdn_players_this_side = players_this_side;
	world->isdn_players_other_side = player_sum;
	player_sum += players_this_side;
	world->player_count = player_sum;
	game->machine_count = player_sum >> 1;
}

/* Game mode 8, on ISDN only (never in the scenarios; take_screen_inputs goes to it while link_status
   says the line connects, bits 2-3), by mode_step: 0 a fade out (attract_lamps_update in 0 and 1); 1
   when it is over, no objects, the sound off, the screen's tilemaps, sprites and text off, palette
   031740, the lamps off (checkpoint_lamp, leader_lamp by index), clear_lcd, isdn_status_update started
   (the list at 000F70); 2 a fade in; 3 when it is over, 4; 4 when link_status says connected (bit 0:
   isdn_count_players) or no longer connecting (bits 2-3 clear), mode_timer 150 frames; 5 counts them
   down, then a fade out; 6 when it is over, game mode 2 (the title). */
void game_mode_isdn_connection(void)
{
	uint8_t link_status = 0;
	const uint32_t *handler_list = NULL;
	const struct palette_block *colour_block = NULL;
	struct screen_lamps *lamp_place = NULL;
	uint8_t mode_timer = 0;

	switch (screen->mode_step)
	{
	case 0:
		screen->fade_kind = 0u;
		screen->flags |= 1u;
		screen->mode_step++;
		attract_lamps_update();
		return;
	case 1:
		if ((screen->flags & 1u) != 0u)
		{
			attract_lamps_update();
			return;
		}
		screen->mode_step++;
		clear_objects();
		reset_screen_sound();
		reset_tile_layers();
		clear_sprite_group_count();
		clear_text_layer();
		colour_block = black_background_palette;
		queue_palette(colour_block);
		lamp_place = pointer_to(GAME_VARIABLES + screen->index * 4u);
		lamp_place->checkpoint = 0u;
		lamp_place->checkpoint_blinks = 0u;
		lamp_place->checkpoint_period = 0u;
		lamp_place->checkpoint_timer = 0u;
		lamp_place->leader = 0u;
		lamp_place->leader_blinks = 0u;
		lamp_place->leader_period = 0u;
		lamp_place->leader_timer = 0u;
		clear_lcd();
		handler_list = isdn_connection_objects;
		start_object_list(handler_list);
		return;
	case 2:
		screen->fade_kind = 1u;
		screen->flags |= 1u;
		screen->mode_step++;
		return;
	case 3:
		if ((screen->flags & 1u) == 0u)
		{
			screen->mode_step++;
			return;
		}
		return;
	case 4:
		break;
	case 5:
		mode_timer = (uint8_t)screen->mode_timer;
		screen->mode_timer = (screen->mode_timer & 0xFF00u) | (mode_timer - 1u & 0xFFu);
		if (mode_timer == 1u)
		{
			screen->fade_kind = 0u;
			screen->flags |= 1u;
			screen->mode_step++;
		}
		return;
	case 6:
		if ((screen->flags & 1u) == 0u)
		{
			screen->game_mode = 2u;
			screen->mode_step = 0u;
			screen->game_step = 0u;
			screen->game_mode_spare = 0u;
		}
		return;
	}
	link_status = screen->link_status;
	if ((link_status & 1u) != 0u)
	{
		isdn_count_players();
		screen->mode_step++;
		screen->mode_timer = (screen->mode_timer & 0xFF00u) | 0x96u;
		return;
	}
	if ((link_status & 0xCu) == 0u)
	{
		screen->mode_step++;
		screen->mode_timer = (screen->mode_timer & 0xFF00u) | 0x96u;
		return;
	}
}

/* Never runs in the scenarios: the ISDN connection screen's texts (game_mode_isdn_connection starts it
   from the list at 000F70), on the text layer (print_text_layer), by state: 0 by link_status: bit 0 ISDN
   SUCCESS, THIS SIDE, OTHER SIDE and TOTAL with the players (race_copy players_this_side,
   players_other_side and their sum, print_hex_byte), then 1; bits 2-3 clear ISDN FAILED, then 1; else
   ISDN CONECTING (sic) blinking every 8 frames (its blink_counter counting); 1 nothing more. */
void isdn_status_update(void)
{
	uint8_t link_status = 0, other_side_count = 0, players_other_side = 0, players_this_side = 0, this_side_count = 0, total_players = 0;
	uint16_t cell = 0;
	uint32_t blink_frames = 0;
	uint16_t *cell_place = NULL;
	const struct text_layer_record *text_record = NULL;

	switch (current_object->state)
	{
	case 0:
		break;
	case 1:
		return;
	}
	link_status = screen->link_status;
	if ((link_status & 1u) == 0u)
	{
		if ((link_status & 0xCu) == 0u)
		{
			current_object->state++;
			text_record = isdn_failed_text;
			print_text_layer(text_record);
			return;
		}
		blink_frames = current_object->isdn_status.blink_counter;
		blink_frames = (uint8_t)(blink_frames + 1u);
		current_object->isdn_status.blink_counter = blink_frames;
		blink_frames = blink_frames >> 3;
		text_record = isdn_connecting_texts[blink_frames & 1u];
		print_text_layer(text_record);
		return;
	}
	current_object->state++;
	text_record = isdn_success_text;
	print_text_layer(text_record);
	text_record = isdn_this_side_text;
	print_text_layer(text_record);
	text_record = isdn_other_side_text;
	print_text_layer(text_record);
	text_record = isdn_total_text;
	print_text_layer(text_record);
	cell = 0x6000u;
	players_this_side = host_of(screen)->race_copy->players_this_side;
	this_side_count = (uint8_t)players_this_side;
	cell_place = &video->text_layer[TEXT_CELL(24, 12)];
	print_hex_byte(players_this_side, cell, cell_place);
	players_other_side = host_of(screen)->race_copy->players_other_side;
	other_side_count = (uint8_t)players_other_side;
	cell_place = &video->text_layer[TEXT_CELL(24, 13)];
	print_hex_byte(players_other_side, cell, cell_place);
	total_players = (uint8_t)((uint32_t)this_side_count + other_side_count);
	cell_place = &video->text_layer[TEXT_CELL(24, 14)];
	print_hex_byte(total_players, cell, cell_place);
}

/* The network check after the test mode: network_check, or in ISDN mode (isdn_mode) the link board off
   for a moment, the link's variables (from machine_count), the board's memory at 800004 and 800600, this
   machine's two race records and all the players' records cleared, then network_check_isdn. */
void network_check_again(void)
{
	uint32_t delay = 0;

	if (game->eeprom.settings.isdn_mode == 0u)
	{
		network_check();
		return;
	}
	device_write16(LINK_BOARD_ON, 0u);
	r12 = 0x800000u;
	delay = BOARD_OFF_LOOPS;
	do
	{
		delay--;
	} while (delay != 0u);
	set_halfwords(machine_count_ADDRESS, 0x20u, 0u);
	set_halfwords(r12 + 4u, 0x10u, 0u);
	copy_table(set_halfwords(r12 + 0x600u, 0x200u, 0u), sine_table, 0x200u);
	memset(game->races, 0, sizeof game->races);
	memset(game->race_copies, 0, sizeof game->race_copies);
	network_check_isdn();
}

/* The network check at boot: the link board off (801000), the link's variables, the board's first bytes
   and all the race records cleared; with the STAND-ALONE setting (stand_alone into link_off) only
   network_check_stand_alone. Else it shows NETWORK CHECK (MASTER, SLAVE or ISDN) and BOARD CHECK, tests
   the board's memory (network_check_board_memory), writes its greeting V70 and turns the board on, waits
   for it (network_check_wait_board), checks the board's answer Z80 (network_check_greeting), waits
   again, shows the board's self-test (network_check_four_ics); in ISDN mode goes on to
   network_check_isdn; else gives the board this machine's role (link_master at 800004), waits, shows the
   self-test again (network_check_five_ics), waits for the board's flag (801002 bit 7) with CHECK NETWORK
   STATUS blinking, gives it this machine's number (800002 to 800E20) and FF at 800006, shows CHECK TRANS
   END until the board's 800008 is set (link_lost if 80000C is), and goes on to network_check_join. The
   test button (test_mode_on) gives it up at any wait (link_failed FF). */
void network_check(void)
{
	uint32_t left_caller = 0;
	const struct text_layer_record *text = NULL, *text_record = NULL;
	uint8_t board_status = 0;
	uint32_t board_flags_greeted = 0, board_flags_role = 0, board_flags_status = 0;

	device_write16(LINK_BOARD_ON, 0u);
	r12 = 0x800000u;
	set_halfwords(machine_count_ADDRESS, 0x20u, 0u);
	set_halfwords(r12, 8u, 0u);
	memset(game->races, 0, sizeof game->races);
	memset(game->race_copies, 0, sizeof game->race_copies);
	world->link_off = game->eeprom.settings.stand_alone;
	if (world->link_off != 0u)
	{
		network_check_stand_alone();
		return;
	}
	device_write8(LINK_BOARD_ON, 0u);
	text = network_check_master_text;
	if (game->eeprom.settings.link_master == 0u)
		text = network_check_slave_text;
	if (game->eeprom.settings.isdn_mode != 0u)
		text = network_check_isdn_text;
	print_text_layer(text);
	text = board_check_text;
	print_text_layer(text);
	left_caller = 0u;
	left_caller = network_check_board_memory(left_caller);
	if (left_caller != 0u)
		return;
	io_write16(r12, 0x56u);
	io_write16(r12 + 2u, 0x37u);
	io_write16(r12 + 4u, 0x30u);
	io_write8(r12 + 0x14u, 0u);
	device_write16(LINK_BOARD_FLAGS, 0u);
	device_write16(LINK_BOARD_ON, 1u);
	left_caller = 0u;
	left_caller = network_check_wait_board(left_caller);
	if (left_caller != 0u)
		return;
	left_caller = 0u;
	left_caller = network_check_greeting(left_caller);
	if (left_caller != 0u)
		return;
	board_flags_greeted = device_read32(LINK_BOARD_FLAGS);
	device_write32(LINK_BOARD_FLAGS, board_flags_greeted | 1u);
	wait_for_frame();
	left_caller = 0u;
	left_caller = network_check_wait_board(left_caller);
	if (left_caller != 0u)
		return;
	io_write8(r12 + 0xCu, 0u);
	left_caller = 0u;
	left_caller = network_check_four_ics(left_caller);
	if (left_caller != 0u)
		return;
	if (game->eeprom.settings.isdn_mode != 0u)
	{
		network_check_isdn();
		return;
	}
	io_write8(r12 + 4u, game->eeprom.settings.link_master);
	board_flags_role = device_read32(LINK_BOARD_FLAGS);
	device_write32(LINK_BOARD_FLAGS, board_flags_role & ~1u);
	wait_for_frame();
	left_caller = 0u;
	left_caller = network_check_wait_board(left_caller);
	if (left_caller != 0u)
		return;
	left_caller = 0u;
	left_caller = network_check_five_ics(left_caller);
	if (left_caller != 0u)
		return;
	board_flags_status = device_read32(LINK_BOARD_FLAGS);
	device_write32(LINK_BOARD_FLAGS, board_flags_status | 1u);
	do
	{
		wait_for_frame();
		if (world->test_mode_on != 0u)
		{
			world->link_failed = 0xFFu;
			return;
		}
		text_record = check_network_status_text;
		network_check_blink_text(text_record);
		board_status = device_read8(LINK_BOARD_FLAGS);
	} while ((int8_t)board_status >= 0);
	network_check_clear_status_line();
	io_write8(r12 + 0xE20u, io_read8(r12 + 2u));
	io_write8(r12 + 6u, 0xFFu);
	text = check_trans_end_text;
	print_text_layer(text);
	do
	{
		if (world->test_mode_on != 0u)
		{
			world->link_failed = 0xFFu;
			return;
		}
		if (io_read8(r12 + 0xCu) != 0u)
		{
			link_lost();
			return;
		}
	} while (io_read8(r12 + 8u) == 0u);
	network_check_clear_status_line();
	world->link_wait_frames = 0u;
	network_check_join();
}

/* Takes the link from the board: machine_count from its byte at 800000, player_count twice it, this
   machine's number from 800002, the board's flag 801002 set; with no machine on the link (and not in
   ISDN mode) network_check_stand_alone; else the two screens' car numbers from the cabinet ID
   (cabinet_id * 2 and + 1, into screen car_number and race car_number), then network_check_result with
   this machine's number. */
void network_check_join(void)
{
	uint8_t car_number = 0, count = 0;
	uint32_t machine = 0;

	count = io_read8(r12);
	game->machine_count = count;
	count = (uint8_t)(count * 2u);
	world->player_count = count;
	machine = io_read8(r12 + 2u);
	io_write8(r12 + 0x1002u, 1u);
	if (game->eeprom.settings.isdn_mode == 0u && count < 2u)
	{
		network_check_stand_alone();
		return;
	}
	car_number = (uint8_t)(game->eeprom.settings.cabinet_id * 2u);
	game->screen_1.car_number = car_number;
	game->races[0].car_number = car_number;
	car_number++;
	game->screen_2.car_number = car_number;
	game->races[1].car_number = car_number;
	network_check_result(machine);
}

/* The network check's ISDN mode: the link board off for a moment, 1 into its byte at 800014 (0 in
   network mode), its flag clear, the board on, network_check_wait_isdn, then network_check_join. */
void network_check_isdn(void)
{
	uint32_t delay = 0, left_caller = 0;

	device_write16(LINK_BOARD_ON, 0u);
	delay = BOARD_OFF_LOOPS;
	do
	{
		delay--;
	} while (delay != 0u);
	io_write8(r12 + 0x14u, 1u);
	device_write8(LINK_BOARD_FLAGS, 0u);
	device_write8(LINK_BOARD_ON, 1u);
	left_caller = 0u;
	left_caller = network_check_wait_isdn(left_caller);
	if (left_caller != 0u)
		return;
	network_check_join();
}

/* The link has failed (the board's error byte 80000C, seen by network_check, link_receive_records or
   link_send_records): link_failed 1, then network_check_stand_alone (which shows COMMUNICATION FAILED.
   for 128 frames). */
void link_lost(void)
{
	world->link_failed = 1u;
	network_check_stand_alone();
}

/* Sets the machine up alone: link_off, one machine and two players (machine_count, player_count), car
   numbers 0 and 1 for the two screens (screen and race car_number), then network_check_result as machine
   1. */
void network_check_stand_alone(void)
{
	uint32_t machine = 0;

	world->link_off = 1u;
	machine = 1u;
	world->player_count = 2u;
	game->machine_count = 1u;
	game->screen_1.car_number = 0u;
	game->races[0].car_number = 0u;
	game->screen_2.car_number = 1u;
	game->races[1].car_number = 1u;
	network_check_result(machine);
}

/* Sets up the machine's two players from its number R0 (1-4): both race records' machine, their players
   ((R0 - 1) * 2 and + 1, also screen player), the screens' race_copy (race_copy_offsets by player:
   20FC00 + 80 each) and race (20FB00, 20FB80); machine 1 also puts its settings (advertise_sound,
   steering_wheel_reaction, coins_per_credit, first_chute_multiplier, bonus_adder, coin_setting,
   free_play, game_difficulty, time_difficulty[0-5]) at 03-10 of its first record (the master_ fields;
   second_chute_multiplier is not sent) and its course records (the backup's, 701F32) at 30. Then NETWORK
   CHECK and the result for 128 frames: COMMUNICATION FAILED. (link_failed), THIS MACHINE IS ISDN MODE.,
   THIS MACHINE IS STAND-ALONE., or SLAVE / MASTER CONTROLLER (the board's 800004) with COMMUNICATION
   SUCCESS. and THIS MACHINE ID IS n (the board's 800002); the text cleared. */
void network_check_result(uint32_t machine)
{
	uint32_t frames_left = 0, second_player = 0;
	struct race *race = NULL;
	const struct text_layer_record *text = NULL;
	uint32_t saved_frames_left = 0;
	uint8_t isdn_machine_id = 0, board_master = 0, slave_machine_id = 0, master_machine_id = 0;

	game->races[0].machine = machine;
	game->races[1].machine = machine;
	machine = (uint8_t)(machine - 1u);
	machine = (uint8_t)(machine * 2u);
	game->races[0].player = machine;
	second_player = machine + 1u;
	game->races[1].player = second_player;
	game->screen_1.player = machine;
	game->screen_2.player = second_player;
	host_of(&game->screen_1)->race_copy = &game->race_copies[machine];
	host_of(&game->screen_2)->race_copy = &game->race_copies[second_player];
	race = &game->races[0];
	host_of(&game->screen_1)->race = &game->races[0];
	host_of(&game->screen_2)->race = &game->races[1];
	if (machine == 0u)
	{
		race->master_advertise_sound = game->eeprom.settings.advertise_sound;
		race->master_steering_wheel_reaction = game->eeprom.settings.steering_wheel_reaction;
		race->master_coins_per_credit = game->eeprom.settings.coins_per_credit;
		race->master_first_chute_multiplier = game->eeprom.settings.first_chute_multiplier;
		race->master_bonus_adder = game->eeprom.settings.bonus_adder;
		race->master_coin_setting = game->eeprom.settings.coin_setting;
		race->master_free_play = game->eeprom.settings.free_play;
		race->master_game_difficulty = game->eeprom.settings.game_difficulty;
		race->master_time_difficulty[0] = game->eeprom.settings.time_difficulty[0];
		race->master_time_difficulty[1] = game->eeprom.settings.time_difficulty[1];
		race->master_time_difficulty[2] = game->eeprom.settings.time_difficulty[2];
		race->master_time_difficulty[3] = game->eeprom.settings.time_difficulty[3];
		race->master_time_difficulty[4] = game->eeprom.settings.time_difficulty[4];
		race->master_time_difficulty[5] = game->eeprom.settings.time_difficulty[5];
		move_halfwords(address_of(&race->state), bookkeeping_course_records_ADDRESS, 0x1Eu);
	}
	clear_text_layer();
	text = network_check_text;
	print_text_layer(text);
	if (world->link_failed != 0u)
	{
		text = communication_failed_text;
		print_text_layer(text);
		frames_left = 0x80u;
		do
		{
			saved_frames_left = frames_left;
			wait_for_frame();
			frames_left = saved_frames_left - 1u;
		} while (frames_left != 0u);
		clear_text_layer();
		return;
	}
	if (game->eeprom.settings.isdn_mode != 0u)
	{
		text = isdn_machine_text;
		print_text_layer(text);
		text = communication_success_text;
		print_text_layer(text);
		text = machine_id_text;
		print_text_layer(text);
		isdn_machine_id = device_read8(LINK_MACHINE_NUMBER);
		video->text_layer[TEXT_CELL(27, 14)] = (isdn_machine_id + 0x30u) | 0x6000u;
		frames_left = 0x80u;
		do
		{
			saved_frames_left = frames_left;
			wait_for_frame();
			frames_left = saved_frames_left - 1u;
		} while (frames_left != 0u);
		clear_text_layer();
		return;
	}
	if (world->link_off != 0u)
	{
		text = stand_alone_machine_text;
		print_text_layer(text);
		frames_left = 0x80u;
		do
		{
			saved_frames_left = frames_left;
			wait_for_frame();
			frames_left = saved_frames_left - 1u;
		} while (frames_left != 0u);
		clear_text_layer();
		return;
	}
	board_master = device_read8(LINK_MASTER);
	if (board_master == 0u)
	{
		text = slave_machine_text;
		print_text_layer(text);
		text = communication_success_text;
		print_text_layer(text);
		text = machine_id_text;
		print_text_layer(text);
		slave_machine_id = device_read8(LINK_MACHINE_NUMBER);
		video->text_layer[TEXT_CELL(27, 14)] = (slave_machine_id + 0x30u) | 0x6000u;
		frames_left = 0x80u;
		do
		{
			saved_frames_left = frames_left;
			wait_for_frame();
			frames_left = saved_frames_left - 1u;
		} while (frames_left != 0u);
		clear_text_layer();
		return;
	}
	text = master_machine_text;
	print_text_layer(text);
	text = communication_success_text;
	print_text_layer(text);
	text = machine_id_text;
	print_text_layer(text);
	master_machine_id = device_read8(LINK_MACHINE_NUMBER);
	video->text_layer[TEXT_CELL(27, 14)] = (master_machine_id + 0x30u) | 0x6000u;
	frames_left = 0x80u;
	do
	{
		saved_frames_left = frames_left;
		wait_for_frame();
		frames_left = saved_frames_left - 1u;
	} while (frames_left != 0u);
	clear_text_layer();
}

/* Tests the link board's memory (network_check_memory_test over 7FF of its bytes); on a fault the
   screens off, CONNECTION ERROR and network_check_error. */
uint32_t network_check_board_memory(uint32_t left_caller)
{
	uint8_t outcome = 0;
	uint32_t board_memory = 0, count_then_faults = 0;
	const struct text_layer_record *error_texts = NULL;

	board_memory = 0x800000u;
	count_then_faults = 0x7FFu;
	count_then_faults = network_check_memory_test(count_then_faults, board_memory);
	outcome = 2u;
	if (count_then_faults != 0u)
		outcome = 3u;
	if (outcome == 3u)
	{
		device_write8(IO_1_CNT, 4u);
		device_write8(IO_2_CNT, 0x80u);
		error_texts = connection_error_texts;
		return network_check_error(error_texts);
	}
	return left_caller;
}

/* A memory test: eight passes (seed 01, 02, ... 80), each writing a pattern from the seed into R1 bytes
   (one a halfword) from R10, reading them back and gathering the bits that differ into R0's low byte (0:
   no fault); CHECK DUALPORT RAM flips on the status line after each pass
   (network_check_toggle_memory_text). */
uint8_t network_check_memory_test(uint32_t count, uint32_t memory)
{
	uint32_t carry = 0;
	uint8_t faults = 0, pattern = 0, rotation = 0, seed = 0;
	uint16_t address_bits = 0;
	uint32_t byte_count = 0, bytes_left = 0, cell = 0;
	uint8_t byte_read = 0;
	uint16_t written_low_15_bits = 0, written_low_12_bits = 0, written_low_9_bits = 0, written_low_6_bits = 0, read_low_15_bits = 0, read_low_12_bits = 0, read_low_9_bits = 0, read_low_6_bits = 0;

	byte_count = count;
	seed = 1u;
	faults = 0u;
	do
	{
		cell = memory;
		pattern = (uint8_t)seed;
		bytes_left = byte_count;
		do
		{
			io_write16(cell, pattern);
			cell += 2u;
			rotation = 6u;
			written_low_15_bits = cell * 2u;
			address_bits = written_low_15_bits;
			if (written_low_15_bits != 0u)
			{
				rotation--;
				written_low_12_bits = (uint32_t)address_bits << 3;
				address_bits = written_low_12_bits;
				if (written_low_12_bits != 0u)
				{
					rotation--;
					written_low_9_bits = (uint32_t)address_bits << 3;
					address_bits = written_low_9_bits;
					if (written_low_9_bits != 0u)
					{
						rotation--;
						written_low_6_bits = (uint32_t)address_bits << 3;
						address_bits = written_low_6_bits;
						if (written_low_6_bits != 0u)
						{
							rotation--;
							if ((uint16_t)((uint32_t)address_bits << 3) != 0u)
								rotation--;
						}
					}
				}
			}
			pattern = rotate_by(pattern, rotation, 8);
			bytes_left--;
		} while (bytes_left != 0u);
		cell = memory;
		pattern = (uint8_t)seed;
		bytes_left = byte_count;
		do
		{
			byte_read = io_read8(cell);
			cell++;
			if (byte_read != pattern)
				faults = faults ^ pattern ^ io_read8(cell - 1u);
			cell++;
			rotation = 6u;
			read_low_15_bits = cell * 2u;
			address_bits = read_low_15_bits;
			if (read_low_15_bits != 0u)
			{
				rotation--;
				read_low_12_bits = (uint32_t)address_bits << 3;
				address_bits = read_low_12_bits;
				if (read_low_12_bits != 0u)
				{
					rotation--;
					read_low_9_bits = (uint32_t)address_bits << 3;
					address_bits = read_low_9_bits;
					if (read_low_9_bits != 0u)
					{
						rotation--;
						read_low_6_bits = (uint32_t)address_bits << 3;
						address_bits = read_low_6_bits;
						if (read_low_6_bits != 0u)
						{
							rotation--;
							if ((uint16_t)((uint32_t)address_bits << 3) != 0u)
								rotation--;
						}
					}
				}
			}
			pattern = rotate_by(pattern, rotation, 8);
			bytes_left--;
		} while (bytes_left != 0u);
		network_check_toggle_memory_text();
		carry = v60_rot_cy(seed, 1u, 8);
		seed = (uint8_t)(((uint32_t)seed << 1) | (seed >> 7));
	} while (carry == 0u);
	return faults;
}

/* Waits for the link board's flag (801002 bit 7), WAIT blinking, for up to E10 frames (two minutes,
   link_wait_frames): then the screens off, COMMUNICATION TIME OUT and network_check_error; the test
   button gives the check up (link_failed FF); the status line cleared after. */
uint32_t network_check_wait_board(uint32_t left_caller)
{
	uint32_t left_caller_2 = 0;
	const struct text_layer_record *error_texts = NULL, *text_record = NULL;
	uint16_t frames_left = 0;
	uint32_t board_flags = 0;

	world->link_wait_frames = 0xE10u;
	do
	{
		wait_for_frame();
		if (world->test_mode_on != 0u)
		{
			world->link_failed = 0xFFu;
			left_caller_2 = 1u;
			return left_caller_2;
		}
		text_record = wait_text;
		network_check_blink_text(text_record);
		frames_left = world->link_wait_frames;
		world->link_wait_frames = frames_left - 1u;
		if (frames_left == 1u)
		{
			device_write8(IO_1_CNT, 4u);
			device_write8(IO_2_CNT, 0x80u);
			error_texts = communication_time_out_texts;
			return network_check_error(error_texts);
		}
		board_flags = device_read32(LINK_BOARD_FLAGS);
	} while ((board_flags & 0x80u) == 0u);
	network_check_clear_status_line();
	return left_caller;
}

/* ISDN mode: waits, WAIT blinking, until the link board's byte 800000 (its machine count) is set, then
   60 frames more (link_wait_frames); the test button gives the check up (link_failed FF); the status
   line cleared after. */
uint32_t network_check_wait_isdn(uint32_t left_caller)
{
	uint32_t left_caller_2 = 0;
	const struct text_layer_record *text_record = NULL;
	uint8_t board_machines = 0;
	uint16_t frames_left = 0;

	do
	{
		wait_for_frame();
		if (world->test_mode_on != 0u)
		{
			world->link_failed = 0xFFu;
			left_caller_2 = 1u;
			return left_caller_2;
		}
		text_record = wait_text;
		network_check_blink_text(text_record);
		board_machines = device_read8(LINK_MACHINE_COUNT);
	} while (board_machines == 0u);
	world->link_wait_frames = 0x3Cu;
	do
	{
		wait_for_frame();
		if (world->test_mode_on != 0u)
		{
			world->link_failed = 0xFFu;
			left_caller_2 = 1u;
			return left_caller_2;
		}
		text_record = wait_text;
		network_check_blink_text(text_record);
		frames_left = world->link_wait_frames;
		world->link_wait_frames = frames_left - 1u;
	} while (frames_left != 1u);
	network_check_clear_status_line();
	return left_caller;
}

/* Unused: a busy wait: counts 3000 down to 0 and returns. It sits between network_check_wait_isdn and
   network_check_greeting. */
void network_check_delay(void)
{
	uint32_t delay = 0;

	delay = 0x3000u;
	do
	{
		delay--;
	} while (delay != 0u);
}

/* Checks the greetings on the link board: V70 (this program's, at 800000) and Z80 (the board's answer,
   at 800010); otherwise the screens off, CONNECTION ERROR and network_check_error. */
uint32_t network_check_greeting(uint32_t left_caller)
{
	uint32_t answer_letters = 0, board_answer = 0;
	const struct text_layer_record *error_texts = NULL;

	board_answer = 0x10u + r12;
	answer_letters = ((((uint32_t)(uint8_t)io_read16(board_answer) << 8) | (uint8_t)io_read16(board_answer + 2u)) << 8) | (uint8_t)io_read16(board_answer + 4u);
	if ((((((uint32_t)(uint8_t)io_read16(r12) << 8) | (uint8_t)io_read16(r12 + 2u)) << 8) | (uint8_t)io_read16(r12 + 4u)) != 0x563730u || answer_letters != 0x5A3830u)
	{
		device_write8(IO_1_CNT, 4u);
		device_write8(IO_2_CNT, 0x80u);
		error_texts = connection_error_texts;
		return network_check_error(error_texts);
	}
	return left_caller;
}

/* The link board's self-test (its byte 80000C), the second time: clear, IC17, IC23, IC11, IC10 and IC9
   GOOD (network_check_show_ics); else the screens off, COMMUNICATION BOARD ERROR and
   network_check_four_ics, which, the byte still set, shows four of the ICs and halts there (the five
   after it only show if the byte clears meanwhile), then network_check_halt. */
uint32_t network_check_five_ics(uint32_t left_caller)
{
	uint8_t self_test = 0;
	uint32_t ic_count = 0, left_caller_2 = 0;
	const struct text_layer_record *error_texts = NULL;

	self_test = io_read8(r12 + 0xCu);
	if (self_test == 0u)
	{
		ic_count = 5u;
		network_check_show_ics(ic_count, self_test);
		return left_caller;
	}
	device_write8(IO_1_CNT, 4u);
	device_write8(IO_2_CNT, 0x80u);
	clear_text_layer();
	error_texts = communication_board_error_texts;
	print_text_layer_list(error_texts);
	left_caller_2 = 0u;
	left_caller_2 = network_check_four_ics(left_caller_2);
	if (left_caller_2 != 0u)
		return left_caller_2;
	ic_count = 5u;
	self_test = io_read8(r12 + 0xCu);
	network_check_show_ics(ic_count, self_test);
	device_write8(IO_1_CNT, 6u);
	device_write8(IO_2_CNT, 0x86u);
	return network_check_halt();
}

/* The link board's self-test (its byte 80000C), the first time: clear, IC17, IC23, IC11 and IC10 GOOD
   (network_check_show_ics); else the screens off, COMMUNICATION BOARD ERROR with each of the four GOOD
   or BAD, the screens on, and network_check_halt. */
uint32_t network_check_four_ics(uint32_t left_caller)
{
	uint8_t self_test = 0;
	uint32_t ic_count = 0;
	const struct text_layer_record *error_texts = NULL;

	self_test = io_read8(r12 + 0xCu);
	if (self_test == 0u)
	{
		ic_count = 4u;
		network_check_show_ics(ic_count, self_test);
		return left_caller;
	}
	device_write8(IO_1_CNT, 4u);
	device_write8(IO_2_CNT, 0x80u);
	clear_text_layer();
	error_texts = communication_board_error_texts;
	print_text_layer_list(error_texts);
	self_test = io_read8(r12 + 0xCu);
	ic_count = 4u;
	network_check_show_ics(ic_count, self_test);
	device_write8(IO_1_CNT, 6u);
	device_write8(IO_2_CNT, 0x86u);
	return network_check_halt();
}

/* Shows R0 of the link board's ICs (IC17, IC23, IC11, IC10, IC9), each GOOD or BAD by its bit in R2
   (link_board_ic_texts). */
void network_check_show_ics(uint32_t ic_count, uint8_t self_test)
{
	uint32_t ic = 0, text_index = 0;
	const struct text_layer_record *text = NULL;

	ic = 0u;
	do
	{
		text_index = (uint8_t)(ic * 2u);
		if ((self_test & shl32(1u, (int)(ic))) != 0u)
			text_index = (uint8_t)(text_index + 1u);
		text = link_board_ic_texts[text_index];
		print_text_layer(text);
		ic = (uint8_t)(ic + 1u);
		ic_count--;
	} while (ic_count != 0u);
}

/* Blinks a text record (at current_object: its cell, attribute and characters) by flipping it into the
   text layer every 16th call (network_check_blink_counter): WAIT, CHECK NETWORK STATUS, NETWORK ERROR. */
void network_check_blink_text(const struct text_layer_record *text_record)
{
	uint16_t character = 0;
	const uint8_t *characters = NULL;
	uint16_t *cell = NULL;

	world->network_check_blink_counter++;
	if ((world->network_check_blink_counter & 0xFu) != 0u)
		return;
	cell = ARRAY_LINK(video->text_layer, 0xF000u | text_record->cell);
	character = (uint16_t)((uint32_t)text_record->attribute << 8);
	characters = text_record->characters;
	for (;;)
	{
		character = (uint16_t)((character & ~0xFFu) | characters[0]);
		characters++;
		if ((uint8_t)character == 0u)
			break;
		cell[0] ^= character;
		cell++;
	}
}

/* Clears row 24 of the text layer, where the network check's waits blink their texts. */
void network_check_clear_status_line(void)
{
	uint32_t cells_left = 0;
	uint16_t *cell = NULL;

	cell = &video->text_layer[TEXT_CELL(0, 24)];
	cells_left = 0x28u;
	do
	{
		cell[0] = 0u;
		cells_left--;
		cell++;
	} while (cells_left != 0u);
}

/* Flips CHECK DUALPORT RAM on or off on the status line (row 24), once each pass of
   network_check_memory_test. */
void network_check_toggle_memory_text(void)
{
	uint16_t character = 0;
	const uint8_t *memory_text = NULL;
	uint16_t *next_cell = NULL;
	uint16_t *cell = NULL;

	character = 0x6000u;
	next_cell = &video->text_layer[TEXT_CELL(8, 24)];
	memory_text = check_dualport_ram_characters;
	do
	{
		character = (uint16_t)((character & ~0xFFu) | memory_text[0]);
		cell = next_cell;
		next_cell = next_cell + 1;
		cell[0] ^= character;
		memory_text++;
	} while (memory_text[0] != 0u);
}

/* Shows the error R19 (a text list: CONNECTION ERROR, COMMUNICATION TIME OUT...) on a cleared text layer
   with the screens on, then halts like network_check_halt. */
uint32_t network_check_error(const struct text_layer_record *error_texts)
{
	uint32_t left_caller = 0;
	const struct text_layer_record *text_record = NULL;

	clear_text_layer();
	print_text_layer_list(error_texts);
	device_write8(IO_1_CNT, 6u);
	device_write8(IO_2_CNT, 0x86u);
	for (;;)
	{
		wait_for_frame();
		if (world->test_mode_on != 0u)
			break;
		text_record = network_error_text;
		network_check_blink_text(text_record);
	}
	world->link_failed = 0xFFu;
	left_caller = 1u;
	return left_caller;
}

/* Blinks NETWORK ERROR until the test button (test_mode_on) is pressed; then link_failed FF and the
   network check is given up (it returns past its caller). */
uint32_t network_check_halt(void)
{
	uint32_t left_caller = 0;
	const struct text_layer_record *text_record = NULL;

	for (;;)
	{
		wait_for_frame();
		if (world->test_mode_on != 0u)
			break;
		text_record = network_error_text;
		network_check_blink_text(text_record);
	}
	world->link_failed = 0xFFu;
	left_caller = 1u;
	return left_caller;
}

/* After the network check (unless the test button is down): sends and receives the race records
   (link_send_records, 5 frames, link_receive_records; in ISDN mode once the board's 8006E1 is set,
   link_isdn_receive_records), keeps each player's car number (race car_number into car_numbers), takes
   the first player's (the master's) course records into the backup (701F32 with its checksum, 011418,
   and the copy at 701FAE) and into course_records (001D84), and adopts its settings (record +03-10 into
   advertise_sound, steering_wheel_reaction, coins_per_credit, first_chute_multiplier, bonus_adder,
   coin_setting, free_play, game_difficulty, time_difficulty[0-5]; second_chute_multiplier is not taken;
   011018 and 01139E when any of the coin settings changes, all saved by 00036B when any changes). */
void link_take_master_settings(void)
{
	uint16_t record_size = 0;
	uint32_t coins_changed = 0, players_left = 0;
	uint8_t *car_number_slot = NULL;
	struct race *race = NULL, *record_car_number = NULL;
	uint8_t isdn_records_ready = 0;

	if (world->test_mode_on != 0u)
		return;
	link_send_records();
	wait_for_frame();
	wait_for_frame();
	wait_for_frame();
	wait_for_frame();
	wait_for_frame();
	for (;;)
	{
		wait_for_frame();
		if (game->eeprom.settings.isdn_mode == 0u)
			break;
		isdn_records_ready = device_read8(LINK_ISDN_RECORDS_READY);
		if (isdn_records_ready != 0u)
		{
			link_isdn_receive_records();
			break;
		}
	}
	link_receive_records();
	record_car_number = &game->race_copies[0];
	car_number_slot = &world->car_numbers[0];
	players_left = world->player_count;
	record_size = 0x80u;
	do
	{
		car_number_slot[0] = record_car_number->car_number;
		record_car_number = pointer_to(LINKED(address_of(&record_car_number->car_number), (uint16_t)(address_of(&record_car_number->car_number) + record_size)) - 2u);
		car_number_slot++;
		players_left--;
	} while (players_left != 0u);
	move_halfwords(bookkeeping_course_records_ADDRESS, address_of(&game->race_copies[0].state), 0x1Eu);
	bookkeeping_update_checksum((uint16_t)players_left);
	move_halfwords(SOUND_RAM + 0x1FAEu, address_of(&game->race_copies[0].state), 0x1Eu);
	r12 = load_course_records();
	race = &game->race_copies[0];
	coins_changed = 0u;
	if (game->eeprom.settings.coin_setting != game->race_copies[0].master_coin_setting || game->eeprom.settings.coins_per_credit != race->master_coins_per_credit || game->eeprom.settings.first_chute_multiplier != race->master_first_chute_multiplier || game->eeprom.settings.bonus_adder != race->master_bonus_adder || game->eeprom.settings.free_play != race->master_free_play)
	{
		coins_changed = 0xFFFFFFFFu;
		game->eeprom.settings.coin_setting = race->master_coin_setting;
		game->eeprom.settings.coins_per_credit = race->master_coins_per_credit;
		game->eeprom.settings.first_chute_multiplier = race->master_first_chute_multiplier;
		game->eeprom.settings.bonus_adder = race->master_bonus_adder;
		game->eeprom.settings.free_play = race->master_free_play;
		init_coins();
		r12 = bookkeeping_clear_credits();
	}
	if (game->eeprom.settings.advertise_sound == race->master_advertise_sound && game->eeprom.settings.steering_wheel_reaction == race->master_steering_wheel_reaction && game->eeprom.settings.game_difficulty == race->master_game_difficulty && ((uint8_t)game->eeprom.settings.time_difficulty[0] | ((uint32_t)(uint8_t)game->eeprom.settings.time_difficulty[1] << 8u)) == ((uint8_t)race->master_time_difficulty[0] | ((uint32_t)(uint8_t)race->master_time_difficulty[1] << 8u)) && ((uint8_t)game->eeprom.settings.time_difficulty[2] | ((uint32_t)(uint8_t)game->eeprom.settings.time_difficulty[3] << 8u) | ((uint32_t)(uint8_t)game->eeprom.settings.time_difficulty[4] << 16u) | ((uint32_t)(uint8_t)game->eeprom.settings.time_difficulty[5] << 24u)) == ((uint8_t)race->master_time_difficulty[2] | ((uint32_t)(uint8_t)race->master_time_difficulty[3] << 8u) | ((uint32_t)(uint8_t)race->master_time_difficulty[4] << 16u) | ((uint32_t)(uint8_t)race->master_time_difficulty[5] << 24u)) && coins_changed == 0u)
		return;
	game->eeprom.settings.advertise_sound = race->master_advertise_sound;
	game->eeprom.settings.steering_wheel_reaction = race->master_steering_wheel_reaction;
	game->eeprom.settings.game_difficulty = race->master_game_difficulty;
	game->eeprom.settings.time_difficulty[0] = race->master_time_difficulty[0];
	game->eeprom.settings.time_difficulty[1] = race->master_time_difficulty[1];
	game->eeprom.settings.time_difficulty[2] = race->master_time_difficulty[2];
	game->eeprom.settings.time_difficulty[3] = race->master_time_difficulty[3];
	game->eeprom.settings.time_difficulty[4] = race->master_time_difficulty[4];
	game->eeprom.settings.time_difficulty[5] = race->master_time_difficulty[5];
	save_settings();
}

/* The entries to a race, each frame. Player 0's screen keeps them in its record: once every entry is
   taken (it means to wait for each record's entry_serial_seen, but compares player 0's own each time), a
   player's entry_request not yet accepted (accepted_players) is accepted: entrant = that player,
   entry_serial + 1, and the first one starts entry_frames at 600 (entry_frames_by_machines), cut to 40
   once every player is in; entry_frames counting down to 0 closes the entries (entrant FF, entry_serial
   + 1, accepted_players cleared, 1 to the link board's 80000A). Every screen: when some player's race is
   over (race game_over) an idle screen (game steps 1-5) goes to step 5 (cleared_on_race_over cleared),
   and while player 0's entry_frames runs to step 7 (entry_invitation_step); each new entry_serial of
   player 0's record (entry_serial_seen) adds its entrant to the screen's entrants (entrant_count), or
   the close clears them (and entry_accepted); the screen's own player accepted: its entry_request
   cleared, entry_accepted, the first entrant into host_player and is_host when that is itself; the host
   keeps racer_count and race_order in its record from the entrants. */
uint32_t race_entries_update(uint32_t entry_place)
{
	uint32_t zero = 0;
	uint8_t entrant = 0, entrants = 0, entry_serial = 0;
	uint16_t next_entry_frames = 0, record_size = 0;
	uint32_t entrant_count = 0, entry_frames = 0, machines = 0, player = 0, players_left = 0;
	struct race *other_race = NULL, *race = NULL, *race_2 = NULL, *request = NULL;
	struct screen *entrant_list = NULL;
	uint8_t game_over = 0;
	uint16_t old_entry_frames = 0;
	uint32_t entrants_2 = 0;

	race = host_of(screen)->race;
	race_2 = &game->race_copies[0];
	if (screen->player == 0u)
	{
		players_left = world->player_count;
		record_size = 0x80u;
		entry_serial = race->entry_serial;
		other_race = race_2;
		entry_place = address_of(&screen->accepted_players[0]);
		entry_frames = race->entry_frames;
		do
		{
			players_left--;
		} while ((players_left != 0u) & (other_race->entry_serial_seen == entry_serial));
		if (other_race->entry_serial_seen == entry_serial)
		{
			if (entry_frames == 0u)
			{
				machines = 0u;
				if (game->eeprom.settings.stand_alone == 0u)
					machines = game->machine_count;
				next_entry_frames = entry_frames_by_machines[machines];
				request = race_2;
				players_left = world->player_count;
				player = 0u;
				for (;;)
				{
					if (SCREEN(entry_place - 0x300u)->accepted_players[(int32_t)player] != 0u || request->entry_request == 0u)
					{
						player = (uint8_t)(player + 1u);
						request = pointer_to(LINKED(address_of(&request->entry_request), (uint16_t)(address_of(&request->entry_request) + record_size)) - 0x19u);
						players_left--;
						if (players_left == 0u)
							break;
						continue;
					}
					SCREEN(entry_place - 0x300u)->accepted_players[(int32_t)player] = 0xFFu;
					race->entrant = player;
					race->entry_serial++;
					entry_frames = next_entry_frames;
					if ((uint8_t)(screen->entrant_count + 1u) != world->player_count || entry_frames <= 0x28u)
						break;
					entry_frames = 0x28u;
					break;
				}
			}
			else
			{
				old_entry_frames = entry_frames;
				entry_frames = (uint16_t)(old_entry_frames - 1u);
				next_entry_frames = (uint16_t)entry_frames;
				if (old_entry_frames != 1u)
				{
					request = race_2;
					players_left = world->player_count;
					player = 0u;
					for (;;)
					{
						if (SCREEN(entry_place - 0x300u)->accepted_players[(int32_t)player] != 0u || request->entry_request == 0u)
						{
							player = (uint8_t)(player + 1u);
							request = pointer_to(LINKED(address_of(&request->entry_request), (uint16_t)(address_of(&request->entry_request) + record_size)) - 0x19u);
							players_left--;
							if (players_left == 0u)
								break;
							continue;
						}
						SCREEN(entry_place - 0x300u)->accepted_players[(int32_t)player] = 0xFFu;
						race->entrant = player;
						race->entry_serial++;
						entry_frames = next_entry_frames;
						if ((uint8_t)(screen->entrant_count + 1u) != world->player_count || entry_frames <= 0x28u)
							break;
						entry_frames = 0x28u;
						break;
					}
				}
				else
				{
					race->entry_serial++;
					race->entrant = 0xFFu;
					SCREEN(entry_place - 0x300u)->accepted_players[0] = 0u;
					SCREEN(entry_place - 0x300u)->accepted_players[1] = 0u;
					SCREEN(entry_place - 0x300u)->accepted_players[2] = 0u;
					SCREEN(entry_place - 0x300u)->accepted_players[3] = 0u;
					entry_place += 4u;
					SCREEN(entry_place - 0x304u)->accepted_players[4] = 0u;
					SCREEN(entry_place - 0x304u)->accepted_players[5] = 0u;
					SCREEN(entry_place - 0x304u)->accepted_players[6] = 0u;
					SCREEN(entry_place - 0x304u)->accepted_players[7] = 0u;
					device_write8(LINK_ENTRIES_CLOSED, 1u);
					entry_place += 4u;
				}
			}
		}
		race->entry_frames = entry_frames;
	}
	players_left = world->player_count;
	other_race = race_2;
	do
	{
		game_over = other_race->game_over;
		zero = game_over == 0u;
		other_race++;
		players_left--;
	} while ((players_left != 0u) & (game_over == 0u));
	if (zero)
	{
		if (race_2->entry_frames != 0u && screen->game_mode != 0u && screen->game_mode <= 5u)
		{
			screen->game_mode = 7u;
			screen->mode_step = 0u;
			screen->game_step = 0u;
			screen->game_mode_spare = 0u;
		}
	}
	else if (screen->game_mode != 0u && screen->game_mode <= 5u)
	{
		screen->game_mode = 5u;
		screen->mode_step = 0u;
		screen->game_step = 0u;
		screen->game_mode_spare = 0u;
		world->cleared_on_race_over = 0u;
		if (race_2->entry_frames != 0u && screen->game_mode != 0u && screen->game_mode <= 5u)
		{
			screen->game_mode = 7u;
			screen->mode_step = 0u;
			screen->game_step = 0u;
			screen->game_mode_spare = 0u;
		}
	}
	if (race_2->entry_serial == race->entry_serial_seen)
		return entry_place;
	race->entry_serial_seen = race_2->entry_serial;
	entrant = race_2->entrant;
	if ((int8_t)entrant < 0)
	{
		screen->entrant_count = 0u;
		screen->entry_accepted = 0u;
		return entry_place;
	}
	entrant_list = screen;
	entrant_count = entrant_list->entrant_count;
	entrant_count = (uint8_t)(entrant_count + 1u);
	entrant_list->entrant_count = entrant_count;
	entrant_list->entrants[(int32_t)(entrant_count - 1u)] = entrant;
	if (screen->player == entrant)
	{
		race->entry_request = 0u;
		screen->entry_accepted = 0xFFu;
		entrants = entrant_list->entrants[0];
		screen->host_player = entrants;
		if (screen->player == entrants)
			screen->is_host = 0xFFu;
	}
	if (screen->entry_accepted != 0u && screen->is_host != 0u)
	{
		entry_place = address_of(&race->racer_count);
		RACE(entry_place - 0x1Fu)->racer_count = entrant_list->entrant_count;
		entry_place++;
		entrants_2 = (entrant_list->entrants[4] | ((uint32_t)entrant_list->entrants[5] << 8u) | ((uint32_t)entrant_list->entrants[6] << 16u) | ((uint32_t)entrant_list->entrants[7] << 24u));
		RACE(entry_place - 0x20u)->race_order[0] = entrant_list->entrants[0];
		RACE(entry_place - 0x20u)->race_order[1] = entrant_list->entrants[1];
		RACE(entry_place - 0x20u)->race_order[2] = entrant_list->entrants[2];
		RACE(entry_place - 0x20u)->race_order[3] = entrant_list->entrants[3];
		RACE(entry_place - 0x20u)->race_order[4] = (uint8_t)entrants_2;
		RACE(entry_place - 0x20u)->race_order[5] = (uint8_t)(entrants_2 >> 8u);
		RACE(entry_place - 0x20u)->race_order[6] = (uint8_t)(entrants_2 >> 16u);
		RACE(entry_place - 0x20u)->race_order[7] = (uint8_t)(entrants_2 >> 24u);
		entry_place += 8u;
	}
	return entry_place;
}

/* The race's progress, each frame of a race (screen in_game). The host (is_host) runs it in its record:
   once every racer has taken the last pass (pass_seen = pass_count), a racer whose stage_count changed
   (against counted_stages) has passed a checkpoint (stage_count - 1): pass_player, pass_checkpoint,
   pass_order (counted_passes), pass_branch (the side of the road it was on: race road_x bit 15),
   pass_time (race_time in hundredths plus the order), pass_count + 1; the first to pass a checkpoint
   before the goal adds the time of the stage its branch leads to (stage_start_times by
   fork_next_stages[stage * 2 + branch]) plus the setting for that checkpoint (master_time_difficulty) to
   time_left. Once the race has started (race_started) race_time + 34 and time_left - 1 a frame, and one
   pass of sorting race_order: the finished (race finished) first by finish_time, then by distance (race
   segment_fraction-43). Every screen from the host's record (host_record): the leader's segment and
   stage (leader_window_segment, leader_stage), each player's place (places, its own in place); each new
   pass: pass_seen (screen and race), checkpoints_passed, checkpoint_passes, the order and the time by
   player and by order (checkpoint_orders, checkpoint_order, checkpoint_times_by_player,
   checkpoint_times); the first car past a fork decides the route: forks_decided + 1, its branch in
   route_branches and the stage it leads to in route_stages. */
void race_progress_update(uint32_t *p_host_record, uint32_t *p_racer_copy)
{
	uint32_t racer_copy = *p_racer_copy;
	uint8_t branch = 0, host_pass_count = 0, pass_branch = 0, pass_count = 0, place = 0, player = 0;
	uint16_t order = 0, pass_time = 0;
	uint32_t ahead_player = 0, checkpoint = 0, checkpoint_offset = 0, comparisons_left = 0, fork_index = 0, host_racer_count = 0, next_player = 0, order_place = 0, pass_checkpoint = 0, pass_order = 0, pass_player = 0, racer = 0, racer_count = 0, racers_left = 0, sort_place = 0;
	struct race *ahead_race = NULL, *checked_race = NULL, *host_order = NULL, *passing_race = NULL, *race = NULL, *race_2 = NULL, *race_3 = NULL;
	uint8_t *order_entry = NULL;
	struct screen *counted_stages = NULL;
	uint8_t racer_total = 0;
	uint32_t swapped_player = 0;

	race = host_of(screen)->race;
	race_2 = host_of(screen)->host_record;
	if (screen->in_game != 0u)
	{
		if (screen->is_host != 0u)
		{
			host_order = race_2;
			host_racer_count = host_order->racer_count;
			host_pass_count = race->state.pass_count;
			order_entry = &host_order->race_order[0];
			racers_left = host_racer_count;
			do
			{
				checked_race = &game->race_copies[order_entry[0]];
				racers_left--;
				order_entry++;
			} while ((racers_left != 0u) & (checked_race->state.pass_seen == host_pass_count));
			if (checked_race->state.pass_seen == host_pass_count)
			{
				order_entry = &host_order->race_order[0];
				counted_stages = screen;
				racers_left = host_racer_count;
				do
				{
					racer = order_entry[0];
					passing_race = &game->race_copies[racer];
					racers_left--;
					order_entry++;
				} while ((racers_left != 0u) & (counted_stages->progress.counted_stages[(int32_t)racer] == passing_race->state.stage_count));
				if (counted_stages->progress.counted_stages[(int32_t)racer] != passing_race->state.stage_count)
				{
					checkpoint = passing_race->state.stage_count;
					counted_stages->progress.counted_stages[(int32_t)racer] = checkpoint;
					race->state.pass_player = racer;
					checkpoint = (uint8_t)(checkpoint - 1u);
					race->state.pass_checkpoint = checkpoint;
					order = screen->progress.counted_passes[(int32_t)checkpoint];
					screen->progress.counted_passes[(int32_t)checkpoint]++;
					race->state.pass_order = (uint8_t)order;
					branch = (uint8_t)((uint16_t)passing_race->state.road_x >> 15);
					race->state.pass_branch = branch;
					race->state.pass_time = race->state.race_time / 0xAu + order;
					race->state.pass_count++;
					if (order == 0u && checkpoint != 5u)
					{
						fork_index = passing_race->state.stage;
						fork_index = (uint8_t)(fork_index * 2u);
						fork_index = (uint8_t)(fork_index + branch);
						race->state.time_left += (int8_t)(stage_start_times[fork_next_stages[fork_index]] + game->race_copies[0].master_time_difficulty[(int32_t)checkpoint]) * 0x1Eu;
					}
				}
			}
			if (screen->race_started != 0u)
			{
				race->state.race_time += 0x22u;
				if (race->state.time_left != 0u)
					race->state.time_left--;
			}
			sort_place = address_of(&race->racer_count);
			racer_count = RACE(sort_place - 0x1Fu)->racer_count;
			racer_total = racer_count;
			comparisons_left = (uint8_t)(racer_total - 1u);
			sort_place++;
			if ((int8_t)racer_total > 1)
			{
				ahead_player = RACE(sort_place - 0x20u)->race_order[0];
				ahead_race = &game->race_copies[ahead_player];
				sort_place++;
				if (screen->race_started != 0u)
				{
					do
					{
						next_player = RACE_ORDER_PLAYERS(sort_place)[0];
						race_3 = &game->race_copies[next_player];
						sort_place++;
						if (ahead_race->state.finished != 0u)
						{
							if (race_3->state.finished == 0u || ahead_race->finish_time <= race_3->finish_time)
							{
								swapped_player = next_player;
								next_player = ahead_player;
								ahead_player = swapped_player;
								ahead_race = race_3;
							}
						}
						else if ((race_3->state.segment_fraction | ((uint32_t)race_3->state.segment << 16u)) <= (ahead_race->state.segment_fraction | ((uint32_t)ahead_race->state.segment << 16u)))
						{
							swapped_player = next_player;
							next_player = ahead_player;
							ahead_player = swapped_player;
							ahead_race = race_3;
						}
						RACE_ORDER_PLAYERS(sort_place)[-2] = next_player;
						comparisons_left--;
					} while (comparisons_left != 0u);
					RACE_ORDER_PLAYERS(sort_place)[-1] = ahead_player;
				}
			}
		}
		order_place = address_of(&race_2->racer_count);
		racers_left = RACE(order_place - 0x1Fu)->racer_count;
		place = 0u;
		order_place++;
		racer = RACE(order_place - 0x20u)->race_order[0];
		player = screen->player;
		racer_copy = address_of(&game->race_copies[racer]);
		screen->progress.leader_window_segment = RACE(racer_copy)->state.window_segment;
		screen->progress.leader_stage = RACE(racer_copy)->state.stage;
		order_place++;
		do
		{
			screen->places[(int32_t)racer] = place;
			if (racer == player)
				screen->place = place;
			racer = RACE_ORDER_PLAYERS(order_place)[0];
			place++;
			racers_left--;
			order_place++;
		} while (racers_left != 0u);
		if (screen->progress.pass_seen != race_2->state.pass_count)
		{
			pass_count = race_2->state.pass_count;
			screen->progress.pass_seen = pass_count;
			race->state.pass_seen = pass_count;
			pass_player = race_2->state.pass_player;
			pass_checkpoint = race_2->state.pass_checkpoint;
			pass_order = race_2->state.pass_order;
			pass_branch = race_2->state.pass_branch;
			pass_time = race_2->state.pass_time;
			checkpoint_offset = pass_checkpoint * 2u;
			screen->progress.checkpoints_passed[(int32_t)pass_player]++;
			screen->progress.checkpoint_passes[(int32_t)pass_checkpoint]++;
			screen->progress.checkpoint_orders[(int32_t)(checkpoint_offset * 4u + pass_player)] = pass_order;
			screen->progress.checkpoint_order[(int32_t)(checkpoint_offset * 4u + pass_order)] = pass_player;
			checkpoint_offset = checkpoint_offset * 2u;
			screen->progress.checkpoint_times_by_player[(int32_t)(checkpoint_offset * 2u + pass_player)] = pass_time;
			screen->progress.checkpoint_times[(int32_t)(checkpoint_offset * 2u + pass_order)] = pass_time;
			if (pass_order == 0u && pass_checkpoint != 5u)
			{
				screen->progress.forks_decided++;
				screen->progress.route_branches[(int32_t)pass_checkpoint] = pass_branch;
				fork_index = game->race_copies[pass_player].state.stage;
				fork_index = (uint8_t)(fork_index * 2u);
				screen->progress.route_stages[(int32_t)pass_checkpoint] = fork_next_stages[(uint8_t)(fork_index + pass_branch)];
			}
		}
	}
	*p_host_record = address_of(race_2);
	*p_racer_copy = racer_copy;
}

/* Game step 7, an idle seat while another one's game takes entries (race_entries_update sends it here),
   by screen game_mode's byte 2: 0 screen fade_kind = 0 and flags bit 0; 1 once that bit has cleared: the
   seat's sound channel (012004), the screen's objects (011C60), layers (01070C), sprite count (010889)
   and text layer (01076A) set afresh, its race record's race part cleared (race_record_clear), not the
   demo (demo_flags bit 8), the wheel motor off (wheel_motor), both of the seat's lamps blinking (bytes
   C0-C3 and C8-CB of its entry at checkpoint_lamp); 2 starts entry_invitation_object_handlers
   (entry_countdown_start, credit_display_update, coin_prompt_update): the invitation to join with the
   entry time left; 3 the seat's screen on (its I/O chip's CNT, 6 or 86), fade_kind = 1, flags bit 0; 4
   once player 0's entry_frames is over: the sound channel again (012004), step 2, the lamps off, the LCD
   cleared (clear_lcd). */
void entry_invitation_step(void)
{
	uint32_t index = 0;
	const uint32_t *object_list = NULL;
	struct screen_lamps *lamp = NULL;

	switch (screen->game_step)
	{
	case 0:
		screen->fade_kind = 0u;
		screen->flags |= 1u;
		screen->game_step++;
		return;
	case 1:
		break;
	case 2:
		screen->game_step++;
		object_list = entry_invitation_objects;
		start_object_list(object_list);
		return;
	case 3:
		if (screen->index != 0u)
			device_write8(IO_2_CNT, 0x86u);
		else
			device_write8(IO_1_CNT, 6u);
		screen->fade_kind = 1u;
		screen->flags |= 1u;
		screen->game_step++;
		return;
	case 4:
		if (game->race_copies[0].entry_frames != 0u)
			return;
		reset_screen_sound();
		screen->game_mode = 2u;
		screen->mode_step = 0u;
		screen->game_step = 0u;
		screen->game_mode_spare = 0u;
		lamp = pointer_to(GAME_VARIABLES + screen->index * 4u);
		lamp->checkpoint = 0u;
		lamp->checkpoint_blinks = 0u;
		lamp->checkpoint_period = 0u;
		lamp->checkpoint_timer = 0u;
		lamp->leader = 0u;
		lamp->leader_blinks = 0u;
		lamp->leader_period = 0u;
		lamp->leader_timer = 0u;
		clear_lcd();
		return;
	}
	if ((screen->flags & 1u) == 0u)
	{
		screen->game_step++;
		reset_screen_sound();
		clear_objects();
		reset_tile_layers();
		clear_sprite_group_count();
		clear_text_layer();
		race_record_clear();
		screen->demo_flags &= ~0x100u;
		index = screen->index;
		world->wheel_motor[index] = 0u;
		lamp = pointer_to(GAME_VARIABLES + index * 4u);
		lamp->checkpoint = 2u;
		lamp->leader = 8u;
		lamp->checkpoint_blinks = 0xFFu;
		lamp->checkpoint_period = 0x10u;
		lamp->checkpoint_timer = 1u;
		lamp->leader_blinks = 0xFFu;
		lamp->leader_period = 0x10u;
		lamp->leader_timer = 1u;
	}
}

/* Clears bytes 30-7F of the screen's race record (the race's part: the car's published state, the
   checkpoint passes, the times), from the zeros at 100800. */
void race_record_clear(void)
{
	memset(&RACE(address_of(host_of(screen)->race))->state, 0, sizeof RACE(address_of(host_of(screen)->race))->state);
}

/* Marks the screen's player ready in its race record (ready), after its selections. */
void set_player_ready(void)
{
	host_of(screen)->race->state.ready = 0xFFu;
}

/* Whether a player of the race has not marked itself ready yet (zero set): byte 5C of each one's
   race_copy record. */
uint32_t players_not_ready(void)
{
	uint32_t zero = 0;
	uint32_t race = 0, racers_left = 0;
	uint8_t ready = 0;

	race = address_of(host_of(screen)->host_record) + 0x1Fu;
	racers_left = RACE(race - 0x1Fu)->racer_count;
	race++;
	do
	{
		ready = game->race_copies[RACE_ORDER_PLAYERS(race)[0]].state.ready;
		zero = ready == 0u;
		racers_left--;
		race++;
	} while ((racers_left != 0u) & (ready != 0u));
	return zero;
}

/* Takes the players' new course records, each frame: when a player's record_serial changes (against
   name_entries_seen), its time (finish_time) on its course (record_course) at or under the course's
   record (course_records, 6 bytes a course: model, the three letters of the name, the time) replaces it
   with its record_model and record_name (the first letter) and record_name_rest (the other two), also in
   the two copies in the backup (701F32 with its checksum, 011418, and 701FAE). */
struct course_record_entry *course_records_update(struct course_record_entry *record_entry)
{
	uint16_t finish_time = 0;
	uint32_t backup_record = 0, ignored = 0, players_left = 0, record_offset = 0;
	struct race *race = NULL;
	uint8_t *seen_serials = NULL;
	uint8_t seen_serial = 0;
	uint32_t model_and_initial_long = 0, model_and_initial_long_2 = 0;

	seen_serials = &screen->name_entries_seen;
	players_left = world->player_count;
	race = &game->races[1];
	do
	{
		race = race + 1;
		seen_serial = seen_serials[0];
		seen_serials++;
		if (race->record_serial != seen_serial)
		{
			seen_serials[-1] = race->record_serial;
			finish_time = race->finish_time;
			record_offset = race->record_course;
			record_offset = (uint8_t)(record_offset * 6u);
			record_entry = pointer_to(course_records_ADDRESS + record_offset);
			if (finish_time <= record_entry->time)
			{
				record_entry->time = finish_time;
				record_entry->model = race->record_model;
				record_entry->name = race->record_name;
				record_entry->name_rest = race->record_name_rest;
				backup_record = bookkeeping_course_records_ADDRESS + record_offset;
				model_and_initial_long = (record_entry->model | ((uint32_t)record_entry->name << 8u) | ((uint32_t)record_entry->name_rest << 16u));
				BACKUP_COURSE_RECORD(backup_record)->model_and_initial = (uint16_t)model_and_initial_long;
				BACKUP_COURSE_RECORD(backup_record)->name_rest = (uint16_t)(model_and_initial_long >> 16u);
				BACKUP_COURSE_RECORD(backup_record)->time = record_entry->time;
				bookkeeping_update_checksum((uint16_t)ignored);
				backup_record = SOUND_RAM + 0x1FAEu + record_offset;
				model_and_initial_long_2 = (record_entry->model | ((uint32_t)record_entry->name << 8u) | ((uint32_t)record_entry->name_rest << 16u));
				BACKUP_COURSE_RECORD(backup_record)->model_and_initial = (uint16_t)model_and_initial_long_2;
				BACKUP_COURSE_RECORD(backup_record)->name_rest = (uint16_t)(model_and_initial_long_2 >> 16u);
				BACKUP_COURSE_RECORD(backup_record)->time = record_entry->time;
			}
		}
		players_left--;
	} while (players_left != 0u);
	return record_entry;
}

/* Takes the race records of all the players into 20FC00 (80 bytes each, by player), each frame: alone
   (link_off, link_failed) this machine's own two (20FB00, 20FB80); in ISDN mode the eight from 21E000;
   on the link the eight from the link board (link_copy_records_in from 800020, or 800720 when its byte
   80000E is set), or link_lost when its error byte 80000C is set. */
void link_receive_records(void)
{
	uint32_t destination = 0, pairs_left = 0, record_count = 0, source = 0;
	uint8_t board_error = 0, second_buffer = 0;
	uint32_t block_F0 = 0, bytes_F4 = 0, block_F8 = 0, bytes_FC = 0;

	if (game->eeprom.settings.isdn_mode == 0u)
	{
		if (world->link_failed == 0u && world->link_off == 0u)
		{
			board_error = device_read8(LINK_BOARD_ERROR);
			if (board_error != 0u)
			{
				link_lost();
				return;
			}
			source = 0x800020u;
			destination = RACE_COPY_1;
			record_count = 8u;
			second_buffer = device_read8(LINK_SECOND_BUFFER);
			if (second_buffer == 0u)
			{
				link_copy_records_in(record_count, source, destination);
				return;
			}
			source += 0x700u;
			link_copy_records_in(record_count, source, destination);
			return;
		}
		source = RACE_1;
		destination = RACE_COPY_1;
		pairs_left = 1u;
	}
	else
	{
		source = address_of(&game->isdn_races[0]);
		destination = RACE_COPY_1;
		pairs_left = 4u;
	}
	do
	{
		for (uint32_t repeat = 0; repeat < 31u; repeat++)
		{
			block_F0 = destination;
			destination += 8u;
			bytes_F4 = RACE_RECORD_WORDS(source)[1];
			RACE_RECORD_WORDS(block_F0)[0] = RACE_RECORD_WORDS(source)[0];
			RACE_RECORD_WORDS(block_F0)[1] = bytes_F4;
			source += 8u;
		}
		block_F8 = destination;
		destination += 8u;
		bytes_FC = RACE_RECORD_WORDS(source)[1];
		RACE_RECORD_WORDS(block_F8)[0] = RACE_RECORD_WORDS(source)[0];
		RACE_RECORD_WORDS(block_F8)[1] = bytes_FC;
		pairs_left--;
		source += 8u;
	} while (pairs_left != 0u);
}

/* ISDN mode: copies the eight race records from the link board (800600) to 21E000, where
   link_receive_records takes them; the link interrupt (int_vector_44) does it on the board's command 3. */
void link_isdn_receive_records(void)
{
	uint32_t board_records = 0, record_count = 0;
	struct race *race_records = NULL;

	board_records = 0x800600u;
	race_records = &game->isdn_races[0];
	record_count = 8u;
	link_copy_records_in(record_count, board_records, address_of(race_records));
}

/* Copies R1 race records from the link board's memory at R10 (a byte in each halfword) to R11: their
   first 70 bytes, 80 apart. */
void link_copy_records_in(uint32_t record_count, uint32_t board_records, uint32_t race_records)
{
	do
	{
		for (uint32_t repeat = 0; repeat < 111u; repeat++)
		{
			RACE_RECORD_BYTES(race_records)[0] = (uint8_t)io_read16(board_records);
			race_records++;
			board_records += 2u;
		}
		RACE_RECORD_BYTES(race_records)[0] = (uint8_t)io_read16(board_records);
		race_records += 0x11u;
		record_count--;
		board_records += 2u;
	} while (record_count != 0u);
}

/* Sends this machine's two race records to the link board, each frame (not in ISDN mode, nor alone):
   their first 70 bytes to 800E20 and 800F00 (a byte in each halfword), then FF to its byte 800006;
   link_lost when its error byte 80000C is set. link_wait_frames from link_wait_frames_start (which
   nothing sets). */
void link_send_records(void)
{
	uint32_t board_records = 0, record_count = 0;
	struct race *race = NULL;
	uint8_t board_error = 0;

	if (game->eeprom.settings.isdn_mode == 0u)
	{
		world->link_wait_frames = world->link_wait_frames_start;
		if (world->link_failed != 0u || world->link_off != 0u)
			return;
		board_error = device_read8(LINK_BOARD_ERROR);
		if (board_error != 0u)
		{
			link_lost();
			return;
		}
		race = &game->race_copies[0];
		board_records = 0x800FE0u;
		record_count = 2u;
		do
		{
			race--;
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.race_time >> 24u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.race_time >> 16u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.race_time >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.race_time);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.time_left >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.time_left);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.pass_time >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.pass_time);
			board_records -= 2u;
			io_write16(board_records, race->state.pass_branch);
			board_records -= 2u;
			io_write16(board_records, race->state.pass_order);
			board_records -= 2u;
			io_write16(board_records, race->state.pass_checkpoint);
			board_records -= 2u;
			io_write16(board_records, race->state.pass_player);
			board_records -= 2u;
			io_write16(board_records, race->state.pass_count);
			board_records -= 2u;
			io_write16(board_records, race->state.stage);
			board_records -= 2u;
			io_write16(board_records, race->state.pass_seen);
			board_records -= 2u;
			io_write16(board_records, race->state.stage_count);
			board_records -= 2u;
			io_write16(board_records, race->state.published);
			board_records -= 2u;
			io_write16(board_records, race->state.finished);
			board_records -= 2u;
			io_write16(board_records, race->state.started);
			board_records -= 2u;
			io_write16(board_records, race->state.ready);
			board_records -= 2u;
			io_write16(board_records, race->state.link_pad_5B);
			board_records -= 2u;
			io_write16(board_records, race->state.link_pad_5A);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.car_flags >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.car_flags);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.bounce_height >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.bounce_height);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.segment_pitch >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.segment_pitch);
			board_records -= 2u;
			io_write16(board_records, race->state.hard_acceleration);
			board_records -= 2u;
			io_write16(board_records, race->state.wheel_effect_2);
			board_records -= 2u;
			io_write16(board_records, race->state.wheel_effect_1);
			board_records -= 2u;
			io_write16(board_records, race->state.wheel_effect_sides);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.sideways_speed >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.sideways_speed);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.speed >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.speed);
			board_records -= 2u;
			io_write16(board_records, race->state.view_slot);
			board_records -= 2u;
			io_write16(board_records, race->state.frame);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.car_choice_and_model >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.car_choice_and_model);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.window_segment >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.window_segment);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.road_x >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.road_x);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.segment >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.segment);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.segment_fraction >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.segment_fraction);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.palette >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.palette);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.animation >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.animation);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.world_z >> 24u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.world_z >> 16u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.world_z >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.world_z);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.world_y >> 24u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.world_y >> 16u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.world_y >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.world_y);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.world_x >> 24u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.world_x >> 16u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->state.world_x >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->state.world_x);
			board_records -= 2u;
			io_write16(board_records, race->link_inputs.brake);
			board_records -= 2u;
			io_write16(board_records, race->link_inputs.gas);
			board_records -= 2u;
			io_write16(board_records, race->link_inputs.wheel);
			board_records -= 2u;
			io_write16(board_records, race->link_inputs.buttons);
			board_records -= 2u;
			io_write16(board_records, race->link_status);
			board_records -= 2u;
			io_write16(board_records, race->players_other_side);
			board_records -= 2u;
			io_write16(board_records, race->players_this_side);
			board_records -= 2u;
			io_write16(board_records, race->game_over);
			board_records -= 2u;
			io_write16(board_records, race->race_order[7]);
			board_records -= 2u;
			io_write16(board_records, race->race_order[6]);
			board_records -= 2u;
			io_write16(board_records, race->race_order[5]);
			board_records -= 2u;
			io_write16(board_records, race->race_order[4]);
			board_records -= 2u;
			io_write16(board_records, race->race_order[3]);
			board_records -= 2u;
			io_write16(board_records, race->race_order[2]);
			board_records -= 2u;
			io_write16(board_records, race->race_order[1]);
			board_records -= 2u;
			io_write16(board_records, race->race_order[0]);
			board_records -= 2u;
			io_write16(board_records, race->racer_count);
			board_records -= 2u;
			io_write16(board_records, race->entrant);
			board_records -= 2u;
			io_write16(board_records, race->entry_serial);
			board_records -= 2u;
			io_write16(board_records, race->entry_serial_seen);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->entry_frames >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->entry_frames);
			board_records -= 2u;
			io_write16(board_records, race->entry_request);
			board_records -= 2u;
			io_write16(board_records, race->record_course);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->finish_time >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->finish_time);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)(race->record_name_rest >> 8u));
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->record_name_rest);
			board_records -= 2u;
			io_write16(board_records, race->record_name);
			board_records -= 2u;
			io_write16(board_records, race->record_model);
			board_records -= 2u;
			io_write16(board_records, race->record_serial);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->master_time_difficulty[5]);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->master_time_difficulty[4]);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->master_time_difficulty[3]);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->master_time_difficulty[2]);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->master_time_difficulty[1]);
			board_records -= 2u;
			io_write16(board_records, (uint8_t)race->master_time_difficulty[0]);
			board_records -= 2u;
			io_write16(board_records, race->master_game_difficulty);
			board_records -= 2u;
			io_write16(board_records, race->master_free_play);
			board_records -= 2u;
			io_write16(board_records, race->master_coin_setting);
			board_records -= 2u;
			io_write16(board_records, race->master_bonus_adder);
			board_records -= 2u;
			io_write16(board_records, race->master_first_chute_multiplier);
			board_records -= 2u;
			io_write16(board_records, race->master_coins_per_credit);
			board_records -= 2u;
			io_write16(board_records, race->master_steering_wheel_reaction);
			board_records -= 2u;
			io_write16(board_records, race->master_advertise_sound);
			board_records -= 2u;
			io_write16(board_records, race->car_number);
			board_records -= 2u;
			io_write16(board_records, race->player);
			board_records -= 2u;
			io_write16(board_records, race->machine);
			record_count--;
		} while (record_count != 0u);
		device_write8(LINK_RECORDS_SENT, 0xFFu);
	}
}
