/**
 *    Name:        projection.c
 *    Description: where the game's state is put back into the original's memory for the state's hash: the code addresses the C keeps as function numbers, and the variables kept in the host's memory
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    17-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the game's V70 program decompiled into C by
 *    tools/decompile.py, with the names of symbols.txt.
 */

#include "game.h"

/* the code calls through memory slots and interrupts can reach, by address */
const game_code_entry game_code[] =
{
	{ 0x0006B0u, call_second_task },
	{ 0x000EA4u, isdn_status_update },
	{ 0x0010EBu, bar_picture_bar_start },
	{ 0x001141u, bar_picture_bar_fly },
	{ 0x0011ABu, bar_picture_bar_draw },
	{ 0x001687u, car_presentation_update },
	{ 0x001894u, staff_credits_code_start },
	{ 0x0018A4u, staff_credits_code_watch },
	{ 0x0018E5u, staff_credits_code_show },
	{ 0x0018FEu, staff_credits_code_done },
	{ 0x001980u, car_name_start },
	{ 0x0019C0u, car_name_letter_update },
	{ 0x001EC2u, name_entry_update },
	{ 0x002204u, name_entry_letter_update },
	{ 0x0022F7u, name_entry_lcd_update },
	{ 0x002379u, name_entry_car_update },
	{ 0x0023C6u, name_entry_drivers_update },
	{ 0x002416u, name_entry_course_name_update },
	{ 0x00247Au, ranking_update },
	{ 0x00254Du, ranking_background_update },
	{ 0x002612u, ranking_title_left_update },
	{ 0x00265Fu, ranking_title_right_update },
	{ 0x0026ADu, ranking_course_banner_update },
	{ 0x00270Cu, ranking_record_start },
	{ 0x00278Eu, ranking_record_character_update },
	{ 0x002870u, ranking_record_car_update },
	{ 0x002933u, passing_traffic_start },
	{ 0x002952u, passing_traffic_update },
	{ 0x002998u, passing_car_update },
	{ 0x003520u, route_map_update },
	{ 0x003E1Bu, route_map_car_update },
	{ 0x003F27u, route_map_sign_update },
	{ 0x004056u, route_map_landmark_update },
	{ 0x004152u, stage_result_line_draw },
	{ 0x004240u, route_map_leg_show },
	{ 0x004421u, route_map_leg_car_show },
	{ 0x00457Du, route_map_checkpoint_show },
	{ 0x00463Cu, route_map_direction_sign_show },
	{ 0x0046BBu, route_map_wait_banner_show },
	{ 0x004771u, game_over_banner_show },
	{ 0x005030u, car_select_start },
	{ 0x00503Du, car_select_run },
	{ 0x005526u, car_attendant_run },
	{ 0x0056B4u, turntable_car_show },
	{ 0x005762u, turntable_scenery_show },
	{ 0x005862u, welcome_letter_start },
	{ 0x005883u, welcome_letter_show },
	{ 0x005908u, select_car_heading_show },
	{ 0x0059B8u, select_instruction_show },
	{ 0x005A1Du, transmission_choice_run },
	{ 0x005B45u, automatic_panel_show },
	{ 0x005BD6u, manual_panel_show },
	{ 0x005C71u, transmission_label_start_automatic },
	{ 0x005CA4u, transmission_label_start_manual },
	{ 0x005CE5u, transmission_label_follow },
	{ 0x005D14u, driver_couple_start },
	{ 0x005D5Cu, car_caption_show },
	{ 0x005E10u, car_gears_caption_show },
	{ 0x005EB4u, waiting_banner_show },
	{ 0x005F51u, car_select_entries_run },
	{ 0x006070u, choice_flag_start },
	{ 0x0060B1u, choice_flag_follow },
	{ 0x006105u, stacked_choice_flag_start },
	{ 0x00613Fu, stacked_choice_flag_follow },
	{ 0x006173u, choice_flag_number_start },
	{ 0x0061A2u, choice_flag_number_follow },
	{ 0x006356u, entry_countdown_start },
	{ 0x0063F9u, entry_countdown_count },
	{ 0x006463u, entry_countdown_done },
	{ 0x0064E2u, entry_banner_start },
	{ 0x006514u, entry_banner_blink },
	{ 0x00652Au, entry_car_ring_start },
	{ 0x006560u, entry_car_ring_draw },
	{ 0x00660Fu, entry_traffic_run },
	{ 0x00664Eu, entry_traffic_car_drive },
	{ 0x006EF0u, player_car_update },
	{ 0x007C36u, rival_warning_update },
	{ 0x007C9Eu, rival_alarm_update },
	{ 0x009590u, race_cars_start },
	{ 0x00974Cu, race_car_draw },
	{ 0x00AB24u, distance_offset_from_x },
	{ 0x00AB36u, distance_offset_from_z },
	{ 0x00BFC1u, rev_meter_update },
	{ 0x00C017u, speedometer_update },
	{ 0x00C0C6u, speed_unit_update },
	{ 0x00C10Du, gear_indicator_update },
	{ 0x00C231u, shift_up_hint_update },
	{ 0x00C2ACu, place_count_update },
	{ 0x00C342u, place_number_update },
	{ 0x00C43Eu, lap_timer_update },
	{ 0x00C553u, stage_indicator_start },
	{ 0x00C585u, stage_indicator_draw },
	{ 0x00C59Cu, start_message_update },
	{ 0x00C65Fu, time_left_display_update },
	{ 0x00C7ECu, extend_time_message_start },
	{ 0x00C857u, extend_time_message_blink },
	{ 0x00C873u, stage_entry_update },
	{ 0x00C8B6u, goal_update },
	{ 0x00C9EDu, race_result_start },
	{ 0x00CA44u, race_result_hold },
	{ 0x00CA50u, race_result_verdict_start },
	{ 0x00CAA8u, race_result_verdict_blink },
	{ 0x00CABCu, branch_arrow_update },
	{ 0x00CBC0u, checkpoint_board_update },
	{ 0x00EAE4u, call_draw_object },
	{ 0x0126FCu, road_object_stream_read },
	{ 0x0127EEu, crest_clip_update },
	{ 0x01287Cu, scenery_update },
	{ 0x012906u, flashing_scenery_update },
	{ 0x0129ABu, scenery_pair_update },
	{ 0x0129F4u, overhead_scenery_update },
	{ 0x012A20u, aurora_update },
	{ 0x012ACFu, fork_sign_update },
	{ 0x012AF4u, animated_scenery_update },
	{ 0x012B84u, animated_scenery_pair_update },
	{ 0x012BAEu, road_crosser_update },
	{ 0x012CAAu, kangaroo_update },
	{ 0x012DB7u, moving_scenery_update },
	{ 0x012EA2u, swooping_helicopter_update },
	{ 0x012FBCu, start_gate_update },
	{ 0x01307Eu, start_flagman_update },
	{ 0x013104u, flagman_update },
	{ 0x0131A5u, start_balloon_update },
	{ 0x01322Du, ambient_sound_update },
	{ 0x013288u, one_shot_sound_update },
	{ 0x013296u, west_east_panel_update },
	{ 0x01333Cu, santa_sleigh_update },
	{ 0x01344Fu, goal_parade_rightward_update },
	{ 0x01351Eu, sounding_scenery_update },
	{ 0x0135CCu, goal_parade_leftward_update },
	{ 0x01369Au, goal_parade_dragon_update },
	{ 0x01376Cu, traffic_spawner_update },
	{ 0x01389Eu, traffic_car_start_convoy },
	{ 0x0138EBu, traffic_car_update },
	{ 0x013AB7u, traffic_follower_update },
	{ 0x013AD8u, pulled_vehicle_update },
	{ 0x013AF9u, traffic_stopping_car_update },
	{ 0x013B56u, traffic_figure_start_team },
	{ 0x013BA3u, traffic_figure_update },
	{ 0x013D15u, traffic_hit_sound_wait },
	{ 0x013DC4u, fork_branch_start_right },
	{ 0x013DD5u, fork_branch_start_left },
	{ 0x013DE4u, fork_branch_draw },
	{ 0x014108u, race_car_occupant_update },
	{ 0x0141F4u, rider_gesture_update },
	{ 0x014470u, race_opening_update },
	{ 0x014514u, stage_end_sounds_update },
	{ 0x01458Du, fork_camera_update },
	{ 0x014694u, race_car_start_ending },
	{ 0x014735u, goal_actor_car_start },
	{ 0x014777u, goal_actor_driver_start },
	{ 0x014782u, goal_actor_passenger_start },
	{ 0x014838u, goal_actor_start },
	{ 0x014846u, goal_actor_run },
	{ 0x016B00u, road_surface_update },
	{ 0x0171CEu, road_tiles_change_update },
	{ 0x017524u, race_background_update },
	{ 0x0178C9u, race_background_lower_animation_wait },
	{ 0x0178D5u, race_background_lower_animation_cycle },
	{ 0x01794Cu, race_background_upper_animation_wait },
	{ 0x017958u, race_background_upper_animation_cycle },
	{ 0x017BFBu, palette_cycle_update },
	{ 0x017CAAu, sunset_fade_start },
	{ 0x017D1Fu, sunset_fade_wait },
	{ 0x017DB0u, backdrop_far_update },
	{ 0x017E1Bu, backdrop_near_start },
	{ 0x017E5Bu, backdrop_near_update },
	{ 0x017EF2u, backdrop_landmark_start },
	{ 0x017F3Du, backdrop_landmark_update },
	{ 0x018050u, backdrop_flashing_update },
	{ 0x0180CBu, backdrop_translucent_start },
	{ 0x018110u, backdrop_translucent_update },
	{ 0x01854Au, race_background_fade_watch_update },
	{ 0x0185D2u, palette_fade_prepare },
	{ 0x01864Au, palette_fade_step },
	{ 0x018BA0u, lcd_race_info_start },
	{ 0x018BB2u, lcd_race_info_update },
	{ 0x018E32u, lcd_race_info_finish },
	{ 0x018E98u, lcd_race_info_paused },
	{ 0x018F74u, car_radio_start },
	{ 0x018FD3u, car_radio_wait_start },
	{ 0x018FE0u, car_radio_read_buttons },
	{ 0x01900Au, car_radio_update },
	{ 0x01929Eu, car_radio_dj_leader },
	{ 0x0192B1u, car_radio_dj_own_car },
	{ 0x0192BCu, car_radio_dj_remark_2a },
	{ 0x0192C3u, car_radio_dj_remark_2b },
	{ 0x0192CAu, car_radio_dj_remark_2d },
	{ 0x0192D1u, car_radio_dj_remark_2f },
	{ 0x0192D8u, car_radio_dj_remark_2c },
	{ 0x019322u, song_title_show },
	{ 0x019CACu, title_screen_update },
	{ 0x019E6Bu, title_car_drive },
	{ 0x019F4Cu, title_car_driver_update },
	{ 0x019F60u, title_car_passenger_update },
	{ 0x01A0E2u, title_palm_tree_update },
	{ 0x01A18Cu, title_logo_update },
	{ 0x01A29Cu, title_logo_copy_update },
	{ 0x01A329u, title_logo_car_update },
	{ 0x01A3E9u, title_logo_stripe_update },
	{ 0x01A499u, title_board_palms_update },
	{ 0x01A536u, title_seagull_fly },
	{ 0x01A672u, title_picture_draw },
	{ 0x01A6CFu, coin_prompt_update },
	{ 0x01A7C5u, coin_prompt_car_drive },
	{ 0x01A834u, coin_prompt_message_update },
	{ 0x01A8E2u, ignition_key_prompt_update },
	{ 0x01AA01u, credit_display_update },
	{ 0x01ADE8u, demo_captions_run },
	{ 0x01AE2Du, demo_captions_head_to_head },
	{ 0x01AE61u, demo_captions_checkpoint },
	{ 0x01AE6Bu, demo_captions_music_select },
	{ 0x01AE8Du, demo_caption_update },
	{ 0x01C392u, test_mode_menu },
	{ 0x01C3E6u, test_mode_menu_run },
	{ 0x01C5BAu, test_mode_menu_toggle_continue },
	{ 0x01C5DBu, test_mode_memory_test },
	{ 0x01C928u, test_mode_memory_test_run },
	{ 0x01CDE0u, test_mode_volume_adjustment },
	{ 0x01CE15u, test_mode_volume_adjustment_select },
	{ 0x01CE97u, test_mode_volume_adjustment_adjust },
	{ 0x01D111u, test_mode_input_test },
	{ 0x01D126u, test_mode_input_test_run },
	{ 0x01D13Bu, test_mode_input_test_release },
	{ 0x01D3E4u, test_mode_output_test },
	{ 0x01D419u, test_mode_output_test_run },
	{ 0x01D620u, test_mode_sound_test },
	{ 0x01D661u, test_mode_sound_test_run },
	{ 0x01D840u, test_mode_crt_test },
	{ 0x01D868u, test_mode_crt_test_bars_run },
	{ 0x01D87Au, test_mode_crt_test_grid },
	{ 0x01D88Fu, test_mode_crt_test_grid_run },
	{ 0x01D9F3u, test_mode_game_assignments },
	{ 0x01DA28u, test_mode_game_assignments_run },
	{ 0x01DD1Eu, test_mode_coin_assignments },
	{ 0x01DD2Bu, test_mode_coin_assignments_show },
	{ 0x01DD58u, test_mode_coin_assignments_run },
	{ 0x01DEFDu, test_mode_coin_assignments_manual_run },
	{ 0x01E453u, test_mode_network_assignments_start },
	{ 0x01E4BAu, test_mode_network_assignments_run },
	{ 0x01E6EBu, test_mode_bookkeeping_start },
	{ 0x01E703u, test_mode_bookkeeping_wait },
	{ 0x01E715u, test_mode_bookkeeping_second_page_start },
	{ 0x01E72Du, test_mode_bookkeeping_second_page_wait },
	{ 0x01EDC4u, test_mode_backup_data_clear_start },
	{ 0x01EDF1u, test_mode_backup_data_clear_run },
	{ 0x01EE66u, test_mode_backup_data_clear_wait },
	{ 0x01EEC1u, test_mode_exit },
	{ 0x01EEEFu, test_mode_exit_caution_wait },
	{ 0x03F500u, int_vector_40 },
	{ 0x03F794u, int_vector_41 },
	{ 0x03F7A0u, int_vector_42 },
	{ 0x03F7ACu, int_vector_43 },
	{ 0x03F830u, int_vector_44 },
	{ 0x03F8B4u, int_default },
	{ 0x03F8C0u, int_vector_02 },
};

const size_t game_code_count = 256;

/* the number of the function at a V70 address (its row of game_code, which is in address order, + 1):
   what the C keeps for an address read out of the program ROM's tables; NO_FUNCTION for an address
   no code was found at, which call_function refuses */
uint32_t function_number(uint32_t address)
{
	const uint32_t rows = FUNCTION_COUNT - 1;
	uint32_t low = 0, high = rows;
	while (low < high)
	{
		const uint32_t middle = (low + high) / 2;
		if (game_code[middle].address < address)
			low = middle + 1;
		else
			high = middle;
	}
	if (low < rows && game_code[low].address == address)
		return low + 1;
	return NO_FUNCTION;
}

/* a function's number as the original's address, for the state's hash; anything else (NO_FUNCTION
   and what records not in use or other union members hold there) as it is */
static uint32_t function_address(uint32_t number)
{
	const uint32_t rows = FUNCTION_COUNT - 1;
	if (number != NO_FUNCTION && number <= rows)
		return game_code[number - 1].address;
	return number;
}

/* and back: the address of a function as its number, anything else as it is */
static uint32_t address_function(uint32_t address)
{
	const uint32_t number = function_number(address);
	return number != NO_FUNCTION ? number : address;
}

/* the areas of the game's video and sound layer (memory.BOARD_AREAS): the board's plain memories, whose
   bytes its devices read as the program runs, and the layer's own memories (outside s32_board), which
   the layer's back-end hands to the board's devices when they read them */
struct link_ram *link = (struct link_ram *)s32_board.comm_ram;
struct shared_ram *shared = (struct shared_ram *)s32_board.shared_ram;
struct sprite_ram *sprites = (struct sprite_ram *)video_layer.sprite_ram;
struct video_ram *video = (struct video_ram *)video_layer.video_ram;

/* where each register of the board is on its bus, by its number (enum board_register): the only
   place its address is */
const uint32_t board_register_addresses[BOARD_REGISTER_COUNT] =
{
	0,
	0x500000u,    /* SPRITE_RENDER_REQUEST */
	0x609C00u,    /* BACKGROUND_COLOUR_1 */
	0x610040u,    /* MIXER_1_OFFSET_0_RED */
	0x610044u,    /* MIXER_1_OFFSET_0_BLUE */
	0x610048u,    /* MIXER_1_OFFSET_1_GREEN */
	0x689C00u,    /* BACKGROUND_COLOUR_2 */
	0x690040u,    /* MIXER_2_OFFSET_0_RED */
	0x690044u,    /* MIXER_2_OFFSET_0_BLUE */
	0x690048u,    /* MIXER_2_OFFSET_1_GREEN */
	0x8006E1u,    /* LINK_ISDN_RECORDS_READY */
	0x801000u,    /* LINK_BOARD_ON */
	0x801002u,    /* LINK_BOARD_FLAGS */
	0xC00000u,    /* IO_1_PORT_A */
	0xC00006u,    /* IO_1_PORT_D */
	0xC00008u,    /* IO_1_PORT_E */
	0xC0000Au,    /* IO_1_PORT_F */
	0xC0000Cu,    /* IO_1_PORT_G */
	0xC0000Eu,    /* IO_1_PORT_H */
	0xC0001Cu,    /* IO_1_CNT */
	0xC0001Eu,    /* IO_1_DIRECTION */
	0xC00050u,    /* ANALOG_INPUTS */
	0xC00060u,    /* ANALOG_BANK */
	0xC00074u,    /* EVENT_CODE */
	0xC80000u,    /* IO_2_PORT_A */
	0xC80006u,    /* IO_2_PORT_D */
	0xC80008u,    /* IO_2_PORT_E */
	0xC8000Au,    /* IO_2_PORT_F */
	0xC8000Cu,    /* IO_2_PORT_G */
	0xC8000Eu,    /* IO_2_PORT_H */
	0xC8001Cu,    /* IO_2_CNT */
	0xC8001Eu,    /* IO_2_DIRECTION */
	0xD00005u,    /* IRQ_REGISTER_5 */
	0xD00007u,    /* IRQ_ACKNOWLEDGE */
	0xD00008u,    /* IRQ_TIMER_0 */
	0xD0000Au,    /* IRQ_TIMER_1 */
	0xD80000u,    /* RANDOM_NUMBER */
};

/* where each device of the board is on its bus and how many bytes it has, by its number (enum
   board_device): the only place it is */
const uint32_t board_device_windows[BOARD_DEVICE_COUNT][2] =
{
	{0, 0},
	{0x500000u, 0x10u},    /* SPRITE_CONTROLLER */
	{0x600000u, 0x10000u},    /* PALETTE_1 */
	{0x680000u, 0x10000u},    /* PALETTE_2 */
	{0x610000u, 0x10000u},    /* MIXER_1 */
	{0x690000u, 0x10000u},    /* MIXER_2 */
	{0x800000u, 0x1000u},    /* LINK_MEMORY */
	{0x801000u, 0x4u},    /* LINK_REGISTERS */
	{0xC00000u, 0x80u},    /* IO_CHIP_1 */
	{0xC80000u, 0x80u},    /* IO_CHIP_2 */
	{0xD00000u, 0x10u},    /* INTERRUPT_CONTROLLER */
	{0xD80000u, 0x10u},    /* RANDOM_NUMBERS */
	{0xE00000u, 0x10u},    /* UNMAPPED_E00000 */
	{0xE80000u, 0x4u},    /* UNMAPPED_E80000 */
	{0x300000u, 0x10000u},    /* TILE_PAGES */
	{0x310000u, 0x8000u},    /* TILE_PAGES_HIGH */
};
const uint32_t board_device_windows_count = BOARD_DEVICE_COUNT;

/* a device's place in a field of the state's as the address the original holds there, for the state's
   hash, and back (memory.DEVICE_FIELDS); anything else, 0 and what other members of a union hold
   there, as it is */
static uint32_t device_field_address(uint32_t place)
{
	const uint32_t address = device_address_if_any(place);
	return address != 0u ? address : place;
}

/* and back: a device's address as its place, anything else as it is */
static uint32_t device_field_place(uint32_t address)
{
	const uint32_t place = device_place_if_any(address);
	return place != 0u ? place : address;
}

/* the families of the objects' fields that hold an address in the program ROM (memory.ROM_FIELDS), and the one
   of each function of game_functions[]: the family its name starts with, or, when that one holds no ROM
   field, the one whose ROM fields the functions it calls use on its object (scenery_update's object is
   road_row's: road_row_start reads its record; flashing_scenery_update, which calls only road_row_draw
   and road_row_crash_check, has none); a family the function also reaches holds its fields at the same
   offsets (step_palette's palette_list under the letters' and panels') */
enum object_family
{
	OBJECT_FAMILY_NONE,
	OBJECT_FAMILY_aurora,
	OBJECT_FAMILY_automatic_panel,
	OBJECT_FAMILY_backdrop,
	OBJECT_FAMILY_backdrop_flashing,
	OBJECT_FAMILY_backdrop_landmark,
	OBJECT_FAMILY_backdrop_translucent,
	OBJECT_FAMILY_branch_arrow,
	OBJECT_FAMILY_car_attendant,
	OBJECT_FAMILY_car_caption,
	OBJECT_FAMILY_car_gears_caption,
	OBJECT_FAMILY_car_name_letter,
	OBJECT_FAMILY_car_presentation,
	OBJECT_FAMILY_car_radio,
	OBJECT_FAMILY_car_select,
	OBJECT_FAMILY_car_select_entries,
	OBJECT_FAMILY_checkpoint_board,
	OBJECT_FAMILY_choice_flag,
	OBJECT_FAMILY_choice_flag_number,
	OBJECT_FAMILY_coin_prompt_message,
	OBJECT_FAMILY_crest_clip,
	OBJECT_FAMILY_demo_captions,
	OBJECT_FAMILY_draw_object_command,
	OBJECT_FAMILY_entry_countdown,
	OBJECT_FAMILY_flagman,
	OBJECT_FAMILY_flashing_scenery,
	OBJECT_FAMILY_goal_actor,
	OBJECT_FAMILY_goal_parade,
	OBJECT_FAMILY_kangaroo,
	OBJECT_FAMILY_lcd_race_info,
	OBJECT_FAMILY_manual_panel,
	OBJECT_FAMILY_moving_scenery,
	OBJECT_FAMILY_name_entry_lcd,
	OBJECT_FAMILY_name_entry_letter,
	OBJECT_FAMILY_palette_cycle,
	OBJECT_FAMILY_palette_fade,
	OBJECT_FAMILY_place_count,
	OBJECT_FAMILY_player_car,
	OBJECT_FAMILY_pulled_vehicle,
	OBJECT_FAMILY_race_background,
	OBJECT_FAMILY_race_background_fade_watch,
	OBJECT_FAMILY_race_background_lower_animation,
	OBJECT_FAMILY_race_background_upper_animation,
	OBJECT_FAMILY_race_car,
	OBJECT_FAMILY_race_car_occupant,
	OBJECT_FAMILY_race_opening,
	OBJECT_FAMILY_ranking_background,
	OBJECT_FAMILY_ranking_course_banner,
	OBJECT_FAMILY_ranking_record_character,
	OBJECT_FAMILY_rider_gesture,
	OBJECT_FAMILY_road_crosser,
	OBJECT_FAMILY_road_object_stream,
	OBJECT_FAMILY_road_row,
	OBJECT_FAMILY_road_surface,
	OBJECT_FAMILY_road_tiles_change,
	OBJECT_FAMILY_route_map,
	OBJECT_FAMILY_route_map_car,
	OBJECT_FAMILY_route_map_checkpoint,
	OBJECT_FAMILY_route_map_landmark,
	OBJECT_FAMILY_route_map_leg,
	OBJECT_FAMILY_route_map_leg_car,
	OBJECT_FAMILY_route_map_sign,
	OBJECT_FAMILY_santa_sleigh,
	OBJECT_FAMILY_select_car_heading,
	OBJECT_FAMILY_select_instruction,
	OBJECT_FAMILY_shift_up_hint,
	OBJECT_FAMILY_song_title,
	OBJECT_FAMILY_sounding_scenery,
	OBJECT_FAMILY_stacked_choice_flag,
	OBJECT_FAMILY_staff_credits_code,
	OBJECT_FAMILY_stage_end_sounds,
	OBJECT_FAMILY_stage_result_line,
	OBJECT_FAMILY_start_balloon,
	OBJECT_FAMILY_start_flagman,
	OBJECT_FAMILY_start_gate,
	OBJECT_FAMILY_step_palette,
	OBJECT_FAMILY_sunset_fade,
	OBJECT_FAMILY_swooping_helicopter,
	OBJECT_FAMILY_title_car_driver,
	OBJECT_FAMILY_title_car_passenger,
	OBJECT_FAMILY_title_logo,
	OBJECT_FAMILY_title_logo_copy,
	OBJECT_FAMILY_title_rider,
	OBJECT_FAMILY_title_screen,
	OBJECT_FAMILY_traffic,
	OBJECT_FAMILY_traffic_follower,
	OBJECT_FAMILY_traffic_spawner,
	OBJECT_FAMILY_transmission_choice,
	OBJECT_FAMILY_transmission_label,
	OBJECT_FAMILY_turntable_car,
	OBJECT_FAMILY_turntable_scenery,
	OBJECT_FAMILY_waiting_banner,
	OBJECT_FAMILY_welcome_letter,
};

static const uint8_t function_families[FUNCTION_COUNT] =
{
	[FUNCTION_car_presentation_update] = OBJECT_FAMILY_car_presentation,
	[FUNCTION_staff_credits_code_start] = OBJECT_FAMILY_staff_credits_code,
	[FUNCTION_staff_credits_code_watch] = OBJECT_FAMILY_staff_credits_code,
	[FUNCTION_staff_credits_code_show] = OBJECT_FAMILY_staff_credits_code,
	[FUNCTION_staff_credits_code_done] = OBJECT_FAMILY_staff_credits_code,
	[FUNCTION_car_name_letter_update] = OBJECT_FAMILY_car_name_letter,
	[FUNCTION_name_entry_letter_update] = OBJECT_FAMILY_name_entry_letter,
	[FUNCTION_name_entry_lcd_update] = OBJECT_FAMILY_name_entry_lcd,
	[FUNCTION_ranking_background_update] = OBJECT_FAMILY_ranking_background,
	[FUNCTION_ranking_course_banner_update] = OBJECT_FAMILY_ranking_course_banner,
	[FUNCTION_ranking_record_character_update] = OBJECT_FAMILY_ranking_record_character,
	[FUNCTION_route_map_update] = OBJECT_FAMILY_route_map,
	[FUNCTION_route_map_car_update] = OBJECT_FAMILY_route_map_car,
	[FUNCTION_route_map_sign_update] = OBJECT_FAMILY_route_map_sign,
	[FUNCTION_route_map_landmark_update] = OBJECT_FAMILY_route_map_landmark,
	[FUNCTION_stage_result_line_draw] = OBJECT_FAMILY_stage_result_line,
	[FUNCTION_route_map_leg_show] = OBJECT_FAMILY_route_map_leg,
	[FUNCTION_route_map_leg_car_show] = OBJECT_FAMILY_route_map_leg_car,
	[FUNCTION_route_map_checkpoint_show] = OBJECT_FAMILY_route_map_checkpoint,
	[FUNCTION_car_select_start] = OBJECT_FAMILY_car_select,
	[FUNCTION_car_select_run] = OBJECT_FAMILY_car_select,
	[FUNCTION_car_attendant_run] = OBJECT_FAMILY_car_attendant,
	[FUNCTION_turntable_car_show] = OBJECT_FAMILY_turntable_car,
	[FUNCTION_turntable_scenery_show] = OBJECT_FAMILY_turntable_scenery,
	[FUNCTION_welcome_letter_start] = OBJECT_FAMILY_welcome_letter,
	[FUNCTION_welcome_letter_show] = OBJECT_FAMILY_welcome_letter,
	[FUNCTION_select_car_heading_show] = OBJECT_FAMILY_select_car_heading,
	[FUNCTION_select_instruction_show] = OBJECT_FAMILY_select_instruction,
	[FUNCTION_transmission_choice_run] = OBJECT_FAMILY_transmission_choice,
	[FUNCTION_automatic_panel_show] = OBJECT_FAMILY_automatic_panel,
	[FUNCTION_manual_panel_show] = OBJECT_FAMILY_manual_panel,
	[FUNCTION_transmission_label_start_automatic] = OBJECT_FAMILY_transmission_label,
	[FUNCTION_transmission_label_start_manual] = OBJECT_FAMILY_transmission_label,
	[FUNCTION_transmission_label_follow] = OBJECT_FAMILY_transmission_label,
	[FUNCTION_car_caption_show] = OBJECT_FAMILY_car_caption,
	[FUNCTION_car_gears_caption_show] = OBJECT_FAMILY_car_gears_caption,
	[FUNCTION_waiting_banner_show] = OBJECT_FAMILY_waiting_banner,
	[FUNCTION_car_select_entries_run] = OBJECT_FAMILY_car_select_entries,
	[FUNCTION_choice_flag_start] = OBJECT_FAMILY_choice_flag,
	[FUNCTION_choice_flag_follow] = OBJECT_FAMILY_choice_flag,
	[FUNCTION_stacked_choice_flag_start] = OBJECT_FAMILY_stacked_choice_flag,
	[FUNCTION_stacked_choice_flag_follow] = OBJECT_FAMILY_stacked_choice_flag,
	[FUNCTION_choice_flag_number_start] = OBJECT_FAMILY_choice_flag_number,
	[FUNCTION_choice_flag_number_follow] = OBJECT_FAMILY_choice_flag_number,
	[FUNCTION_entry_countdown_start] = OBJECT_FAMILY_entry_countdown,
	[FUNCTION_entry_countdown_count] = OBJECT_FAMILY_entry_countdown,
	[FUNCTION_entry_countdown_done] = OBJECT_FAMILY_entry_countdown,
	[FUNCTION_player_car_update] = OBJECT_FAMILY_player_car,
	[FUNCTION_race_car_draw] = OBJECT_FAMILY_race_car,
	[FUNCTION_shift_up_hint_update] = OBJECT_FAMILY_shift_up_hint,
	[FUNCTION_place_count_update] = OBJECT_FAMILY_place_count,
	[FUNCTION_branch_arrow_update] = OBJECT_FAMILY_branch_arrow,
	[FUNCTION_checkpoint_board_update] = OBJECT_FAMILY_checkpoint_board,
	[FUNCTION_road_object_stream_read] = OBJECT_FAMILY_road_object_stream,
	[FUNCTION_crest_clip_update] = OBJECT_FAMILY_crest_clip,
	[FUNCTION_scenery_update] = OBJECT_FAMILY_road_row,
	[FUNCTION_flashing_scenery_update] = OBJECT_FAMILY_flashing_scenery,
	[FUNCTION_scenery_pair_update] = OBJECT_FAMILY_road_row,
	[FUNCTION_overhead_scenery_update] = OBJECT_FAMILY_road_row,
	[FUNCTION_aurora_update] = OBJECT_FAMILY_aurora,
	[FUNCTION_fork_sign_update] = OBJECT_FAMILY_road_row,
	[FUNCTION_animated_scenery_update] = OBJECT_FAMILY_road_row,
	[FUNCTION_animated_scenery_pair_update] = OBJECT_FAMILY_road_row,
	[FUNCTION_road_crosser_update] = OBJECT_FAMILY_road_crosser,
	[FUNCTION_kangaroo_update] = OBJECT_FAMILY_kangaroo,
	[FUNCTION_moving_scenery_update] = OBJECT_FAMILY_moving_scenery,
	[FUNCTION_swooping_helicopter_update] = OBJECT_FAMILY_swooping_helicopter,
	[FUNCTION_start_gate_update] = OBJECT_FAMILY_start_gate,
	[FUNCTION_start_flagman_update] = OBJECT_FAMILY_start_flagman,
	[FUNCTION_flagman_update] = OBJECT_FAMILY_flagman,
	[FUNCTION_start_balloon_update] = OBJECT_FAMILY_start_balloon,
	[FUNCTION_santa_sleigh_update] = OBJECT_FAMILY_santa_sleigh,
	[FUNCTION_goal_parade_rightward_update] = OBJECT_FAMILY_goal_parade,
	[FUNCTION_sounding_scenery_update] = OBJECT_FAMILY_sounding_scenery,
	[FUNCTION_goal_parade_leftward_update] = OBJECT_FAMILY_goal_parade,
	[FUNCTION_goal_parade_dragon_update] = OBJECT_FAMILY_goal_parade,
	[FUNCTION_traffic_spawner_update] = OBJECT_FAMILY_traffic_spawner,
	[FUNCTION_traffic_car_start_convoy] = OBJECT_FAMILY_traffic,
	[FUNCTION_traffic_car_update] = OBJECT_FAMILY_traffic,
	[FUNCTION_traffic_follower_update] = OBJECT_FAMILY_traffic_follower,
	[FUNCTION_pulled_vehicle_update] = OBJECT_FAMILY_pulled_vehicle,
	[FUNCTION_traffic_stopping_car_update] = OBJECT_FAMILY_traffic,
	[FUNCTION_traffic_figure_start_team] = OBJECT_FAMILY_traffic,
	[FUNCTION_traffic_figure_update] = OBJECT_FAMILY_traffic,
	[FUNCTION_race_car_occupant_update] = OBJECT_FAMILY_race_car_occupant,
	[FUNCTION_rider_gesture_update] = OBJECT_FAMILY_rider_gesture,
	[FUNCTION_race_opening_update] = OBJECT_FAMILY_race_opening,
	[FUNCTION_stage_end_sounds_update] = OBJECT_FAMILY_stage_end_sounds,
	[FUNCTION_race_car_start_ending] = OBJECT_FAMILY_race_car,
	[FUNCTION_goal_actor_car_start] = OBJECT_FAMILY_goal_actor,
	[FUNCTION_goal_actor_driver_start] = OBJECT_FAMILY_goal_actor,
	[FUNCTION_goal_actor_passenger_start] = OBJECT_FAMILY_goal_actor,
	[FUNCTION_goal_actor_start] = OBJECT_FAMILY_goal_actor,
	[FUNCTION_goal_actor_run] = OBJECT_FAMILY_goal_actor,
	[FUNCTION_road_surface_update] = OBJECT_FAMILY_road_surface,
	[FUNCTION_road_tiles_change_update] = OBJECT_FAMILY_road_tiles_change,
	[FUNCTION_race_background_update] = OBJECT_FAMILY_race_background,
	[FUNCTION_race_background_lower_animation_wait] = OBJECT_FAMILY_race_background_lower_animation,
	[FUNCTION_race_background_lower_animation_cycle] = OBJECT_FAMILY_race_background_lower_animation,
	[FUNCTION_race_background_upper_animation_wait] = OBJECT_FAMILY_race_background_upper_animation,
	[FUNCTION_race_background_upper_animation_cycle] = OBJECT_FAMILY_race_background_upper_animation,
	[FUNCTION_palette_cycle_update] = OBJECT_FAMILY_palette_cycle,
	[FUNCTION_sunset_fade_start] = OBJECT_FAMILY_sunset_fade,
	[FUNCTION_sunset_fade_wait] = OBJECT_FAMILY_sunset_fade,
	[FUNCTION_backdrop_far_update] = OBJECT_FAMILY_backdrop,
	[FUNCTION_backdrop_near_start] = OBJECT_FAMILY_backdrop,
	[FUNCTION_backdrop_near_update] = OBJECT_FAMILY_backdrop,
	[FUNCTION_backdrop_landmark_start] = OBJECT_FAMILY_backdrop_landmark,
	[FUNCTION_backdrop_landmark_update] = OBJECT_FAMILY_backdrop_landmark,
	[FUNCTION_backdrop_flashing_update] = OBJECT_FAMILY_backdrop_flashing,
	[FUNCTION_backdrop_translucent_start] = OBJECT_FAMILY_backdrop_translucent,
	[FUNCTION_backdrop_translucent_update] = OBJECT_FAMILY_backdrop_translucent,
	[FUNCTION_race_background_fade_watch_update] = OBJECT_FAMILY_race_background_fade_watch,
	[FUNCTION_palette_fade_prepare] = OBJECT_FAMILY_palette_fade,
	[FUNCTION_palette_fade_step] = OBJECT_FAMILY_palette_fade,
	[FUNCTION_lcd_race_info_start] = OBJECT_FAMILY_lcd_race_info,
	[FUNCTION_lcd_race_info_update] = OBJECT_FAMILY_lcd_race_info,
	[FUNCTION_lcd_race_info_finish] = OBJECT_FAMILY_lcd_race_info,
	[FUNCTION_lcd_race_info_paused] = OBJECT_FAMILY_lcd_race_info,
	[FUNCTION_car_radio_start] = OBJECT_FAMILY_car_radio,
	[FUNCTION_car_radio_wait_start] = OBJECT_FAMILY_car_radio,
	[FUNCTION_car_radio_read_buttons] = OBJECT_FAMILY_car_radio,
	[FUNCTION_car_radio_update] = OBJECT_FAMILY_car_radio,
	[FUNCTION_car_radio_dj_leader] = OBJECT_FAMILY_car_radio,
	[FUNCTION_car_radio_dj_own_car] = OBJECT_FAMILY_car_radio,
	[FUNCTION_car_radio_dj_remark_2a] = OBJECT_FAMILY_car_radio,
	[FUNCTION_car_radio_dj_remark_2b] = OBJECT_FAMILY_car_radio,
	[FUNCTION_car_radio_dj_remark_2d] = OBJECT_FAMILY_car_radio,
	[FUNCTION_car_radio_dj_remark_2f] = OBJECT_FAMILY_car_radio,
	[FUNCTION_car_radio_dj_remark_2c] = OBJECT_FAMILY_car_radio,
	[FUNCTION_song_title_show] = OBJECT_FAMILY_song_title,
	[FUNCTION_title_screen_update] = OBJECT_FAMILY_title_screen,
	[FUNCTION_title_car_driver_update] = OBJECT_FAMILY_title_car_driver,
	[FUNCTION_title_car_passenger_update] = OBJECT_FAMILY_title_car_passenger,
	[FUNCTION_title_logo_update] = OBJECT_FAMILY_title_logo,
	[FUNCTION_title_logo_copy_update] = OBJECT_FAMILY_title_logo_copy,
	[FUNCTION_coin_prompt_message_update] = OBJECT_FAMILY_coin_prompt_message,
	[FUNCTION_demo_captions_run] = OBJECT_FAMILY_demo_captions,
	[FUNCTION_demo_captions_head_to_head] = OBJECT_FAMILY_demo_captions,
	[FUNCTION_demo_captions_checkpoint] = OBJECT_FAMILY_demo_captions,
	[FUNCTION_demo_captions_music_select] = OBJECT_FAMILY_demo_captions,
};

/* the address the original holds for a pointer into the program's data, 'bias' bytes into the record it
   points at (0 for none) */
static uint32_t rom_address(const void *pointer, uint32_t bias)
{
	return pointer == NULL ? 0u : address_of(pointer) + bias;
}

/* the pointer for such an address: the record 'bias' bytes before it (none for 0) */
static const void *rom_place(uint32_t address, uint32_t bias)
{
	return address == 0u ? NULL : rom_pointer(address - bias);
}

/* a link to a record of a kind the loader makes native records of (memory.ROM_LINK_RECORDS, rom_view):
   the record at the address, 'bias' bytes before it; none for 0 or where no such record is */
static const void *rom_view_link(unsigned kind, uint32_t address, uint32_t bias)
{
	return address == 0u ? NULL : rom_view(kind, address - bias);
}

/* a record's or an object's link into the state (memory.RAM_FIELDS): the pointer for an exact address
   of the work RAM's state; none for 0 or for any other value */
static void *ram_link(uint32_t address)
{
	void *pointer = NULL;

	if ((address >> 20 & 0xFu) != 2u)    /* (the work RAM's, as place_if_any tells it) */
		return NULL;
	pointer = ram(address);
	return address_of(pointer) == address ? pointer : NULL;
}

/* the address for such a link: the pointer's; for none, what the bytes hold */
static uint32_t ram_link_address(const void *pointer, uint32_t held)
{
	return pointer != NULL || ram_link(held) != NULL ? address_of(pointer) : held;
}

/* a variable's pointer into an array of the board's areas (a number of memory.ROM_MIXED's): the value
   at an address inside the array; none for any other */
static void *board_array_link(uint32_t address, void *array, size_t bytes)
{
	const uint32_t offset = address - address_of(array);

	return address != 0u && offset < bytes ? (uint8_t *)array + offset : NULL;
}

/* the object of the state's that starts at 'address', or none (a field that holds the low half
   of an object's address or a number, memory.STATE_LOW_MIXED) */
static struct object *object_starting(uint32_t address)
{
	const uintptr_t at = (uintptr_t)ram_link(address);

	if (at == (uintptr_t)&game->object_area_1.spare_object)
		return (struct object *)at;
	if (at - (uintptr_t)game->object_area_1.objects < sizeof game->object_area_1.objects && (at - (uintptr_t)game->object_area_1.objects) % sizeof (struct object) == 0u)
		return (struct object *)at;
	if (at == (uintptr_t)&game->object_area_2.spare_object)
		return (struct object *)at;
	if (at - (uintptr_t)game->object_area_2.objects < sizeof game->object_area_2.objects && (at - (uintptr_t)game->object_area_2.objects) % sizeof (struct object) == 0u)
		return (struct object *)at;
	return NULL;
}

/* the link of a slot that holds links to two kinds (memory.ROM_ALIASES), by the kind of the moment:
   the pointer the address stands for; none where there is no such record or data, or only by another
   address, so that the projection leaves such bytes as they are */
static const void *rom_exact_link(unsigned kind, uint32_t address)
{
	const void *pointer = kind == ROM_RECORD_NONE ? rom_pointer_if_any(address) : rom_view(kind, address);

	return pointer != NULL && address_of(pointer) == address ? pointer : NULL;
}

/* the stop for a place no host part is for: the board's, for an address outside its memories */
static GAME_NORETURN void host_outside(const void *place)
{
	board_outside(address_of(place));
}

/* the address of the 64 KB page an object is in: where the low halves of the links it keeps point
   (memory.STATE_PAIR_LINKS) */
static uint32_t object_page(const struct object *object)
{
	return address_of(object) & 0xFFFF0000u;
}

/* an entry of an object's list of native records of one 32-bit value (memory.WORD_RECORD_ARRAYS): the original's
   value, the link's address with the byte on top; 0xFFFFFFFF for no link and FF on top (a closing entry); for
   no link and 0, what the bytes hold (an entry the code has not written) */
static uint32_t word_record_value(const void *link, uint32_t top, uint32_t held)
{
	if (link != NULL)
		return address_of(link) | top << 24;
	return top == 0xFFu ? 0xFFFFFFFFu : held;
}

/* and back: the link for an address of the program's data in the low 24 bits; none for 0xFFFFFFFF and any other
   value */
static const void *word_record_link(uint32_t value)
{
	return value == 0xFFFFFFFFu || (value & 0xFFFFFFu) == 0u ? NULL : rom_pointer_if_any(value & 0xFFFFFFu);
}

/* its byte on top: the value's, for a link or 0xFFFFFFFF; 0 for anything else (what the bytes hold comes back) */
static uint8_t word_record_top(uint32_t value)
{
	return value == 0xFFFFFFFFu || word_record_link(value) != NULL ? value >> 24 : 0u;
}

/* the family of an object's handler (OBJECT_FAMILY_NONE for a number that is no function's) */
static unsigned object_family(const struct object *object)
{
	return object->handler < FUNCTION_COUNT ? function_families[object->handler] : OBJECT_FAMILY_NONE;
}

/* an object's ROM fields into its bytes, by its handler's family: the addresses the original holds there */
static void object_project(struct object *object, const union object_host *host)
{
	switch (object_family(object))
	{
	case OBJECT_FAMILY_aurora:
		if (host->aurora.animation_list != NULL)
			object->aurora.animation_list = rom_address(host->aurora.animation_list, 0u);
		break;
	case OBJECT_FAMILY_automatic_panel:
		object->automatic_panel.choice = ram_link_address(host->automatic_panel.choice, object->automatic_panel.choice);
		object->automatic_panel.palette_list = rom_address(host->automatic_panel.palette_list, 0u);
		break;
	case OBJECT_FAMILY_backdrop:
		object->backdrop.data = rom_address(host->backdrop.data, 0u);
		break;
	case OBJECT_FAMILY_backdrop_flashing:
		object->backdrop_flashing.data = rom_address(host->backdrop_flashing.data, 0u);
		break;
	case OBJECT_FAMILY_backdrop_landmark:
		object->backdrop_landmark.data = rom_address(host->backdrop_landmark.data, 0u);
		break;
	case OBJECT_FAMILY_backdrop_translucent:
		object->backdrop_translucent.data = rom_address(host->backdrop_translucent.data, 0u);
		break;
	case OBJECT_FAMILY_branch_arrow:
		object->branch_arrow.palette_list = rom_address(host->branch_arrow.palette_list, 0u);
		break;
	case OBJECT_FAMILY_car_attendant:
		object->car_attendant.car_select = ram_link_address(host->car_attendant.car_select, object->car_attendant.car_select);
		break;
	case OBJECT_FAMILY_car_caption:
		object->car_caption.car_select = ram_link_address(host->car_caption.car_select, object->car_caption.car_select);
		break;
	case OBJECT_FAMILY_car_gears_caption:
		object->car_gears_caption.car_select = ram_link_address(host->car_gears_caption.car_select, object->car_gears_caption.car_select);
		break;
	case OBJECT_FAMILY_car_name_letter:
		object->car_name_letter.palette_list = rom_address(host->car_name_letter.palette_list, 0u);
		break;
	case OBJECT_FAMILY_car_presentation:
		object->car_presentation.staff_credits_code = ram_link_address(host->car_presentation.staff_credits_code, object->car_presentation.staff_credits_code);
		break;
	case OBJECT_FAMILY_car_radio:
		object->car_radio.title = ram_link_address(host->car_radio.title, object->car_radio.title);
		object->car_radio.remark_list = rom_address(host->car_radio.remark_list, 0u);
		break;
	case OBJECT_FAMILY_car_select:
		object->car_select.scroll_x_address = ram_link_address(host->car_select.scroll_x_address, object->car_select.scroll_x_address);
		object->car_select.scroll_y_address = ram_link_address(host->car_select.scroll_y_address, object->car_select.scroll_y_address);
		object->car_select.rowscroll_address = ram_link_address(host->car_select.rowscroll_address, object->car_select.rowscroll_address);
		object->car_select.rowselect_address = ram_link_address(host->car_select.rowselect_address, object->car_select.rowselect_address);
		object->car_select.second_scroll_x_address = ram_link_address(host->car_select.second_scroll_x_address, object->car_select.second_scroll_x_address);
		object->car_select.second_scroll_y_address = ram_link_address(host->car_select.second_scroll_y_address, object->car_select.second_scroll_y_address);
		break;
	case OBJECT_FAMILY_car_select_entries:
		object->car_select_entries.car_select = ram_link_address(host->car_select_entries.car_select, object->car_select_entries.car_select);
		object->car_select_entries.race_order = ram_link_address(host->car_select_entries.race_order, object->car_select_entries.race_order);
		for (size_t index = 0; index < 0x8; index++)
			object->car_select_entries.car_flags[index] = ram_link_address(host->car_select_entries.car_flags[index], object->car_select_entries.car_flags[index]);
		break;
	case OBJECT_FAMILY_checkpoint_board:
		object->checkpoint_board.passing_order = ram_link_address(host->checkpoint_board.passing_order, object->checkpoint_board.passing_order);
		object->checkpoint_board.checkpoint_count = ram_link_address(host->checkpoint_board.checkpoint_count, object->checkpoint_board.checkpoint_count);
		break;
	case OBJECT_FAMILY_choice_flag:
		object->choice_flag.entries = ram_link_address(host->choice_flag.entries, object->choice_flag.entries);
		object->choice_flag.top_flag = ram_link_address(host->choice_flag.top_flag, object->choice_flag.top_flag);
		break;
	case OBJECT_FAMILY_choice_flag_number:
		object->choice_flag_number.flag = ram_link_address(host->choice_flag_number.flag, object->choice_flag_number.flag);
		break;
	case OBJECT_FAMILY_coin_prompt_message:
		object->coin_prompt_message.prompt = ram_link_address(host->coin_prompt_message.prompt, object->coin_prompt_message.prompt);
		break;
	case OBJECT_FAMILY_crest_clip:
		object->crest_clip.clip_entry = ram_link_address(host->crest_clip.clip_entry, object->crest_clip.clip_entry);
		break;
	case OBJECT_FAMILY_demo_captions:
		object->demo_captions.timeline = rom_address(host->demo_captions.timeline, 0u);
		break;
	case OBJECT_FAMILY_draw_object_command:
		object->draw_object_command.entry = ram_link_address(host->draw_object_command.entry, object->draw_object_command.entry);
		break;
	case OBJECT_FAMILY_entry_countdown:
		object->entry_countdown.car_ring = ram_link_address(host->entry_countdown.car_ring, object->entry_countdown.car_ring);
		break;
	case OBJECT_FAMILY_flagman:
		object->flagman.record = rom_address(host->flagman.record, 0u);
		break;
	case OBJECT_FAMILY_flashing_scenery:
		if (host->flashing_scenery.palette_cycle != NULL)
			object->flashing_scenery.palette_cycle = rom_address(host->flashing_scenery.palette_cycle, 0u);
		object->flashing_scenery.hit_box = rom_address(host->flashing_scenery.hit_box, 0u);
		break;
	case OBJECT_FAMILY_goal_actor:
		object->goal_actor.scene = ram_link_address(host->goal_actor.scene, object->goal_actor.scene);
		object->goal_actor.script = rom_address(host->goal_actor.script, 0u);
		object->goal_actor.step = rom_address(host->goal_actor.step, 0u);
		break;
	case OBJECT_FAMILY_goal_parade:
		object->goal_parade.record = rom_address(host->goal_parade.record, 0u);
		break;
	case OBJECT_FAMILY_kangaroo:
		object->kangaroo.record = rom_address(host->kangaroo.record, 0u);
		break;
	case OBJECT_FAMILY_lcd_race_info:
		object->lcd_race_info.order_list = ram_link_address(host->lcd_race_info.order_list, object->lcd_race_info.order_list);
		break;
	case OBJECT_FAMILY_manual_panel:
		object->manual_panel.choice = ram_link_address(host->manual_panel.choice, object->manual_panel.choice);
		object->manual_panel.palette_list = rom_address(host->manual_panel.palette_list, 0u);
		break;
	case OBJECT_FAMILY_moving_scenery:
		object->moving_scenery.record = rom_address(host->moving_scenery.record, 0u);
		break;
	case OBJECT_FAMILY_name_entry_lcd:
		object->name_entry_lcd.name_entry = ram_link_address(host->name_entry_lcd.name_entry, object->name_entry_lcd.name_entry);
		break;
	case OBJECT_FAMILY_name_entry_letter:
		object->name_entry_letter.name_entry = ram_link_address(host->name_entry_letter.name_entry, object->name_entry_letter.name_entry);
		break;
	case OBJECT_FAMILY_palette_cycle:
		object->palette_cycle.palette_list = rom_address(host->palette_cycle.palette_list, 0u);
		object->palette_cycle.data = rom_address(host->palette_cycle.data, 0u);
		break;
	case OBJECT_FAMILY_palette_fade:
		object->palette_fade.from = rom_address(host->palette_fade.from, 0u);
		object->palette_fade.to = rom_address(host->palette_fade.to, 0u);
		object->palette_fade.colour_place = ram_link_address(host->palette_fade.colour_place, object->palette_fade.colour_place);
		object->palette_fade.difference_place = ram_link_address(host->palette_fade.difference_place, object->palette_fade.difference_place);
		object->palette_fade.upload_length = host->palette_fade.upload.list.length;
		object->palette_fade.upload_length_high = host->palette_fade.upload.list.length_high;
		object->palette_fade.upload_colours = ram_link_address(host->palette_fade.upload.entry.colours, object->palette_fade.upload_colours);
		object->palette_fade.palette_offset = host->palette_fade.upload.entry.place;
		object->palette_fade.blocks = host->palette_fade.upload.entry.blocks;
		break;
	case OBJECT_FAMILY_place_count:
		object->place_count.number = ram_link_address(host->place_count.number, object->place_count.number);
		break;
	case OBJECT_FAMILY_player_car:
		if (host->player_car.hit_other != NULL)
			object->player_car.hit_other = LOW_LINK(host->player_car.hit_other);
		break;
	case OBJECT_FAMILY_pulled_vehicle:
		object->pulled_vehicle.leader = ram_link_address(host->pulled_vehicle.leader, object->pulled_vehicle.leader);
		object->pulled_vehicle.record = rom_address(host->pulled_vehicle.record, 0u);
		object->pulled_vehicle.hit_box = rom_address(host->pulled_vehicle.hit_box, 0u);
		break;
	case OBJECT_FAMILY_race_background:
		object->race_background.scroll_x_address = ram_link_address(host->race_background.scroll_x_address, object->race_background.scroll_x_address);
		object->race_background.scroll_y_address = ram_link_address(host->race_background.scroll_y_address, object->race_background.scroll_y_address);
		object->race_background.page_word_address = ram_link_address(host->race_background.page_word_address, object->race_background.page_word_address);
		object->race_background.tile_bank_address = ram_link_address(host->race_background.tile_bank_address, object->race_background.tile_bank_address);
		object->race_background.next_page_words = rom_address(host->race_background.next_page_words, 0u);
		for (size_t index = 0; index < 0xA; index++)
			object->race_background.page_list[index] = word_record_value(host->race_background.page_list[index].packed, host->race_background.page_list[index].page, object->race_background.page_list[index]);
		break;
	case OBJECT_FAMILY_race_background_fade_watch:
		object->race_background_fade_watch.background = ram_link_address(host->race_background_fade_watch.background, object->race_background_fade_watch.background);
		for (size_t index = 0; index < 0xA && index < object->race_background_fade_watch.count; index++)
			object->race_background_fade_watch.fades[index] = ram_link_address(host->race_background_fade_watch.fades[index], object->race_background_fade_watch.fades[index]);
		break;
	case OBJECT_FAMILY_race_background_lower_animation:
		object->race_background_lower_animation.page_word_address = ram_link_address(host->race_background_lower_animation.page_word_address, object->race_background_lower_animation.page_word_address);
		break;
	case OBJECT_FAMILY_race_background_upper_animation:
		object->race_background_upper_animation.page_word_address = ram_link_address(host->race_background_upper_animation.page_word_address, object->race_background_upper_animation.page_word_address);
		break;
	case OBJECT_FAMILY_race_car:
		object->race_car.record = ram_link_address(host->race_car.record, object->race_car.record);
		object->race_car.riders[0].seat_places = rom_address(host->race_car.riders[0].seat_places, 0u);
		object->race_car.riders[1].seat_places = rom_address(host->race_car.riders[1].seat_places, 0u);
		object->race_car.sprays[0].kind_animations = rom_address(host->race_car.sprays[0].kind_animations, 0u);
		object->race_car.sprays[0].wheel_places = rom_address(host->race_car.sprays[0].wheel_places, 0u);
		object->race_car.sprays[0].effect = ram_link_address(host->race_car.sprays[0].effect, object->race_car.sprays[0].effect);
		object->race_car.sprays[1].kind_animations = rom_address(host->race_car.sprays[1].kind_animations, 0u);
		object->race_car.sprays[1].wheel_places = rom_address(host->race_car.sprays[1].wheel_places, 0u);
		object->race_car.sprays[1].effect = ram_link_address(host->race_car.sprays[1].effect, object->race_car.sprays[1].effect);
		break;
	case OBJECT_FAMILY_race_car_occupant:
		object->race_car_occupant.car = LOW_LINK(host->race_car_occupant.car);
		break;
	case OBJECT_FAMILY_race_opening:
		object->race_opening.sound_list = rom_address(host->race_opening.sound_list, 1u);
		break;
	case OBJECT_FAMILY_ranking_background:
		object->ranking_background.ranking = ram_link_address(host->ranking_background.ranking, object->ranking_background.ranking);
		object->ranking_background.tile_bank_address = ram_link_address(host->ranking_background.tile_bank_address, object->ranking_background.tile_bank_address);
		object->ranking_background.pages_address = ram_link_address(host->ranking_background.pages_address, object->ranking_background.pages_address);
		object->ranking_background.scroll_x_address = ram_link_address(host->ranking_background.scroll_x_address, object->ranking_background.scroll_x_address);
		object->ranking_background.scroll_y_address = ram_link_address(host->ranking_background.scroll_y_address, object->ranking_background.scroll_y_address);
		object->ranking_background.zoom_x_address = ram_link_address(host->ranking_background.zoom_x_address, object->ranking_background.zoom_x_address);
		object->ranking_background.zoom_y_address = ram_link_address(host->ranking_background.zoom_y_address, object->ranking_background.zoom_y_address);
		object->ranking_background.zoom_center_x_address = ram_link_address(host->ranking_background.zoom_center_x_address, object->ranking_background.zoom_center_x_address);
		object->ranking_background.zoom_center_y_address = ram_link_address(host->ranking_background.zoom_center_y_address, object->ranking_background.zoom_center_y_address);
		object->ranking_background.cleared_scroll_x_address = ram_link_address(host->ranking_background.cleared_scroll_x_address, object->ranking_background.cleared_scroll_x_address);
		object->ranking_background.cleared_scroll_y_address = ram_link_address(host->ranking_background.cleared_scroll_y_address, object->ranking_background.cleared_scroll_y_address);
		object->ranking_background.second_scroll_x_address = ram_link_address(host->ranking_background.second_scroll_x_address, object->ranking_background.second_scroll_x_address);
		object->ranking_background.second_scroll_y_address = ram_link_address(host->ranking_background.second_scroll_y_address, object->ranking_background.second_scroll_y_address);
		for (size_t index = 0; index < 0x5; index++)
			object->ranking_background.page_list[index] = word_record_value(host->ranking_background.page_list[index].packed, host->ranking_background.page_list[index].page, object->ranking_background.page_list[index]);
		break;
	case OBJECT_FAMILY_ranking_course_banner:
		object->ranking_course_banner.ranking = ram_link_address(host->ranking_course_banner.ranking, object->ranking_course_banner.ranking);
		break;
	case OBJECT_FAMILY_ranking_record_character:
		object->ranking_record_character.ranking_record = ram_link_address(host->ranking_record_character.ranking_record, object->ranking_record_character.ranking_record);
		break;
	case OBJECT_FAMILY_rider_gesture:
		object->rider_gesture.car = LOW_LINK(host->rider_gesture.car);
		break;
	case OBJECT_FAMILY_road_crosser:
		object->road_crosser.record = rom_address(host->road_crosser.record, 0u);
		break;
	case OBJECT_FAMILY_road_object_stream:
		object->road_object_stream.stream = rom_address(host->road_object_stream.stream, 0u);
		break;
	case OBJECT_FAMILY_road_row:
		object->road_row.record = rom_address(host->road_row.record, 0u);
		object->road_row.hit_box = rom_address(host->road_row.hit_box, 0u);
		break;
	case OBJECT_FAMILY_road_surface:
		object->road_surface.page_register = ram_link_address(host->road_surface.page_register, object->road_surface.page_register);
		object->road_surface.line_scroll_table = ram_link_address(host->road_surface.line_scroll_table, object->road_surface.line_scroll_table);
		object->road_surface.line_select_table = ram_link_address(host->road_surface.line_select_table, object->road_surface.line_select_table);
		object->road_surface.skipped_scroll_place = ram_link_address(host->road_surface.skipped_scroll_place, object->road_surface.skipped_scroll_place);
		object->road_surface.skipped_select_place = ram_link_address(host->road_surface.skipped_select_place, object->road_surface.skipped_select_place);
		break;
	case OBJECT_FAMILY_road_tiles_change:
		object->road_tiles_change.road = ram_link_address(host->road_tiles_change.road, object->road_tiles_change.road);
		object->road_tiles_change.data = rom_address(host->road_tiles_change.data, 0u);
		object->road_tiles_change.flag = ram_link_address(host->road_tiles_change.flag, object->road_tiles_change.flag);
		break;
	case OBJECT_FAMILY_route_map:
		object->route_map.pages_address = ram_link_address(host->route_map.pages_address, object->route_map.pages_address);
		object->route_map.scroll_x_address = ram_link_address(host->route_map.scroll_x_address, object->route_map.scroll_x_address);
		object->route_map.scroll_y_address = ram_link_address(host->route_map.scroll_y_address, object->route_map.scroll_y_address);
		object->route_map.zoom_x_address = ram_link_address(host->route_map.zoom_x_address, object->route_map.zoom_x_address);
		object->route_map.zoom_y_address = ram_link_address(host->route_map.zoom_y_address, object->route_map.zoom_y_address);
		object->route_map.zoom_center_x_address = ram_link_address(host->route_map.zoom_center_x_address, object->route_map.zoom_center_x_address);
		object->route_map.zoom_center_y_address = ram_link_address(host->route_map.zoom_center_y_address, object->route_map.zoom_center_y_address);
		object->route_map.register_scroll_x_address = ram_link_address(host->route_map.register_scroll_x_address, object->route_map.register_scroll_x_address);
		object->route_map.register_scroll_y_address = ram_link_address(host->route_map.register_scroll_y_address, object->route_map.register_scroll_y_address);
		object->route_map.tile_bank_address = ram_link_address(host->route_map.tile_bank_address, object->route_map.tile_bank_address);
		object->route_map.second_pages_address = ram_link_address(host->route_map.second_pages_address, object->route_map.second_pages_address);
		object->route_map.second_scroll_x_address = ram_link_address(host->route_map.second_scroll_x_address, object->route_map.second_scroll_x_address);
		object->route_map.second_scroll_y_address = ram_link_address(host->route_map.second_scroll_y_address, object->route_map.second_scroll_y_address);
		object->route_map.second_register_scroll_x_address = ram_link_address(host->route_map.second_register_scroll_x_address, object->route_map.second_register_scroll_x_address);
		object->route_map.second_register_scroll_y_address = ram_link_address(host->route_map.second_register_scroll_y_address, object->route_map.second_register_scroll_y_address);
		object->route_map.second_tile_bank_address = ram_link_address(host->route_map.second_tile_bank_address, object->route_map.second_tile_bank_address);
		break;
	case OBJECT_FAMILY_route_map_car:
		object->route_map_car.route_map = ram_link_address(host->route_map_car.route_map, object->route_map_car.route_map);
		break;
	case OBJECT_FAMILY_route_map_checkpoint:
		object->route_map_checkpoint.leg = ram_link_address(host->route_map_checkpoint.leg, object->route_map_checkpoint.leg);
		break;
	case OBJECT_FAMILY_route_map_landmark:
		object->route_map_landmark.route_map = ram_link_address(host->route_map_landmark.route_map, object->route_map_landmark.route_map);
		break;
	case OBJECT_FAMILY_route_map_leg:
		object->route_map_leg.map = ram_link_address(host->route_map_leg.map, object->route_map_leg.map);
		break;
	case OBJECT_FAMILY_route_map_leg_car:
		object->route_map_leg_car.leg = ram_link_address(host->route_map_leg_car.leg, object->route_map_leg_car.leg);
		break;
	case OBJECT_FAMILY_route_map_sign:
		object->route_map_sign.route_map = ram_link_address(host->route_map_sign.route_map, object->route_map_sign.route_map);
		break;
	case OBJECT_FAMILY_santa_sleigh:
		object->santa_sleigh.record = rom_address(host->santa_sleigh.record, 0u);
		break;
	case OBJECT_FAMILY_select_car_heading:
		object->select_car_heading.car_select = ram_link_address(host->select_car_heading.car_select, object->select_car_heading.car_select);
		break;
	case OBJECT_FAMILY_select_instruction:
		object->select_instruction.car_select = ram_link_address(host->select_instruction.car_select, object->select_instruction.car_select);
		break;
	case OBJECT_FAMILY_shift_up_hint:
		object->shift_up_hint.indicator = ram_link_address(host->shift_up_hint.indicator, object->shift_up_hint.indicator);
		break;
	case OBJECT_FAMILY_song_title:
		if (host->song_title.text != NULL)
			object->song_title.text = rom_address(host->song_title.text, 0u);
		break;
	case OBJECT_FAMILY_sounding_scenery:
		object->sounding_scenery.record = rom_address(host->sounding_scenery.record, 0u);
		object->sounding_scenery.sound_entry = rom_address(host->sounding_scenery.sound_entry, 0u);
		break;
	case OBJECT_FAMILY_stacked_choice_flag:
		object->stacked_choice_flag.below = ram_link_address(host->stacked_choice_flag.below, object->stacked_choice_flag.below);
		break;
	case OBJECT_FAMILY_staff_credits_code:
		object->staff_credits_code.presentation = ram_link_address(host->staff_credits_code.presentation, object->staff_credits_code.presentation);
		object->staff_credits_code.code_place = rom_address(host->staff_credits_code.code_place, 0u);
		break;
	case OBJECT_FAMILY_stage_end_sounds:
		object->stage_end_sounds.sound_list = rom_address(host->stage_end_sounds.sound_list, 1u);
		break;
	case OBJECT_FAMILY_stage_result_line:
		object->stage_result_line.place_address = ram_link_address(host->stage_result_line.place_address, object->stage_result_line.place_address);
		break;
	case OBJECT_FAMILY_start_balloon:
		object->start_balloon.record = rom_address(host->start_balloon.record, 0u);
		break;
	case OBJECT_FAMILY_start_flagman:
		object->start_flagman.record = rom_address(host->start_flagman.record, 0u);
		break;
	case OBJECT_FAMILY_start_gate:
		object->start_gate.record = rom_address(host->start_gate.record, 0u);
		object->start_gate.hit_box = rom_address(host->start_gate.hit_box, 0u);
		break;
	case OBJECT_FAMILY_step_palette:
		object->step_palette.palette_list = rom_address(host->step_palette.palette_list, 0u);
		break;
	case OBJECT_FAMILY_sunset_fade:
		object->sunset_fade.data = rom_address(host->sunset_fade.data, 0u);
		for (size_t index = 0; index < 0x8 && index < object->sunset_fade.count; index++)
			object->sunset_fade.fades[index] = ram_link_address(host->sunset_fade.fades[index], object->sunset_fade.fades[index]);
		if (object->handler == FUNCTION_sunset_fade_wait && object->sunset_fade.count > 0x8u)
			object->sunset_fade.fade_list = ram_link_address(host->sunset_fade.fades[0x8], object->sunset_fade.fade_list);
		break;
	case OBJECT_FAMILY_swooping_helicopter:
		object->swooping_helicopter.record = rom_address(host->swooping_helicopter.record, 0u);
		break;
	case OBJECT_FAMILY_title_car_driver:
		object->title_car_driver.car = ram_link_address(host->title_car_driver.car, object->title_car_driver.car);
		break;
	case OBJECT_FAMILY_title_car_passenger:
		object->title_car_passenger.car = ram_link_address(host->title_car_passenger.car, object->title_car_passenger.car);
		break;
	case OBJECT_FAMILY_title_logo:
		object->title_logo.palette_list = rom_address(host->title_logo.palette_list, 0u);
		break;
	case OBJECT_FAMILY_title_logo_copy:
		object->title_logo_copy.palette_list = rom_address(host->title_logo_copy.palette_list, 0u);
		break;
	case OBJECT_FAMILY_title_rider:
		object->title_rider.car = ram_link_address(host->title_rider.car, object->title_rider.car);
		break;
	case OBJECT_FAMILY_title_screen:
		object->title_screen.wave_times = rom_address(host->title_screen.wave_times, 0u);
		object->title_screen.tile_bank_address = ram_link_address(host->title_screen.tile_bank_address, object->title_screen.tile_bank_address);
		object->title_screen.pages_address = ram_link_address(host->title_screen.pages_address, object->title_screen.pages_address);
		object->title_screen.scroll_x_address = ram_link_address(host->title_screen.scroll_x_address, object->title_screen.scroll_x_address);
		object->title_screen.scroll_y_address = ram_link_address(host->title_screen.scroll_y_address, object->title_screen.scroll_y_address);
		object->title_screen.second_tile_bank_address = ram_link_address(host->title_screen.second_tile_bank_address, object->title_screen.second_tile_bank_address);
		object->title_screen.second_pages_address = ram_link_address(host->title_screen.second_pages_address, object->title_screen.second_pages_address);
		object->title_screen.second_scroll_x_address = ram_link_address(host->title_screen.second_scroll_x_address, object->title_screen.second_scroll_x_address);
		object->title_screen.second_scroll_y_address = ram_link_address(host->title_screen.second_scroll_y_address, object->title_screen.second_scroll_y_address);
		break;
	case OBJECT_FAMILY_traffic:
		object->traffic.leader = ram_link_address(host->traffic.leader, object->traffic.leader);
		if (host->traffic.record != NULL)
			object->traffic.record = rom_address(host->traffic.record, 0u);
		object->traffic.hit_box = rom_address(host->traffic.hit_box, 0u);
		break;
	case OBJECT_FAMILY_traffic_follower:
		object->traffic_follower.leader = ram_link_address(host->traffic_follower.leader, object->traffic_follower.leader);
		object->traffic_follower.record = rom_address(host->traffic_follower.record, 0u);
		object->traffic_follower.hit_box = rom_address(host->traffic_follower.hit_box, 0u);
		break;
	case OBJECT_FAMILY_traffic_spawner:
		object->traffic_spawner.list = rom_address(host->traffic_spawner.list, 0u);
		break;
	case OBJECT_FAMILY_transmission_choice:
		object->transmission_choice.car_select = ram_link_address(host->transmission_choice.car_select, object->transmission_choice.car_select);
		break;
	case OBJECT_FAMILY_transmission_label:
		object->transmission_label.panel = ram_link_address(host->transmission_label.panel, object->transmission_label.panel);
		break;
	case OBJECT_FAMILY_turntable_car:
		object->turntable_car.car_select = ram_link_address(host->turntable_car.car_select, object->turntable_car.car_select);
		break;
	case OBJECT_FAMILY_turntable_scenery:
		object->turntable_scenery.car_select = ram_link_address(host->turntable_scenery.car_select, object->turntable_scenery.car_select);
		object->turntable_scenery.item_list = rom_address(host->turntable_scenery.item_list, 0u);
		for (size_t index = 0; index < 0x20; index++)
			if (host->turntable_scenery.previous_places[index] != NULL)
				object->turntable_scenery.item_places[2u * index] = LOW_LINK(host->turntable_scenery.previous_places[index]);
		break;
	case OBJECT_FAMILY_waiting_banner:
		object->waiting_banner.car_select = ram_link_address(host->waiting_banner.car_select, object->waiting_banner.car_select);
		break;
	case OBJECT_FAMILY_welcome_letter:
		object->welcome_letter.palette_list = rom_address(host->welcome_letter.palette_list, 0u);
		break;
	default:
		break;
	}
}

/* and back: the pointers of its family's fields from its bytes, every other slot none (an object started
   again by its bytes keeps nothing of the one before) */
static void object_unproject(const struct object *object, union object_host *host)
{
	memset(host, 0, sizeof *host);
	host->previous_place = ram_link(object->previous_place);
	switch (object_family(object))
	{
	case OBJECT_FAMILY_aurora:
		if (object->state == 0u)
			host->aurora.record = rom_exact_link(ROM_RECORD_aurora_record, object->aurora.animation_list);
		else
			host->aurora.animation_list = rom_exact_link(ROM_RECORD_NONE, object->aurora.animation_list);
		break;
	case OBJECT_FAMILY_automatic_panel:
		host->automatic_panel.choice = ram_link(object->automatic_panel.choice);
		host->automatic_panel.palette_list = rom_place(object->automatic_panel.palette_list, 0u);
		break;
	case OBJECT_FAMILY_backdrop:
		host->backdrop.data = rom_place(object->backdrop.data, 0u);
		break;
	case OBJECT_FAMILY_backdrop_flashing:
		host->backdrop_flashing.data = rom_place(object->backdrop_flashing.data, 0u);
		break;
	case OBJECT_FAMILY_backdrop_landmark:
		host->backdrop_landmark.data = rom_place(object->backdrop_landmark.data, 0u);
		break;
	case OBJECT_FAMILY_backdrop_translucent:
		host->backdrop_translucent.data = rom_place(object->backdrop_translucent.data, 0u);
		break;
	case OBJECT_FAMILY_branch_arrow:
		host->branch_arrow.palette_list = rom_place(object->branch_arrow.palette_list, 0u);
		break;
	case OBJECT_FAMILY_car_attendant:
		host->car_attendant.car_select = ram_link(object->car_attendant.car_select);
		break;
	case OBJECT_FAMILY_car_caption:
		host->car_caption.car_select = ram_link(object->car_caption.car_select);
		break;
	case OBJECT_FAMILY_car_gears_caption:
		host->car_gears_caption.car_select = ram_link(object->car_gears_caption.car_select);
		break;
	case OBJECT_FAMILY_car_name_letter:
		host->car_name_letter.palette_list = rom_place(object->car_name_letter.palette_list, 0u);
		break;
	case OBJECT_FAMILY_car_presentation:
		host->car_presentation.staff_credits_code = ram_link(object->car_presentation.staff_credits_code);
		break;
	case OBJECT_FAMILY_car_radio:
		host->car_radio.title = ram_link(object->car_radio.title);
		host->car_radio.remark_list = rom_view_link(ROM_RECORD_remark_routines, object->car_radio.remark_list, 0u);
		break;
	case OBJECT_FAMILY_car_select:
		host->car_select.scroll_x_address = ram_link(object->car_select.scroll_x_address);
		host->car_select.scroll_y_address = ram_link(object->car_select.scroll_y_address);
		host->car_select.rowscroll_address = board_array_link(object->car_select.rowscroll_address, video->line_tables, sizeof video->line_tables);
		host->car_select.rowselect_address = board_array_link(object->car_select.rowselect_address, video->line_tables, sizeof video->line_tables);
		host->car_select.second_scroll_x_address = ram_link(object->car_select.second_scroll_x_address);
		host->car_select.second_scroll_y_address = ram_link(object->car_select.second_scroll_y_address);
		break;
	case OBJECT_FAMILY_car_select_entries:
		host->car_select_entries.car_select = ram_link(object->car_select_entries.car_select);
		host->car_select_entries.race_order = ram_link(object->car_select_entries.race_order);
		for (size_t index = 0; index < 0x8; index++)
			host->car_select_entries.car_flags[index] = ram_link(object->car_select_entries.car_flags[index]);
		break;
	case OBJECT_FAMILY_checkpoint_board:
		host->checkpoint_board.passing_order = ram_link(object->checkpoint_board.passing_order);
		host->checkpoint_board.checkpoint_count = ram_link(object->checkpoint_board.checkpoint_count);
		break;
	case OBJECT_FAMILY_choice_flag:
		host->choice_flag.entries = ram_link(object->choice_flag.entries);
		host->choice_flag.top_flag = ram_link(object->choice_flag.top_flag);
		break;
	case OBJECT_FAMILY_choice_flag_number:
		host->choice_flag_number.flag = ram_link(object->choice_flag_number.flag);
		break;
	case OBJECT_FAMILY_coin_prompt_message:
		host->coin_prompt_message.prompt = ram_link(object->coin_prompt_message.prompt);
		break;
	case OBJECT_FAMILY_crest_clip:
		host->crest_clip.clip_entry = ram_link(object->crest_clip.clip_entry);
		break;
	case OBJECT_FAMILY_demo_captions:
		host->demo_captions.timeline = rom_view_link(ROM_RECORD_demo_caption_cue, object->demo_captions.timeline, 0u);
		break;
	case OBJECT_FAMILY_draw_object_command:
		host->draw_object_command.entry = ram_link(object->draw_object_command.entry);
		break;
	case OBJECT_FAMILY_entry_countdown:
		host->entry_countdown.car_ring = ram_link(object->entry_countdown.car_ring);
		break;
	case OBJECT_FAMILY_flagman:
		host->flagman.record = rom_place(object->flagman.record, 0u);
		break;
	case OBJECT_FAMILY_flashing_scenery:
		if (object->state == 0u)
			host->flashing_scenery.record = rom_exact_link(ROM_RECORD_flashing_scenery_record, object->flashing_scenery.palette_cycle);
		else
			host->flashing_scenery.palette_cycle = rom_exact_link(ROM_RECORD_NONE, object->flashing_scenery.palette_cycle);
		host->flashing_scenery.hit_box = rom_place(object->flashing_scenery.hit_box, 0u);
		break;
	case OBJECT_FAMILY_goal_actor:
		host->goal_actor.scene = ram_link(object->goal_actor.scene);
		host->goal_actor.script = rom_place(object->goal_actor.script, 0u);
		host->goal_actor.step = rom_place(object->goal_actor.step, 0u);
		break;
	case OBJECT_FAMILY_goal_parade:
		host->goal_parade.record = rom_place(object->goal_parade.record, 0u);
		break;
	case OBJECT_FAMILY_kangaroo:
		host->kangaroo.record = rom_place(object->kangaroo.record, 0u);
		break;
	case OBJECT_FAMILY_lcd_race_info:
		host->lcd_race_info.order_list = ram_link(object->lcd_race_info.order_list);
		break;
	case OBJECT_FAMILY_manual_panel:
		host->manual_panel.choice = ram_link(object->manual_panel.choice);
		host->manual_panel.palette_list = rom_place(object->manual_panel.palette_list, 0u);
		break;
	case OBJECT_FAMILY_moving_scenery:
		host->moving_scenery.record = rom_place(object->moving_scenery.record, 0u);
		break;
	case OBJECT_FAMILY_name_entry_lcd:
		host->name_entry_lcd.name_entry = ram_link(object->name_entry_lcd.name_entry);
		break;
	case OBJECT_FAMILY_name_entry_letter:
		host->name_entry_letter.name_entry = ram_link(object->name_entry_letter.name_entry);
		break;
	case OBJECT_FAMILY_palette_cycle:
		host->palette_cycle.palette_list = rom_view_link(ROM_RECORD_palette_cycle_step, object->palette_cycle.palette_list, 0u);
		host->palette_cycle.data = rom_view_link(ROM_RECORD_palette_cycle_record, object->palette_cycle.data, 0u);
		break;
	case OBJECT_FAMILY_palette_fade:
		host->palette_fade.from = rom_place(object->palette_fade.from, 0u);
		host->palette_fade.to = rom_place(object->palette_fade.to, 0u);
		host->palette_fade.colour_place = ram_link(object->palette_fade.colour_place);
		host->palette_fade.difference_place = ram_link(object->palette_fade.difference_place);
		host->palette_fade.upload.list.length = object->palette_fade.upload_length;
		host->palette_fade.upload.list.length_high = object->palette_fade.upload_length_high;
		host->palette_fade.upload.entry.colours = ram_link(object->palette_fade.upload_colours);
		host->palette_fade.upload.entry.place = object->palette_fade.palette_offset;
		host->palette_fade.upload.entry.blocks = object->palette_fade.blocks;
		host->palette_fade.upload.list.entries = &host->palette_fade.upload.entry;
		break;
	case OBJECT_FAMILY_place_count:
		host->place_count.number = ram_link(object->place_count.number);
		break;
	case OBJECT_FAMILY_player_car:
		host->player_car.hit_other = object_starting((address_of(object) & 0xFFFF0000u) | object->player_car.hit_other);
		break;
	case OBJECT_FAMILY_pulled_vehicle:
		host->pulled_vehicle.leader = ram_link(object->pulled_vehicle.leader);
		host->pulled_vehicle.record = rom_view_link(ROM_RECORD_traffic_record, object->pulled_vehicle.record, 0u);
		host->pulled_vehicle.hit_box = rom_place(object->pulled_vehicle.hit_box, 0u);
		break;
	case OBJECT_FAMILY_race_background:
		host->race_background.scroll_x_address = ram_link(object->race_background.scroll_x_address);
		host->race_background.scroll_y_address = ram_link(object->race_background.scroll_y_address);
		host->race_background.page_word_address = ram_link(object->race_background.page_word_address);
		host->race_background.tile_bank_address = ram_link(object->race_background.tile_bank_address);
		host->race_background.next_page_words = rom_place(object->race_background.next_page_words, 0u);
		for (size_t index = 0; index < 0xA; index++)
		{
			host->race_background.page_list[index].packed = word_record_link(object->race_background.page_list[index]);
			host->race_background.page_list[index].page = word_record_top(object->race_background.page_list[index]);
		}
		break;
	case OBJECT_FAMILY_race_background_fade_watch:
		host->race_background_fade_watch.background = ram_link(object->race_background_fade_watch.background);
		for (size_t index = 0; index < 0xA && index < object->race_background_fade_watch.count; index++)
			host->race_background_fade_watch.fades[index] = ram_link(object->race_background_fade_watch.fades[index]);
		break;
	case OBJECT_FAMILY_race_background_lower_animation:
		host->race_background_lower_animation.page_word_address = ram_link(object->race_background_lower_animation.page_word_address);
		break;
	case OBJECT_FAMILY_race_background_upper_animation:
		host->race_background_upper_animation.page_word_address = ram_link(object->race_background_upper_animation.page_word_address);
		break;
	case OBJECT_FAMILY_race_car:
		host->race_car.record = ram_link(object->race_car.record);
		host->race_car.riders[0].seat_places = rom_place(object->race_car.riders[0].seat_places, 0u);
		host->race_car.riders[1].seat_places = rom_place(object->race_car.riders[1].seat_places, 0u);
		host->race_car.sprays[0].kind_animations = rom_place(object->race_car.sprays[0].kind_animations, 0u);
		host->race_car.sprays[0].wheel_places = rom_place(object->race_car.sprays[0].wheel_places, 0u);
		host->race_car.sprays[0].effect = ram_link(object->race_car.sprays[0].effect);
		host->race_car.sprays[1].kind_animations = rom_place(object->race_car.sprays[1].kind_animations, 0u);
		host->race_car.sprays[1].wheel_places = rom_place(object->race_car.sprays[1].wheel_places, 0u);
		host->race_car.sprays[1].effect = ram_link(object->race_car.sprays[1].effect);
		break;
	case OBJECT_FAMILY_race_car_occupant:
		host->race_car_occupant.car = object->race_car_occupant.car != 0u ? ram_link((address_of(object) & 0xFFFF0000u) | object->race_car_occupant.car) : NULL;
		break;
	case OBJECT_FAMILY_race_opening:
		host->race_opening.sound_list = rom_place(object->race_opening.sound_list, 1u);
		break;
	case OBJECT_FAMILY_ranking_background:
		host->ranking_background.ranking = ram_link(object->ranking_background.ranking);
		host->ranking_background.tile_bank_address = ram_link(object->ranking_background.tile_bank_address);
		host->ranking_background.pages_address = ram_link(object->ranking_background.pages_address);
		host->ranking_background.scroll_x_address = ram_link(object->ranking_background.scroll_x_address);
		host->ranking_background.scroll_y_address = ram_link(object->ranking_background.scroll_y_address);
		host->ranking_background.zoom_x_address = ram_link(object->ranking_background.zoom_x_address);
		host->ranking_background.zoom_y_address = ram_link(object->ranking_background.zoom_y_address);
		host->ranking_background.zoom_center_x_address = ram_link(object->ranking_background.zoom_center_x_address);
		host->ranking_background.zoom_center_y_address = ram_link(object->ranking_background.zoom_center_y_address);
		host->ranking_background.cleared_scroll_x_address = ram_link(object->ranking_background.cleared_scroll_x_address);
		host->ranking_background.cleared_scroll_y_address = ram_link(object->ranking_background.cleared_scroll_y_address);
		host->ranking_background.second_scroll_x_address = ram_link(object->ranking_background.second_scroll_x_address);
		host->ranking_background.second_scroll_y_address = ram_link(object->ranking_background.second_scroll_y_address);
		for (size_t index = 0; index < 0x5; index++)
		{
			host->ranking_background.page_list[index].packed = word_record_link(object->ranking_background.page_list[index]);
			host->ranking_background.page_list[index].page = word_record_top(object->ranking_background.page_list[index]);
		}
		break;
	case OBJECT_FAMILY_ranking_course_banner:
		host->ranking_course_banner.ranking = ram_link(object->ranking_course_banner.ranking);
		break;
	case OBJECT_FAMILY_ranking_record_character:
		host->ranking_record_character.ranking_record = ram_link(object->ranking_record_character.ranking_record);
		break;
	case OBJECT_FAMILY_rider_gesture:
		host->rider_gesture.car = object->rider_gesture.car != 0u ? ram_link((address_of(object) & 0xFFFF0000u) | object->rider_gesture.car) : NULL;
		break;
	case OBJECT_FAMILY_road_crosser:
		host->road_crosser.record = rom_place(object->road_crosser.record, 0u);
		break;
	case OBJECT_FAMILY_road_object_stream:
		host->road_object_stream.stream = rom_view_link(ROM_RECORD_road_object_stream_entry, object->road_object_stream.stream, 0u);
		break;
	case OBJECT_FAMILY_road_row:
		host->road_row.record = rom_place(object->road_row.record, 0u);
		host->road_row.hit_box = rom_place(object->road_row.hit_box, 0u);
		break;
	case OBJECT_FAMILY_road_surface:
		host->road_surface.page_register = ram_link(object->road_surface.page_register);
		host->road_surface.line_scroll_table = board_array_link(object->road_surface.line_scroll_table, video->line_tables, sizeof video->line_tables);
		host->road_surface.line_select_table = board_array_link(object->road_surface.line_select_table, video->line_tables, sizeof video->line_tables);
		host->road_surface.skipped_scroll_place = board_array_link(object->road_surface.skipped_scroll_place, video->line_tables, sizeof video->line_tables);
		host->road_surface.skipped_select_place = board_array_link(object->road_surface.skipped_select_place, video->line_tables, sizeof video->line_tables);
		break;
	case OBJECT_FAMILY_road_tiles_change:
		host->road_tiles_change.road = ram_link(object->road_tiles_change.road);
		host->road_tiles_change.data = rom_place(object->road_tiles_change.data, 0u);
		host->road_tiles_change.flag = ram_link(object->road_tiles_change.flag);
		break;
	case OBJECT_FAMILY_route_map:
		host->route_map.pages_address = ram_link(object->route_map.pages_address);
		host->route_map.scroll_x_address = ram_link(object->route_map.scroll_x_address);
		host->route_map.scroll_y_address = ram_link(object->route_map.scroll_y_address);
		host->route_map.zoom_x_address = ram_link(object->route_map.zoom_x_address);
		host->route_map.zoom_y_address = ram_link(object->route_map.zoom_y_address);
		host->route_map.zoom_center_x_address = ram_link(object->route_map.zoom_center_x_address);
		host->route_map.zoom_center_y_address = ram_link(object->route_map.zoom_center_y_address);
		host->route_map.register_scroll_x_address = ram_link(object->route_map.register_scroll_x_address);
		host->route_map.register_scroll_y_address = ram_link(object->route_map.register_scroll_y_address);
		host->route_map.tile_bank_address = ram_link(object->route_map.tile_bank_address);
		host->route_map.second_pages_address = ram_link(object->route_map.second_pages_address);
		host->route_map.second_scroll_x_address = ram_link(object->route_map.second_scroll_x_address);
		host->route_map.second_scroll_y_address = ram_link(object->route_map.second_scroll_y_address);
		host->route_map.second_register_scroll_x_address = ram_link(object->route_map.second_register_scroll_x_address);
		host->route_map.second_register_scroll_y_address = ram_link(object->route_map.second_register_scroll_y_address);
		host->route_map.second_tile_bank_address = ram_link(object->route_map.second_tile_bank_address);
		break;
	case OBJECT_FAMILY_route_map_car:
		host->route_map_car.route_map = ram_link(object->route_map_car.route_map);
		break;
	case OBJECT_FAMILY_route_map_checkpoint:
		host->route_map_checkpoint.leg = ram_link(object->route_map_checkpoint.leg);
		break;
	case OBJECT_FAMILY_route_map_landmark:
		host->route_map_landmark.route_map = ram_link(object->route_map_landmark.route_map);
		break;
	case OBJECT_FAMILY_route_map_leg:
		host->route_map_leg.map = ram_link(object->route_map_leg.map);
		break;
	case OBJECT_FAMILY_route_map_leg_car:
		host->route_map_leg_car.leg = ram_link(object->route_map_leg_car.leg);
		break;
	case OBJECT_FAMILY_route_map_sign:
		host->route_map_sign.route_map = ram_link(object->route_map_sign.route_map);
		break;
	case OBJECT_FAMILY_santa_sleigh:
		host->santa_sleigh.record = rom_place(object->santa_sleigh.record, 0u);
		break;
	case OBJECT_FAMILY_select_car_heading:
		host->select_car_heading.car_select = ram_link(object->select_car_heading.car_select);
		break;
	case OBJECT_FAMILY_select_instruction:
		host->select_instruction.car_select = ram_link(object->select_instruction.car_select);
		break;
	case OBJECT_FAMILY_shift_up_hint:
		host->shift_up_hint.indicator = ram_link(object->shift_up_hint.indicator);
		break;
	case OBJECT_FAMILY_song_title:
		if (object->state == 0u)
			host->song_title.record = rom_exact_link(ROM_RECORD_song_title_record, object->song_title.text);
		else
			host->song_title.text = rom_exact_link(ROM_RECORD_NONE, object->song_title.text);
		break;
	case OBJECT_FAMILY_sounding_scenery:
		host->sounding_scenery.record = rom_place(object->sounding_scenery.record, 0u);
		host->sounding_scenery.sound_entry = rom_place(object->sounding_scenery.sound_entry, 0u);
		break;
	case OBJECT_FAMILY_stacked_choice_flag:
		host->stacked_choice_flag.below = ram_link(object->stacked_choice_flag.below);
		break;
	case OBJECT_FAMILY_staff_credits_code:
		host->staff_credits_code.presentation = ram_link(object->staff_credits_code.presentation);
		host->staff_credits_code.code_place = rom_place(object->staff_credits_code.code_place, 0u);
		break;
	case OBJECT_FAMILY_stage_end_sounds:
		host->stage_end_sounds.sound_list = rom_place(object->stage_end_sounds.sound_list, 1u);
		break;
	case OBJECT_FAMILY_stage_result_line:
		host->stage_result_line.place_address = ram_link(object->stage_result_line.place_address);
		break;
	case OBJECT_FAMILY_start_balloon:
		host->start_balloon.record = rom_place(object->start_balloon.record, 0u);
		break;
	case OBJECT_FAMILY_start_flagman:
		host->start_flagman.record = rom_place(object->start_flagman.record, 0u);
		break;
	case OBJECT_FAMILY_start_gate:
		host->start_gate.record = rom_place(object->start_gate.record, 0u);
		host->start_gate.hit_box = rom_place(object->start_gate.hit_box, 0u);
		break;
	case OBJECT_FAMILY_step_palette:
		host->step_palette.palette_list = rom_place(object->step_palette.palette_list, 0u);
		break;
	case OBJECT_FAMILY_sunset_fade:
		if (object->handler == FUNCTION_sunset_fade_wait && object->sunset_fade.count > 0x8u)
			host->sunset_fade.fades[0x8] = ram_link(object->sunset_fade.fade_list);
		else
			host->sunset_fade.fade_list = rom_view_link(ROM_RECORD_palette_fade_list, object->sunset_fade.fade_list, 0u);
		host->sunset_fade.data = rom_view_link(ROM_RECORD_sunset_fade_record, object->sunset_fade.data, 0u);
		for (size_t index = 0; index < 0x8 && index < object->sunset_fade.count; index++)
			host->sunset_fade.fades[index] = ram_link(object->sunset_fade.fades[index]);
		break;
	case OBJECT_FAMILY_swooping_helicopter:
		host->swooping_helicopter.record = rom_place(object->swooping_helicopter.record, 0u);
		break;
	case OBJECT_FAMILY_title_car_driver:
		host->title_car_driver.car = ram_link(object->title_car_driver.car);
		break;
	case OBJECT_FAMILY_title_car_passenger:
		host->title_car_passenger.car = ram_link(object->title_car_passenger.car);
		break;
	case OBJECT_FAMILY_title_logo:
		host->title_logo.palette_list = rom_place(object->title_logo.palette_list, 0u);
		break;
	case OBJECT_FAMILY_title_logo_copy:
		host->title_logo_copy.palette_list = rom_place(object->title_logo_copy.palette_list, 0u);
		break;
	case OBJECT_FAMILY_title_rider:
		host->title_rider.car = ram_link(object->title_rider.car);
		break;
	case OBJECT_FAMILY_title_screen:
		host->title_screen.wave_times = rom_place(object->title_screen.wave_times, 0u);
		host->title_screen.tile_bank_address = ram_link(object->title_screen.tile_bank_address);
		host->title_screen.pages_address = ram_link(object->title_screen.pages_address);
		host->title_screen.scroll_x_address = ram_link(object->title_screen.scroll_x_address);
		host->title_screen.scroll_y_address = ram_link(object->title_screen.scroll_y_address);
		host->title_screen.second_tile_bank_address = ram_link(object->title_screen.second_tile_bank_address);
		host->title_screen.second_pages_address = ram_link(object->title_screen.second_pages_address);
		host->title_screen.second_scroll_x_address = ram_link(object->title_screen.second_scroll_x_address);
		host->title_screen.second_scroll_y_address = ram_link(object->title_screen.second_scroll_y_address);
		break;
	case OBJECT_FAMILY_traffic:
		host->traffic.leader = ram_link(object->traffic.leader);
		if (object->handler == FUNCTION_traffic_car_start_convoy || object->handler == FUNCTION_traffic_figure_start_team)
			host->traffic.line = rom_exact_link(ROM_RECORD_traffic_line_record, object->traffic.record);
		else
			host->traffic.record = rom_exact_link(ROM_RECORD_traffic_record, object->traffic.record);
		host->traffic.hit_box = rom_place(object->traffic.hit_box, 0u);
		break;
	case OBJECT_FAMILY_traffic_follower:
		host->traffic_follower.leader = ram_link(object->traffic_follower.leader);
		host->traffic_follower.record = rom_view_link(ROM_RECORD_traffic_record, object->traffic_follower.record, 0u);
		host->traffic_follower.hit_box = rom_place(object->traffic_follower.hit_box, 0u);
		break;
	case OBJECT_FAMILY_traffic_spawner:
		host->traffic_spawner.list = rom_view_link(ROM_RECORD_traffic_spawn_entry, object->traffic_spawner.list, 0u);
		break;
	case OBJECT_FAMILY_transmission_choice:
		host->transmission_choice.car_select = ram_link(object->transmission_choice.car_select);
		break;
	case OBJECT_FAMILY_transmission_label:
		host->transmission_label.panel = ram_link(object->transmission_label.panel);
		break;
	case OBJECT_FAMILY_turntable_car:
		host->turntable_car.car_select = ram_link(object->turntable_car.car_select);
		break;
	case OBJECT_FAMILY_turntable_scenery:
		host->turntable_scenery.car_select = ram_link(object->turntable_scenery.car_select);
		host->turntable_scenery.item_list = rom_place(object->turntable_scenery.item_list, 0u);
		for (size_t index = 0; index < 0x20; index++)
			host->turntable_scenery.previous_places[index] = object->turntable_scenery.item_places[2u * index] != 0u ? ram_link(object_page(object) | object->turntable_scenery.item_places[2u * index]) : NULL;
		break;
	case OBJECT_FAMILY_waiting_banner:
		host->waiting_banner.car_select = ram_link(object->waiting_banner.car_select);
		break;
	case OBJECT_FAMILY_welcome_letter:
		host->welcome_letter.palette_list = rom_place(object->welcome_letter.palette_list, 0u);
		break;
	default:
		break;
	}
}

/* a spare object's ROM fields into its bytes, which hold whatever earlier starts left (memory.ROM_SPARES):
   only the links stored in its host part since its bytes were last taken, as world_unproject leaves it
   with none; every other place stays as it is */
static void spare_object_project(struct object *object, const union object_host *host)
{
	struct object linked = *object;

	object_project(&linked, host);
	if (host->automatic_panel.choice != NULL)
		object->automatic_panel.choice = linked.automatic_panel.choice;
	if (host->aurora.animation_list != NULL)
		object->aurora.animation_list = linked.aurora.animation_list;
	if (host->palette_fade.to != NULL)
		object->palette_fade.to = linked.palette_fade.to;
	if (host->palette_fade.colour_place != NULL)
		object->palette_fade.colour_place = linked.palette_fade.colour_place;
	if (host->palette_fade.difference_place != NULL)
		object->palette_fade.difference_place = linked.palette_fade.difference_place;
	if (host->race_background.next_page_words != NULL)
		object->race_background.next_page_words = linked.race_background.next_page_words;
	if (host->car_radio.remark_list != NULL)
		object->car_radio.remark_list = linked.car_radio.remark_list;
	if (host->road_tiles_change.flag != NULL)
		object->road_tiles_change.flag = linked.road_tiles_change.flag;
	if (host->road_surface.page_register != NULL)
		object->road_surface.page_register = linked.road_surface.page_register;
	if (host->road_surface.line_scroll_table != NULL)
		object->road_surface.line_scroll_table = linked.road_surface.line_scroll_table;
	if (host->road_surface.line_select_table != NULL)
		object->road_surface.line_select_table = linked.road_surface.line_select_table;
	if (host->flashing_scenery.hit_box != NULL)
		object->flashing_scenery.hit_box = linked.flashing_scenery.hit_box;
	if (host->player_car.hit_other != NULL)
		object->player_car.hit_other = linked.player_car.hit_other;
	if (host->road_surface.skipped_scroll_place != NULL)
		object->road_surface.skipped_scroll_place = linked.road_surface.skipped_scroll_place;
	if (host->road_surface.skipped_select_place != NULL)
		object->road_surface.skipped_select_place = linked.road_surface.skipped_select_place;
	if (host->backdrop.data != NULL)
		object->backdrop.data = linked.backdrop.data;
	if (host->goal_actor.step != NULL)
		object->goal_actor.step = linked.goal_actor.step;
	if (host->ranking_background.scroll_x_address != NULL)
		object->ranking_background.scroll_x_address = linked.ranking_background.scroll_x_address;
	if (host->ranking_background.scroll_y_address != NULL)
		object->ranking_background.scroll_y_address = linked.ranking_background.scroll_y_address;
	if (host->race_car.riders[0].seat_places != NULL)
		object->race_car.riders[0].seat_places = linked.race_car.riders[0].seat_places;
	if (host->ranking_background.zoom_y_address != NULL)
		object->ranking_background.zoom_y_address = linked.ranking_background.zoom_y_address;
	if (host->car_select.scroll_x_address != NULL)
		object->car_select.scroll_x_address = linked.car_select.scroll_x_address;
	if (host->car_select.scroll_y_address != NULL)
		object->car_select.scroll_y_address = linked.car_select.scroll_y_address;
	if (host->car_select.rowscroll_address != NULL)
		object->car_select.rowscroll_address = linked.car_select.rowscroll_address;
	if (host->car_select.rowselect_address != NULL)
		object->car_select.rowselect_address = linked.car_select.rowselect_address;
	if (host->car_select.second_scroll_x_address != NULL)
		object->car_select.second_scroll_x_address = linked.car_select.second_scroll_x_address;
	if (host->car_select.second_scroll_y_address != NULL)
		object->car_select.second_scroll_y_address = linked.car_select.second_scroll_y_address;
	if (host->route_map.second_scroll_y_address != NULL)
		object->route_map.second_scroll_y_address = linked.route_map.second_scroll_y_address;
	if (host->route_map.second_register_scroll_x_address != NULL)
		object->route_map.second_register_scroll_x_address = linked.route_map.second_register_scroll_x_address;
	if (host->route_map.second_register_scroll_y_address != NULL)
		object->route_map.second_register_scroll_y_address = linked.route_map.second_register_scroll_y_address;
	if (host->route_map.second_tile_bank_address != NULL)
		object->route_map.second_tile_bank_address = linked.route_map.second_tile_bank_address;
	if (host->race_car.sprays[0].kind_animations != NULL)
		object->race_car.sprays[0].kind_animations = linked.race_car.sprays[0].kind_animations;
	if (host->race_car.sprays[0].wheel_places != NULL)
		object->race_car.sprays[0].wheel_places = linked.race_car.sprays[0].wheel_places;
	if (host->race_car.sprays[0].effect != NULL)
		object->race_car.sprays[0].effect = linked.race_car.sprays[0].effect;
	if (host->race_car.sprays[1].kind_animations != NULL)
		object->race_car.sprays[1].kind_animations = linked.race_car.sprays[1].kind_animations;
	if (host->race_car.sprays[1].wheel_places != NULL)
		object->race_car.sprays[1].wheel_places = linked.race_car.sprays[1].wheel_places;
	if (host->race_car.sprays[1].effect != NULL)
		object->race_car.sprays[1].effect = linked.race_car.sprays[1].effect;
	if (host->palette_fade.upload.list.entries != NULL)
	{
		object->palette_fade.upload_length = linked.palette_fade.upload_length;
		object->palette_fade.upload_length_high = linked.palette_fade.upload_length_high;
		object->palette_fade.upload_colours = linked.palette_fade.upload_colours;
		object->palette_fade.palette_offset = linked.palette_fade.palette_offset;
		object->palette_fade.blocks = linked.palette_fade.blocks;
	}
}

/* an object's fields that hold a device's place, by its handler's family, through 'convert' (memory.DEVICE_FIELDS) */
static void object_devices(struct object *object, uint32_t (*convert)(uint32_t))
{
	switch (object_family(object))
	{
	case OBJECT_FAMILY_road_tiles_change:
		object->road_tiles_change.source_pages[0] = convert(object->road_tiles_change.source_pages[0]);
		object->road_tiles_change.source_pages[1] = convert(object->road_tiles_change.source_pages[1]);
		object->road_tiles_change.source_pages[2] = convert(object->road_tiles_change.source_pages[2]);
		object->road_tiles_change.source_pages[3] = convert(object->road_tiles_change.source_pages[3]);
		object->road_tiles_change.target_pages[0] = convert(object->road_tiles_change.target_pages[0]);
		object->road_tiles_change.target_pages[1] = convert(object->road_tiles_change.target_pages[1]);
		object->road_tiles_change.target_pages[2] = convert(object->road_tiles_change.target_pages[2]);
		object->road_tiles_change.target_pages[3] = convert(object->road_tiles_change.target_pages[3]);
		break;
	case OBJECT_FAMILY_route_map:
		object->route_map.sea_colour_address = convert(object->route_map.sea_colour_address);
		break;
	default:
		break;
	}
}

/* the host part of an object of the state's (host_of): its union object_host in struct world, by its place */
union object_host *object_host(const struct object *object)
{
	const uintptr_t place = (uintptr_t)object;

	if (object == &game->object_area_1.spare_object)
		return &world->object_area_1_spare_object;
	if (place - (uintptr_t)game->object_area_1.objects < sizeof game->object_area_1.objects)
		return &world->object_area_1_objects[(place - (uintptr_t)game->object_area_1.objects) / sizeof (struct object)];
	if (object == &game->object_area_2.spare_object)
		return &world->object_area_2_spare_object;
	if (place - (uintptr_t)game->object_area_2.objects < sizeof game->object_area_2.objects)
		return &world->object_area_2_objects[(place - (uintptr_t)game->object_area_2.objects) / sizeof (struct object)];
	host_outside(object);
}

/* an object's host part made again from its bytes, after code wrote them without its family's names: a link
   a spawner stores (its parameter, its list_data) or the clear of a new object's (start_object's) */
void object_sync(const struct object *object)
{
	object_unproject(object, object_host(object));
}

/* one slot of an object's host part made again from its bytes, after code wrote the bytes of 'place' under
   another name than the field's (a link a spawner stores: its parameter, its list_data): the ROM field of
   the object's live family at that slot, if it has one there; the other slots stay as the C left them */
void object_sync_field(const struct object *object, const void *place)
{
	union object_host *host = object_host(object);
	const size_t slot = (size_t)((const uint8_t *)place - (const uint8_t *)object) / 4u;

	if (slot == offsetof(struct object, previous_place) / 4u)
		host->previous_place = ram_link(object->previous_place);
	if (object == &game->object_area_1.spare_object || object == &game->object_area_2.spare_object)
		return;    /* (a spare object's slots are only the links stored there) */
	switch (object_family(object))
	{
	case OBJECT_FAMILY_aurora:
		if (slot == offsetof(struct object, aurora.animation_list) / 4u)
		{
			if (object->state == 0u)
				host->aurora.record = rom_exact_link(ROM_RECORD_aurora_record, object->aurora.animation_list);
			else
				host->aurora.animation_list = rom_exact_link(ROM_RECORD_NONE, object->aurora.animation_list);
		}
		break;
	case OBJECT_FAMILY_automatic_panel:
		if (slot == offsetof(struct object, automatic_panel.choice) / 4u)
			host->automatic_panel.choice = ram_link(object->automatic_panel.choice);
		if (slot == offsetof(struct object, automatic_panel.palette_list) / 4u)
			host->automatic_panel.palette_list = rom_place(object->automatic_panel.palette_list, 0u);
		break;
	case OBJECT_FAMILY_backdrop:
		if (slot == offsetof(struct object, backdrop.data) / 4u)
			host->backdrop.data = rom_place(object->backdrop.data, 0u);
		break;
	case OBJECT_FAMILY_backdrop_flashing:
		if (slot == offsetof(struct object, backdrop_flashing.data) / 4u)
			host->backdrop_flashing.data = rom_place(object->backdrop_flashing.data, 0u);
		break;
	case OBJECT_FAMILY_backdrop_landmark:
		if (slot == offsetof(struct object, backdrop_landmark.data) / 4u)
			host->backdrop_landmark.data = rom_place(object->backdrop_landmark.data, 0u);
		break;
	case OBJECT_FAMILY_backdrop_translucent:
		if (slot == offsetof(struct object, backdrop_translucent.data) / 4u)
			host->backdrop_translucent.data = rom_place(object->backdrop_translucent.data, 0u);
		break;
	case OBJECT_FAMILY_branch_arrow:
		if (slot == offsetof(struct object, branch_arrow.palette_list) / 4u)
			host->branch_arrow.palette_list = rom_place(object->branch_arrow.palette_list, 0u);
		break;
	case OBJECT_FAMILY_car_attendant:
		if (slot == offsetof(struct object, car_attendant.car_select) / 4u)
			host->car_attendant.car_select = ram_link(object->car_attendant.car_select);
		break;
	case OBJECT_FAMILY_car_caption:
		if (slot == offsetof(struct object, car_caption.car_select) / 4u)
			host->car_caption.car_select = ram_link(object->car_caption.car_select);
		break;
	case OBJECT_FAMILY_car_gears_caption:
		if (slot == offsetof(struct object, car_gears_caption.car_select) / 4u)
			host->car_gears_caption.car_select = ram_link(object->car_gears_caption.car_select);
		break;
	case OBJECT_FAMILY_car_name_letter:
		if (slot == offsetof(struct object, car_name_letter.palette_list) / 4u)
			host->car_name_letter.palette_list = rom_place(object->car_name_letter.palette_list, 0u);
		break;
	case OBJECT_FAMILY_car_presentation:
		if (slot == offsetof(struct object, car_presentation.staff_credits_code) / 4u)
			host->car_presentation.staff_credits_code = ram_link(object->car_presentation.staff_credits_code);
		break;
	case OBJECT_FAMILY_car_radio:
		if (slot == offsetof(struct object, car_radio.title) / 4u)
			host->car_radio.title = ram_link(object->car_radio.title);
		if (slot == offsetof(struct object, car_radio.remark_list) / 4u)
			host->car_radio.remark_list = rom_view_link(ROM_RECORD_remark_routines, object->car_radio.remark_list, 0u);
		break;
	case OBJECT_FAMILY_car_select:
		if (slot == offsetof(struct object, car_select.scroll_x_address) / 4u)
			host->car_select.scroll_x_address = ram_link(object->car_select.scroll_x_address);
		if (slot == offsetof(struct object, car_select.scroll_y_address) / 4u)
			host->car_select.scroll_y_address = ram_link(object->car_select.scroll_y_address);
		if (slot == offsetof(struct object, car_select.rowscroll_address) / 4u)
			host->car_select.rowscroll_address = board_array_link(object->car_select.rowscroll_address, video->line_tables, sizeof video->line_tables);
		if (slot == offsetof(struct object, car_select.rowselect_address) / 4u)
			host->car_select.rowselect_address = board_array_link(object->car_select.rowselect_address, video->line_tables, sizeof video->line_tables);
		if (slot == offsetof(struct object, car_select.second_scroll_x_address) / 4u)
			host->car_select.second_scroll_x_address = ram_link(object->car_select.second_scroll_x_address);
		if (slot == offsetof(struct object, car_select.second_scroll_y_address) / 4u)
			host->car_select.second_scroll_y_address = ram_link(object->car_select.second_scroll_y_address);
		break;
	case OBJECT_FAMILY_car_select_entries:
		if (slot == offsetof(struct object, car_select_entries.car_select) / 4u)
			host->car_select_entries.car_select = ram_link(object->car_select_entries.car_select);
		if (slot == offsetof(struct object, car_select_entries.race_order) / 4u)
			host->car_select_entries.race_order = ram_link(object->car_select_entries.race_order);
		if (slot - offsetof(struct object, car_select_entries.car_flags) / 4u < 0x8u)
			host->car_select_entries.car_flags[slot - offsetof(struct object, car_select_entries.car_flags) / 4u] = ram_link(object->car_select_entries.car_flags[slot - offsetof(struct object, car_select_entries.car_flags) / 4u]);
		break;
	case OBJECT_FAMILY_checkpoint_board:
		if (slot == offsetof(struct object, checkpoint_board.passing_order) / 4u)
			host->checkpoint_board.passing_order = ram_link(object->checkpoint_board.passing_order);
		if (slot == offsetof(struct object, checkpoint_board.checkpoint_count) / 4u)
			host->checkpoint_board.checkpoint_count = ram_link(object->checkpoint_board.checkpoint_count);
		break;
	case OBJECT_FAMILY_choice_flag:
		if (slot == offsetof(struct object, choice_flag.entries) / 4u)
			host->choice_flag.entries = ram_link(object->choice_flag.entries);
		if (slot == offsetof(struct object, choice_flag.top_flag) / 4u)
			host->choice_flag.top_flag = ram_link(object->choice_flag.top_flag);
		break;
	case OBJECT_FAMILY_choice_flag_number:
		if (slot == offsetof(struct object, choice_flag_number.flag) / 4u)
			host->choice_flag_number.flag = ram_link(object->choice_flag_number.flag);
		break;
	case OBJECT_FAMILY_coin_prompt_message:
		if (slot == offsetof(struct object, coin_prompt_message.prompt) / 4u)
			host->coin_prompt_message.prompt = ram_link(object->coin_prompt_message.prompt);
		break;
	case OBJECT_FAMILY_crest_clip:
		if (slot == offsetof(struct object, crest_clip.clip_entry) / 4u)
			host->crest_clip.clip_entry = ram_link(object->crest_clip.clip_entry);
		break;
	case OBJECT_FAMILY_demo_captions:
		if (slot == offsetof(struct object, demo_captions.timeline) / 4u)
			host->demo_captions.timeline = rom_view_link(ROM_RECORD_demo_caption_cue, object->demo_captions.timeline, 0u);
		break;
	case OBJECT_FAMILY_draw_object_command:
		if (slot == offsetof(struct object, draw_object_command.entry) / 4u)
			host->draw_object_command.entry = ram_link(object->draw_object_command.entry);
		break;
	case OBJECT_FAMILY_entry_countdown:
		if (slot == offsetof(struct object, entry_countdown.car_ring) / 4u)
			host->entry_countdown.car_ring = ram_link(object->entry_countdown.car_ring);
		break;
	case OBJECT_FAMILY_flagman:
		if (slot == offsetof(struct object, flagman.record) / 4u)
			host->flagman.record = rom_place(object->flagman.record, 0u);
		break;
	case OBJECT_FAMILY_flashing_scenery:
		if (slot == offsetof(struct object, flashing_scenery.palette_cycle) / 4u)
		{
			if (object->state == 0u)
				host->flashing_scenery.record = rom_exact_link(ROM_RECORD_flashing_scenery_record, object->flashing_scenery.palette_cycle);
			else
				host->flashing_scenery.palette_cycle = rom_exact_link(ROM_RECORD_NONE, object->flashing_scenery.palette_cycle);
		}
		if (slot == offsetof(struct object, flashing_scenery.hit_box) / 4u)
			host->flashing_scenery.hit_box = rom_place(object->flashing_scenery.hit_box, 0u);
		break;
	case OBJECT_FAMILY_goal_actor:
		if (slot == offsetof(struct object, goal_actor.scene) / 4u)
			host->goal_actor.scene = ram_link(object->goal_actor.scene);
		if (slot == offsetof(struct object, goal_actor.script) / 4u)
			host->goal_actor.script = rom_place(object->goal_actor.script, 0u);
		if (slot == offsetof(struct object, goal_actor.step) / 4u)
			host->goal_actor.step = rom_place(object->goal_actor.step, 0u);
		break;
	case OBJECT_FAMILY_goal_parade:
		if (slot == offsetof(struct object, goal_parade.record) / 4u)
			host->goal_parade.record = rom_place(object->goal_parade.record, 0u);
		break;
	case OBJECT_FAMILY_kangaroo:
		if (slot == offsetof(struct object, kangaroo.record) / 4u)
			host->kangaroo.record = rom_place(object->kangaroo.record, 0u);
		break;
	case OBJECT_FAMILY_lcd_race_info:
		if (slot == offsetof(struct object, lcd_race_info.order_list) / 4u)
			host->lcd_race_info.order_list = ram_link(object->lcd_race_info.order_list);
		break;
	case OBJECT_FAMILY_manual_panel:
		if (slot == offsetof(struct object, manual_panel.choice) / 4u)
			host->manual_panel.choice = ram_link(object->manual_panel.choice);
		if (slot == offsetof(struct object, manual_panel.palette_list) / 4u)
			host->manual_panel.palette_list = rom_place(object->manual_panel.palette_list, 0u);
		break;
	case OBJECT_FAMILY_moving_scenery:
		if (slot == offsetof(struct object, moving_scenery.record) / 4u)
			host->moving_scenery.record = rom_place(object->moving_scenery.record, 0u);
		break;
	case OBJECT_FAMILY_name_entry_lcd:
		if (slot == offsetof(struct object, name_entry_lcd.name_entry) / 4u)
			host->name_entry_lcd.name_entry = ram_link(object->name_entry_lcd.name_entry);
		break;
	case OBJECT_FAMILY_name_entry_letter:
		if (slot == offsetof(struct object, name_entry_letter.name_entry) / 4u)
			host->name_entry_letter.name_entry = ram_link(object->name_entry_letter.name_entry);
		break;
	case OBJECT_FAMILY_palette_cycle:
		if (slot == offsetof(struct object, palette_cycle.palette_list) / 4u)
			host->palette_cycle.palette_list = rom_view_link(ROM_RECORD_palette_cycle_step, object->palette_cycle.palette_list, 0u);
		if (slot == offsetof(struct object, palette_cycle.data) / 4u)
			host->palette_cycle.data = rom_view_link(ROM_RECORD_palette_cycle_record, object->palette_cycle.data, 0u);
		break;
	case OBJECT_FAMILY_palette_fade:
		if (slot == offsetof(struct object, palette_fade.from) / 4u)
			host->palette_fade.from = rom_place(object->palette_fade.from, 0u);
		if (slot == offsetof(struct object, palette_fade.to) / 4u)
			host->palette_fade.to = rom_place(object->palette_fade.to, 0u);
		if (slot == offsetof(struct object, palette_fade.colour_place) / 4u)
			host->palette_fade.colour_place = ram_link(object->palette_fade.colour_place);
		if (slot == offsetof(struct object, palette_fade.difference_place) / 4u)
			host->palette_fade.difference_place = ram_link(object->palette_fade.difference_place);
		if (slot - offsetof(struct object, palette_fade.upload_length) / 4u < 3u)
		{
			host->palette_fade.upload.list.length = object->palette_fade.upload_length;
			host->palette_fade.upload.list.length_high = object->palette_fade.upload_length_high;
			host->palette_fade.upload.entry.colours = ram_link(object->palette_fade.upload_colours);
			host->palette_fade.upload.entry.place = object->palette_fade.palette_offset;
			host->palette_fade.upload.entry.blocks = object->palette_fade.blocks;
			host->palette_fade.upload.list.entries = &host->palette_fade.upload.entry;
		}
		break;
	case OBJECT_FAMILY_place_count:
		if (slot == offsetof(struct object, place_count.number) / 4u)
			host->place_count.number = ram_link(object->place_count.number);
		break;
	case OBJECT_FAMILY_player_car:
		if (slot == offsetof(struct object, player_car.hit_other) / 4u)
			host->player_car.hit_other = object_starting((address_of(object) & 0xFFFF0000u) | object->player_car.hit_other);
		break;
	case OBJECT_FAMILY_pulled_vehicle:
		if (slot == offsetof(struct object, pulled_vehicle.leader) / 4u)
			host->pulled_vehicle.leader = ram_link(object->pulled_vehicle.leader);
		if (slot == offsetof(struct object, pulled_vehicle.record) / 4u)
			host->pulled_vehicle.record = rom_view_link(ROM_RECORD_traffic_record, object->pulled_vehicle.record, 0u);
		if (slot == offsetof(struct object, pulled_vehicle.hit_box) / 4u)
			host->pulled_vehicle.hit_box = rom_place(object->pulled_vehicle.hit_box, 0u);
		break;
	case OBJECT_FAMILY_race_background:
		if (slot == offsetof(struct object, race_background.scroll_x_address) / 4u)
			host->race_background.scroll_x_address = ram_link(object->race_background.scroll_x_address);
		if (slot == offsetof(struct object, race_background.scroll_y_address) / 4u)
			host->race_background.scroll_y_address = ram_link(object->race_background.scroll_y_address);
		if (slot == offsetof(struct object, race_background.page_word_address) / 4u)
			host->race_background.page_word_address = ram_link(object->race_background.page_word_address);
		if (slot == offsetof(struct object, race_background.tile_bank_address) / 4u)
			host->race_background.tile_bank_address = ram_link(object->race_background.tile_bank_address);
		if (slot == offsetof(struct object, race_background.next_page_words) / 4u)
			host->race_background.next_page_words = rom_place(object->race_background.next_page_words, 0u);
		if (slot - offsetof(struct object, race_background.page_list) / 4u < 0xAu)
		{
			host->race_background.page_list[slot - offsetof(struct object, race_background.page_list) / 4u].packed = word_record_link(object->race_background.page_list[slot - offsetof(struct object, race_background.page_list) / 4u]);
			host->race_background.page_list[slot - offsetof(struct object, race_background.page_list) / 4u].page = word_record_top(object->race_background.page_list[slot - offsetof(struct object, race_background.page_list) / 4u]);
		}
		break;
	case OBJECT_FAMILY_race_background_fade_watch:
		if (slot == offsetof(struct object, race_background_fade_watch.background) / 4u)
			host->race_background_fade_watch.background = ram_link(object->race_background_fade_watch.background);
		if (slot - offsetof(struct object, race_background_fade_watch.fades) / 4u < 0xAu)
			host->race_background_fade_watch.fades[slot - offsetof(struct object, race_background_fade_watch.fades) / 4u] = ram_link(object->race_background_fade_watch.fades[slot - offsetof(struct object, race_background_fade_watch.fades) / 4u]);
		break;
	case OBJECT_FAMILY_race_background_lower_animation:
		if (slot == offsetof(struct object, race_background_lower_animation.page_word_address) / 4u)
			host->race_background_lower_animation.page_word_address = ram_link(object->race_background_lower_animation.page_word_address);
		break;
	case OBJECT_FAMILY_race_background_upper_animation:
		if (slot == offsetof(struct object, race_background_upper_animation.page_word_address) / 4u)
			host->race_background_upper_animation.page_word_address = ram_link(object->race_background_upper_animation.page_word_address);
		break;
	case OBJECT_FAMILY_race_car:
		if (slot == offsetof(struct object, race_car.record) / 4u)
			host->race_car.record = ram_link(object->race_car.record);
		if (slot == offsetof(struct object, race_car.riders[0].seat_places) / 4u)
			host->race_car.riders[0].seat_places = rom_place(object->race_car.riders[0].seat_places, 0u);
		if (slot == offsetof(struct object, race_car.riders[1].seat_places) / 4u)
			host->race_car.riders[1].seat_places = rom_place(object->race_car.riders[1].seat_places, 0u);
		if (slot == offsetof(struct object, race_car.sprays[0].kind_animations) / 4u)
			host->race_car.sprays[0].kind_animations = rom_place(object->race_car.sprays[0].kind_animations, 0u);
		if (slot == offsetof(struct object, race_car.sprays[0].wheel_places) / 4u)
			host->race_car.sprays[0].wheel_places = rom_place(object->race_car.sprays[0].wheel_places, 0u);
		if (slot == offsetof(struct object, race_car.sprays[0].effect) / 4u)
			host->race_car.sprays[0].effect = ram_link(object->race_car.sprays[0].effect);
		if (slot == offsetof(struct object, race_car.sprays[1].kind_animations) / 4u)
			host->race_car.sprays[1].kind_animations = rom_place(object->race_car.sprays[1].kind_animations, 0u);
		if (slot == offsetof(struct object, race_car.sprays[1].wheel_places) / 4u)
			host->race_car.sprays[1].wheel_places = rom_place(object->race_car.sprays[1].wheel_places, 0u);
		if (slot == offsetof(struct object, race_car.sprays[1].effect) / 4u)
			host->race_car.sprays[1].effect = ram_link(object->race_car.sprays[1].effect);
		break;
	case OBJECT_FAMILY_race_car_occupant:
		if (slot == offsetof(struct object, race_car_occupant.car) / 4u)
			host->race_car_occupant.car = object->race_car_occupant.car != 0u ? ram_link((address_of(object) & 0xFFFF0000u) | object->race_car_occupant.car) : NULL;
		break;
	case OBJECT_FAMILY_race_opening:
		if (slot == offsetof(struct object, race_opening.sound_list) / 4u)
			host->race_opening.sound_list = rom_place(object->race_opening.sound_list, 1u);
		break;
	case OBJECT_FAMILY_ranking_background:
		if (slot == offsetof(struct object, ranking_background.ranking) / 4u)
			host->ranking_background.ranking = ram_link(object->ranking_background.ranking);
		if (slot == offsetof(struct object, ranking_background.tile_bank_address) / 4u)
			host->ranking_background.tile_bank_address = ram_link(object->ranking_background.tile_bank_address);
		if (slot == offsetof(struct object, ranking_background.pages_address) / 4u)
			host->ranking_background.pages_address = ram_link(object->ranking_background.pages_address);
		if (slot == offsetof(struct object, ranking_background.scroll_x_address) / 4u)
			host->ranking_background.scroll_x_address = ram_link(object->ranking_background.scroll_x_address);
		if (slot == offsetof(struct object, ranking_background.scroll_y_address) / 4u)
			host->ranking_background.scroll_y_address = ram_link(object->ranking_background.scroll_y_address);
		if (slot == offsetof(struct object, ranking_background.zoom_x_address) / 4u)
			host->ranking_background.zoom_x_address = ram_link(object->ranking_background.zoom_x_address);
		if (slot == offsetof(struct object, ranking_background.zoom_y_address) / 4u)
			host->ranking_background.zoom_y_address = ram_link(object->ranking_background.zoom_y_address);
		if (slot == offsetof(struct object, ranking_background.zoom_center_x_address) / 4u)
			host->ranking_background.zoom_center_x_address = ram_link(object->ranking_background.zoom_center_x_address);
		if (slot == offsetof(struct object, ranking_background.zoom_center_y_address) / 4u)
			host->ranking_background.zoom_center_y_address = ram_link(object->ranking_background.zoom_center_y_address);
		if (slot == offsetof(struct object, ranking_background.cleared_scroll_x_address) / 4u)
			host->ranking_background.cleared_scroll_x_address = ram_link(object->ranking_background.cleared_scroll_x_address);
		if (slot == offsetof(struct object, ranking_background.cleared_scroll_y_address) / 4u)
			host->ranking_background.cleared_scroll_y_address = ram_link(object->ranking_background.cleared_scroll_y_address);
		if (slot == offsetof(struct object, ranking_background.second_scroll_x_address) / 4u)
			host->ranking_background.second_scroll_x_address = ram_link(object->ranking_background.second_scroll_x_address);
		if (slot == offsetof(struct object, ranking_background.second_scroll_y_address) / 4u)
			host->ranking_background.second_scroll_y_address = ram_link(object->ranking_background.second_scroll_y_address);
		if (slot - offsetof(struct object, ranking_background.page_list) / 4u < 0x5u)
		{
			host->ranking_background.page_list[slot - offsetof(struct object, ranking_background.page_list) / 4u].packed = word_record_link(object->ranking_background.page_list[slot - offsetof(struct object, ranking_background.page_list) / 4u]);
			host->ranking_background.page_list[slot - offsetof(struct object, ranking_background.page_list) / 4u].page = word_record_top(object->ranking_background.page_list[slot - offsetof(struct object, ranking_background.page_list) / 4u]);
		}
		break;
	case OBJECT_FAMILY_ranking_course_banner:
		if (slot == offsetof(struct object, ranking_course_banner.ranking) / 4u)
			host->ranking_course_banner.ranking = ram_link(object->ranking_course_banner.ranking);
		break;
	case OBJECT_FAMILY_ranking_record_character:
		if (slot == offsetof(struct object, ranking_record_character.ranking_record) / 4u)
			host->ranking_record_character.ranking_record = ram_link(object->ranking_record_character.ranking_record);
		break;
	case OBJECT_FAMILY_rider_gesture:
		if (slot == offsetof(struct object, rider_gesture.car) / 4u)
			host->rider_gesture.car = object->rider_gesture.car != 0u ? ram_link((address_of(object) & 0xFFFF0000u) | object->rider_gesture.car) : NULL;
		break;
	case OBJECT_FAMILY_road_crosser:
		if (slot == offsetof(struct object, road_crosser.record) / 4u)
			host->road_crosser.record = rom_place(object->road_crosser.record, 0u);
		break;
	case OBJECT_FAMILY_road_object_stream:
		if (slot == offsetof(struct object, road_object_stream.stream) / 4u)
			host->road_object_stream.stream = rom_view_link(ROM_RECORD_road_object_stream_entry, object->road_object_stream.stream, 0u);
		break;
	case OBJECT_FAMILY_road_row:
		if (slot == offsetof(struct object, road_row.record) / 4u)
			host->road_row.record = rom_place(object->road_row.record, 0u);
		if (slot == offsetof(struct object, road_row.hit_box) / 4u)
			host->road_row.hit_box = rom_place(object->road_row.hit_box, 0u);
		break;
	case OBJECT_FAMILY_road_surface:
		if (slot == offsetof(struct object, road_surface.page_register) / 4u)
			host->road_surface.page_register = ram_link(object->road_surface.page_register);
		if (slot == offsetof(struct object, road_surface.line_scroll_table) / 4u)
			host->road_surface.line_scroll_table = board_array_link(object->road_surface.line_scroll_table, video->line_tables, sizeof video->line_tables);
		if (slot == offsetof(struct object, road_surface.line_select_table) / 4u)
			host->road_surface.line_select_table = board_array_link(object->road_surface.line_select_table, video->line_tables, sizeof video->line_tables);
		if (slot == offsetof(struct object, road_surface.skipped_scroll_place) / 4u)
			host->road_surface.skipped_scroll_place = board_array_link(object->road_surface.skipped_scroll_place, video->line_tables, sizeof video->line_tables);
		if (slot == offsetof(struct object, road_surface.skipped_select_place) / 4u)
			host->road_surface.skipped_select_place = board_array_link(object->road_surface.skipped_select_place, video->line_tables, sizeof video->line_tables);
		break;
	case OBJECT_FAMILY_road_tiles_change:
		if (slot == offsetof(struct object, road_tiles_change.road) / 4u)
			host->road_tiles_change.road = ram_link(object->road_tiles_change.road);
		if (slot == offsetof(struct object, road_tiles_change.data) / 4u)
			host->road_tiles_change.data = rom_place(object->road_tiles_change.data, 0u);
		if (slot == offsetof(struct object, road_tiles_change.flag) / 4u)
			host->road_tiles_change.flag = ram_link(object->road_tiles_change.flag);
		break;
	case OBJECT_FAMILY_route_map:
		if (slot == offsetof(struct object, route_map.pages_address) / 4u)
			host->route_map.pages_address = ram_link(object->route_map.pages_address);
		if (slot == offsetof(struct object, route_map.scroll_x_address) / 4u)
			host->route_map.scroll_x_address = ram_link(object->route_map.scroll_x_address);
		if (slot == offsetof(struct object, route_map.scroll_y_address) / 4u)
			host->route_map.scroll_y_address = ram_link(object->route_map.scroll_y_address);
		if (slot == offsetof(struct object, route_map.zoom_x_address) / 4u)
			host->route_map.zoom_x_address = ram_link(object->route_map.zoom_x_address);
		if (slot == offsetof(struct object, route_map.zoom_y_address) / 4u)
			host->route_map.zoom_y_address = ram_link(object->route_map.zoom_y_address);
		if (slot == offsetof(struct object, route_map.zoom_center_x_address) / 4u)
			host->route_map.zoom_center_x_address = ram_link(object->route_map.zoom_center_x_address);
		if (slot == offsetof(struct object, route_map.zoom_center_y_address) / 4u)
			host->route_map.zoom_center_y_address = ram_link(object->route_map.zoom_center_y_address);
		if (slot == offsetof(struct object, route_map.register_scroll_x_address) / 4u)
			host->route_map.register_scroll_x_address = ram_link(object->route_map.register_scroll_x_address);
		if (slot == offsetof(struct object, route_map.register_scroll_y_address) / 4u)
			host->route_map.register_scroll_y_address = ram_link(object->route_map.register_scroll_y_address);
		if (slot == offsetof(struct object, route_map.tile_bank_address) / 4u)
			host->route_map.tile_bank_address = ram_link(object->route_map.tile_bank_address);
		if (slot == offsetof(struct object, route_map.second_pages_address) / 4u)
			host->route_map.second_pages_address = ram_link(object->route_map.second_pages_address);
		if (slot == offsetof(struct object, route_map.second_scroll_x_address) / 4u)
			host->route_map.second_scroll_x_address = ram_link(object->route_map.second_scroll_x_address);
		if (slot == offsetof(struct object, route_map.second_scroll_y_address) / 4u)
			host->route_map.second_scroll_y_address = ram_link(object->route_map.second_scroll_y_address);
		if (slot == offsetof(struct object, route_map.second_register_scroll_x_address) / 4u)
			host->route_map.second_register_scroll_x_address = ram_link(object->route_map.second_register_scroll_x_address);
		if (slot == offsetof(struct object, route_map.second_register_scroll_y_address) / 4u)
			host->route_map.second_register_scroll_y_address = ram_link(object->route_map.second_register_scroll_y_address);
		if (slot == offsetof(struct object, route_map.second_tile_bank_address) / 4u)
			host->route_map.second_tile_bank_address = ram_link(object->route_map.second_tile_bank_address);
		break;
	case OBJECT_FAMILY_route_map_car:
		if (slot == offsetof(struct object, route_map_car.route_map) / 4u)
			host->route_map_car.route_map = ram_link(object->route_map_car.route_map);
		break;
	case OBJECT_FAMILY_route_map_checkpoint:
		if (slot == offsetof(struct object, route_map_checkpoint.leg) / 4u)
			host->route_map_checkpoint.leg = ram_link(object->route_map_checkpoint.leg);
		break;
	case OBJECT_FAMILY_route_map_landmark:
		if (slot == offsetof(struct object, route_map_landmark.route_map) / 4u)
			host->route_map_landmark.route_map = ram_link(object->route_map_landmark.route_map);
		break;
	case OBJECT_FAMILY_route_map_leg:
		if (slot == offsetof(struct object, route_map_leg.map) / 4u)
			host->route_map_leg.map = ram_link(object->route_map_leg.map);
		break;
	case OBJECT_FAMILY_route_map_leg_car:
		if (slot == offsetof(struct object, route_map_leg_car.leg) / 4u)
			host->route_map_leg_car.leg = ram_link(object->route_map_leg_car.leg);
		break;
	case OBJECT_FAMILY_route_map_sign:
		if (slot == offsetof(struct object, route_map_sign.route_map) / 4u)
			host->route_map_sign.route_map = ram_link(object->route_map_sign.route_map);
		break;
	case OBJECT_FAMILY_santa_sleigh:
		if (slot == offsetof(struct object, santa_sleigh.record) / 4u)
			host->santa_sleigh.record = rom_place(object->santa_sleigh.record, 0u);
		break;
	case OBJECT_FAMILY_select_car_heading:
		if (slot == offsetof(struct object, select_car_heading.car_select) / 4u)
			host->select_car_heading.car_select = ram_link(object->select_car_heading.car_select);
		break;
	case OBJECT_FAMILY_select_instruction:
		if (slot == offsetof(struct object, select_instruction.car_select) / 4u)
			host->select_instruction.car_select = ram_link(object->select_instruction.car_select);
		break;
	case OBJECT_FAMILY_shift_up_hint:
		if (slot == offsetof(struct object, shift_up_hint.indicator) / 4u)
			host->shift_up_hint.indicator = ram_link(object->shift_up_hint.indicator);
		break;
	case OBJECT_FAMILY_song_title:
		if (slot == offsetof(struct object, song_title.text) / 4u)
		{
			if (object->state == 0u)
				host->song_title.record = rom_exact_link(ROM_RECORD_song_title_record, object->song_title.text);
			else
				host->song_title.text = rom_exact_link(ROM_RECORD_NONE, object->song_title.text);
		}
		break;
	case OBJECT_FAMILY_sounding_scenery:
		if (slot == offsetof(struct object, sounding_scenery.record) / 4u)
			host->sounding_scenery.record = rom_place(object->sounding_scenery.record, 0u);
		if (slot == offsetof(struct object, sounding_scenery.sound_entry) / 4u)
			host->sounding_scenery.sound_entry = rom_place(object->sounding_scenery.sound_entry, 0u);
		break;
	case OBJECT_FAMILY_stacked_choice_flag:
		if (slot == offsetof(struct object, stacked_choice_flag.below) / 4u)
			host->stacked_choice_flag.below = ram_link(object->stacked_choice_flag.below);
		break;
	case OBJECT_FAMILY_staff_credits_code:
		if (slot == offsetof(struct object, staff_credits_code.presentation) / 4u)
			host->staff_credits_code.presentation = ram_link(object->staff_credits_code.presentation);
		if (slot == offsetof(struct object, staff_credits_code.code_place) / 4u)
			host->staff_credits_code.code_place = rom_place(object->staff_credits_code.code_place, 0u);
		break;
	case OBJECT_FAMILY_stage_end_sounds:
		if (slot == offsetof(struct object, stage_end_sounds.sound_list) / 4u)
			host->stage_end_sounds.sound_list = rom_place(object->stage_end_sounds.sound_list, 1u);
		break;
	case OBJECT_FAMILY_stage_result_line:
		if (slot == offsetof(struct object, stage_result_line.place_address) / 4u)
			host->stage_result_line.place_address = ram_link(object->stage_result_line.place_address);
		break;
	case OBJECT_FAMILY_start_balloon:
		if (slot == offsetof(struct object, start_balloon.record) / 4u)
			host->start_balloon.record = rom_place(object->start_balloon.record, 0u);
		break;
	case OBJECT_FAMILY_start_flagman:
		if (slot == offsetof(struct object, start_flagman.record) / 4u)
			host->start_flagman.record = rom_place(object->start_flagman.record, 0u);
		break;
	case OBJECT_FAMILY_start_gate:
		if (slot == offsetof(struct object, start_gate.record) / 4u)
			host->start_gate.record = rom_place(object->start_gate.record, 0u);
		if (slot == offsetof(struct object, start_gate.hit_box) / 4u)
			host->start_gate.hit_box = rom_place(object->start_gate.hit_box, 0u);
		break;
	case OBJECT_FAMILY_step_palette:
		if (slot == offsetof(struct object, step_palette.palette_list) / 4u)
			host->step_palette.palette_list = rom_place(object->step_palette.palette_list, 0u);
		break;
	case OBJECT_FAMILY_sunset_fade:
		if (slot == offsetof(struct object, sunset_fade.fade_list) / 4u)
		{
			if (object->handler == FUNCTION_sunset_fade_wait && object->sunset_fade.count > 0x8u)
				host->sunset_fade.fades[0x8] = ram_link(object->sunset_fade.fade_list);
			else
				host->sunset_fade.fade_list = rom_view_link(ROM_RECORD_palette_fade_list, object->sunset_fade.fade_list, 0u);
		}
		if (slot == offsetof(struct object, sunset_fade.data) / 4u)
			host->sunset_fade.data = rom_view_link(ROM_RECORD_sunset_fade_record, object->sunset_fade.data, 0u);
		if (slot - offsetof(struct object, sunset_fade.fades) / 4u < 0x8u)
			host->sunset_fade.fades[slot - offsetof(struct object, sunset_fade.fades) / 4u] = ram_link(object->sunset_fade.fades[slot - offsetof(struct object, sunset_fade.fades) / 4u]);
		break;
	case OBJECT_FAMILY_swooping_helicopter:
		if (slot == offsetof(struct object, swooping_helicopter.record) / 4u)
			host->swooping_helicopter.record = rom_place(object->swooping_helicopter.record, 0u);
		break;
	case OBJECT_FAMILY_title_car_driver:
		if (slot == offsetof(struct object, title_car_driver.car) / 4u)
			host->title_car_driver.car = ram_link(object->title_car_driver.car);
		break;
	case OBJECT_FAMILY_title_car_passenger:
		if (slot == offsetof(struct object, title_car_passenger.car) / 4u)
			host->title_car_passenger.car = ram_link(object->title_car_passenger.car);
		break;
	case OBJECT_FAMILY_title_logo:
		if (slot == offsetof(struct object, title_logo.palette_list) / 4u)
			host->title_logo.palette_list = rom_place(object->title_logo.palette_list, 0u);
		break;
	case OBJECT_FAMILY_title_logo_copy:
		if (slot == offsetof(struct object, title_logo_copy.palette_list) / 4u)
			host->title_logo_copy.palette_list = rom_place(object->title_logo_copy.palette_list, 0u);
		break;
	case OBJECT_FAMILY_title_rider:
		if (slot == offsetof(struct object, title_rider.car) / 4u)
			host->title_rider.car = ram_link(object->title_rider.car);
		break;
	case OBJECT_FAMILY_title_screen:
		if (slot == offsetof(struct object, title_screen.wave_times) / 4u)
			host->title_screen.wave_times = rom_place(object->title_screen.wave_times, 0u);
		if (slot == offsetof(struct object, title_screen.tile_bank_address) / 4u)
			host->title_screen.tile_bank_address = ram_link(object->title_screen.tile_bank_address);
		if (slot == offsetof(struct object, title_screen.pages_address) / 4u)
			host->title_screen.pages_address = ram_link(object->title_screen.pages_address);
		if (slot == offsetof(struct object, title_screen.scroll_x_address) / 4u)
			host->title_screen.scroll_x_address = ram_link(object->title_screen.scroll_x_address);
		if (slot == offsetof(struct object, title_screen.scroll_y_address) / 4u)
			host->title_screen.scroll_y_address = ram_link(object->title_screen.scroll_y_address);
		if (slot == offsetof(struct object, title_screen.second_tile_bank_address) / 4u)
			host->title_screen.second_tile_bank_address = ram_link(object->title_screen.second_tile_bank_address);
		if (slot == offsetof(struct object, title_screen.second_pages_address) / 4u)
			host->title_screen.second_pages_address = ram_link(object->title_screen.second_pages_address);
		if (slot == offsetof(struct object, title_screen.second_scroll_x_address) / 4u)
			host->title_screen.second_scroll_x_address = ram_link(object->title_screen.second_scroll_x_address);
		if (slot == offsetof(struct object, title_screen.second_scroll_y_address) / 4u)
			host->title_screen.second_scroll_y_address = ram_link(object->title_screen.second_scroll_y_address);
		break;
	case OBJECT_FAMILY_traffic:
		if (slot == offsetof(struct object, traffic.leader) / 4u)
			host->traffic.leader = ram_link(object->traffic.leader);
		if (slot == offsetof(struct object, traffic.record) / 4u)
		{
			if (object->handler == FUNCTION_traffic_car_start_convoy || object->handler == FUNCTION_traffic_figure_start_team)
				host->traffic.line = rom_exact_link(ROM_RECORD_traffic_line_record, object->traffic.record);
			else
				host->traffic.record = rom_exact_link(ROM_RECORD_traffic_record, object->traffic.record);
		}
		if (slot == offsetof(struct object, traffic.hit_box) / 4u)
			host->traffic.hit_box = rom_place(object->traffic.hit_box, 0u);
		break;
	case OBJECT_FAMILY_traffic_follower:
		if (slot == offsetof(struct object, traffic_follower.leader) / 4u)
			host->traffic_follower.leader = ram_link(object->traffic_follower.leader);
		if (slot == offsetof(struct object, traffic_follower.record) / 4u)
			host->traffic_follower.record = rom_view_link(ROM_RECORD_traffic_record, object->traffic_follower.record, 0u);
		if (slot == offsetof(struct object, traffic_follower.hit_box) / 4u)
			host->traffic_follower.hit_box = rom_place(object->traffic_follower.hit_box, 0u);
		break;
	case OBJECT_FAMILY_traffic_spawner:
		if (slot == offsetof(struct object, traffic_spawner.list) / 4u)
			host->traffic_spawner.list = rom_view_link(ROM_RECORD_traffic_spawn_entry, object->traffic_spawner.list, 0u);
		break;
	case OBJECT_FAMILY_transmission_choice:
		if (slot == offsetof(struct object, transmission_choice.car_select) / 4u)
			host->transmission_choice.car_select = ram_link(object->transmission_choice.car_select);
		break;
	case OBJECT_FAMILY_transmission_label:
		if (slot == offsetof(struct object, transmission_label.panel) / 4u)
			host->transmission_label.panel = ram_link(object->transmission_label.panel);
		break;
	case OBJECT_FAMILY_turntable_car:
		if (slot == offsetof(struct object, turntable_car.car_select) / 4u)
			host->turntable_car.car_select = ram_link(object->turntable_car.car_select);
		break;
	case OBJECT_FAMILY_turntable_scenery:
		if (slot == offsetof(struct object, turntable_scenery.car_select) / 4u)
			host->turntable_scenery.car_select = ram_link(object->turntable_scenery.car_select);
		if (slot == offsetof(struct object, turntable_scenery.item_list) / 4u)
			host->turntable_scenery.item_list = rom_place(object->turntable_scenery.item_list, 0u);
		break;
	case OBJECT_FAMILY_waiting_banner:
		if (slot == offsetof(struct object, waiting_banner.car_select) / 4u)
			host->waiting_banner.car_select = ram_link(object->waiting_banner.car_select);
		break;
	case OBJECT_FAMILY_welcome_letter:
		if (slot == offsetof(struct object, welcome_letter.palette_list) / 4u)
			host->welcome_letter.palette_list = rom_place(object->welcome_letter.palette_list, 0u);
		break;
	default:
		break;
	}
}

/* a link into the state (the pointer the C keeps) into an object's parent, which every family
   has: the address the original holds into the bytes, and the slot of the object's live family
   from them (object_sync_field) */
void host_set_parent(struct object *object, const void *parent)
{
	object->parent = ram_link_address(parent, 0u);
	object_sync_field(object, &object->parent);
}

/* a link into the state (the pointer the C keeps) into an object's previous_place, which every family
   has: the address the original holds into the bytes, and the slot of the object's live family
   from them (object_sync_field) */
void host_set_previous_place(struct object *object, const void *previous_place)
{
	object->previous_place = ram_link_address(previous_place, 0u);
	object_sync_field(object, &object->previous_place);
}

/* the link 'address' a record of the program's data gives an object to start with at 'place', as the
   objects of the function's family keep it there (memory.ROM_OBJECT_LINKS, what the loader asks for when
   it makes the record): a native record, or the data in place, as object_unproject makes it of the bytes
   of an object that has only its handler and the link. None where the family keeps no link there, or
   the address is none of the program's data */
const void *object_link(uint32_t function, size_t place, uint32_t address)
{
	struct object object;
	union object_host host;

	if (address > 0xFFFFFFu || rom_pointer_if_any(address) == NULL)
		return NULL;
	memset(&object, 0, sizeof object);
	object.handler = function;
	switch (place)
	{
	case offsetof(struct object, parameter):
		object.parameter = address;
		object_unproject(&object, &host);
		return host.parameter;
	case offsetof(struct object, list_data):
		object.list_data = address;
		object_unproject(&object, &host);
		return host.list_data;
	default:
		return NULL;
	}
}

/* a link into sunset_fade.fade_list, whose place the code writes over later (memory.ROM_OVERWRITTEN):
   the pointer the C keeps, and its address into the object's bytes now, as the projection leaves them */
void host_set_sunset_fade_fade_list(struct object *object, const struct palette_fade_list *fade_list)
{
	object->sunset_fade.fade_list = rom_address(fade_list, 0u);
	object_host(object)->sunset_fade.fade_list = fade_list;
}

/* the object of the state's whose bytes hold 'place' (a view's: memory.ROM_VIEWS) */
static const struct object *object_containing(const void *place)
{
	const uintptr_t at = (uintptr_t)place;

	if (at - (uintptr_t)&game->object_area_1.spare_object < sizeof game->object_area_1.spare_object)
		return &game->object_area_1.spare_object;
	if (at - (uintptr_t)game->object_area_1.objects < sizeof game->object_area_1.objects)
		return &game->object_area_1.objects[(at - (uintptr_t)game->object_area_1.objects) / sizeof (struct object)];
	if (at - (uintptr_t)&game->object_area_2.spare_object < sizeof game->object_area_2.spare_object)
		return &game->object_area_2.spare_object;
	if (at - (uintptr_t)game->object_area_2.objects < sizeof game->object_area_2.objects)
		return &game->object_area_2.objects[(at - (uintptr_t)game->object_area_2.objects) / sizeof (struct object)];
	host_outside(place);
}

/* the host part of a struct race_car_rider (host_of): its object's at its place */
struct race_car_rider_host *race_car_rider_host(const struct race_car_rider *view)
{
	const struct object *object = object_containing(view);
	union object_host *host = object_host(object);

	if ((uintptr_t)view - (uintptr_t)object->race_car.riders < sizeof object->race_car.riders)
		return &host->race_car.riders[view - object->race_car.riders];
	host_outside(view);
}

/* the host part of a struct race_car_spray (host_of): its object's at its place */
struct race_car_spray_host *race_car_spray_host(const struct race_car_spray *view)
{
	const struct object *object = object_containing(view);
	union object_host *host = object_host(object);

	if ((uintptr_t)view - (uintptr_t)object->race_car.sprays < sizeof object->race_car.sprays)
		return &host->race_car.sprays[view - object->race_car.sprays];
	host_outside(view);
}

/* a record's link: the pointer for an address of the program's data, 'bias' bytes into the record it
   points at; none for 0 or for a value that is no such address (with no family to tell when a record's
   bytes are live, they hold whatever the code wrote: the test mode's memory test's patterns) */
static const void *rom_link(uint32_t address, uint32_t bias)
{
	return address == 0u ? NULL : rom_pointer_if_any(address - bias);
}

/* the address for a record's link: the pointer's; for none, what the bytes hold when that is no link (so
   that any value the code wrote by address comes back as it was) */
static uint32_t rom_link_address(const void *pointer, uint32_t held, uint32_t bias)
{
	return pointer != NULL || rom_link(held, bias) != NULL ? rom_address(pointer, bias) : held;
}

/* the link of a queue's record (memory.ROM_QUEUES): the pointer the address stands for, to the
   program's data or the state; none where there is no such place, or only by another address */
static const void *queue_link(uint32_t address)
{
	const void *pointer = place_if_any(address);

	return pointer != NULL && address_of(pointer) == address ? pointer : NULL;
}

/* whether 'object' is one of the state's objects (memory.HOST_RECORD_LISTS) */
static int host_record_object(const struct object *object)
{
	const uintptr_t place = (uintptr_t)object;

	if (object == &game->object_area_1.spare_object)
		return 1;
	if (place - (uintptr_t)game->object_area_1.objects < sizeof game->object_area_1.objects)
		return (place - (uintptr_t)game->object_area_1.objects) % sizeof (struct object) == 0u;
	if (object == &game->object_area_2.spare_object)
		return 1;
	if (place - (uintptr_t)game->object_area_2.objects < sizeof game->object_area_2.objects)
		return (place - (uintptr_t)game->object_area_2.objects) % sizeof (struct object) == 0u;
	return 0;
}

/* the address the original holds for a record an object keeps in its host part (memory.HOST_RECORD_LISTS):
   its place in the object's bytes; 0 for a pointer that is no such record */
static uint32_t host_record_address(const void *pointer)
{
	const uintptr_t place = (uintptr_t)pointer;

	if (pointer == &world->object_area_1_spare_object.palette_fade.upload.list)
		return address_of(&game->object_area_1.spare_object) + 0x28u;
	if (place - (uintptr_t)world->object_area_1_objects < sizeof world->object_area_1_objects)
	{
		const size_t index = (place - (uintptr_t)world->object_area_1_objects) / sizeof (union object_host);

		if (pointer == &world->object_area_1_objects[index].palette_fade.upload.list)
			return address_of(&game->object_area_1.objects[index]) + 0x28u;
	}
	if (pointer == &world->object_area_2_spare_object.palette_fade.upload.list)
		return address_of(&game->object_area_2.spare_object) + 0x28u;
	if (place - (uintptr_t)world->object_area_2_objects < sizeof world->object_area_2_objects)
	{
		const size_t index = (place - (uintptr_t)world->object_area_2_objects) / sizeof (union object_host);

		if (pointer == &world->object_area_2_objects[index].palette_fade.upload.list)
			return address_of(&game->object_area_2.objects[index]) + 0x28u;
	}
	return 0u;
}

/* the link of a queue's record whose bits say it leads to a native record (memory.QUEUE_FLAG_KINDS): the
   record of that kind at an address of the program's data, or the one an object keeps in its host part;
   none where there is none, or only by another address */
static const void *queue_view(unsigned kind, uint32_t address)
{
	const void *pointer = NULL;

	if ((address >> 20 & 0xFu) == 2u)
	{
		struct object *object = (struct object *)ram_link(address - 0x28u);

		if (object != NULL && host_record_object(object) && object_family(object) == OBJECT_FAMILY_palette_fade)
			pointer = &object_host(object)->palette_fade.upload.list;
	}
	if (pointer != NULL)
		return pointer;
	pointer = rom_view(kind, address);
	return pointer != NULL && address_of(pointer) == address ? pointer : NULL;
}

/* the address the original holds for a queue's link: a record an object keeps in its host part's place in
   the object's bytes (memory.HOST_RECORD_LISTS), any other pointer's address_of */
static uint32_t queue_address(const void *link)
{
	const uint32_t address = host_record_address(link);

	return address != 0u ? address : address_of(link);
}

/* the bytes of a struct palette_upload: past the end of its array, where the code's own bound lets one more in,
   those of the fields there */
static uint32_t palette_upload_word(const struct palette_upload *record)
{
	if (record == game->screen_1.palette_uploads + 0x7F)
		return game->screen_1.unpack_state + 0x10000u * game->screen_1.unpack_read_place + 0x1000000u * game->screen_1.unpack_write_place;
	if (record == game->screen_2.palette_uploads + 0x7F)
		return game->screen_2.unpack_state + 0x10000u * game->screen_2.unpack_read_place + 0x1000000u * game->screen_2.unpack_write_place;
	return record->colour_record;
}

/* and a value into them */
static void palette_upload_set_word(struct palette_upload *record, uint32_t word)
{
	struct screen *holder = NULL;

	if (record == game->screen_1.palette_uploads + 0x7F)
		holder = &game->screen_1;
	else if (record == game->screen_2.palette_uploads + 0x7F)
		holder = &game->screen_2;
	if (holder == NULL)
	{
		record->colour_record = word;
		return;
	}
	holder->unpack_state = (uint16_t)word;
	holder->unpack_read_place = (uint8_t)(word >> 16);
	holder->unpack_write_place = (uint8_t)(word >> 24);
}

/* a struct palette_upload's host part from its bytes */
static void palette_upload_unproject(const struct palette_upload *record, struct palette_upload_host *host)
{
	const uint32_t word = record->colour_record;

	host->colour_record = (word & 0x80000000u) != 0u ? queue_view(ROM_RECORD_palette_block_list, word & 0x7FFFFFFFu) : queue_link(word & 0x7FFFFFFFu);
	host->list_flag = word & 0x80000000u;
}

/* the host part of a struct palette_upload (host_of): of the state's arrays, in struct world, by its place; of
   any other, one made from its bytes each time */
struct palette_upload_host *palette_upload_host(const struct palette_upload *palette_upload)
{
	static struct palette_upload_host elsewhere;
	uint32_t word;

	if (palette_upload >= game->screen_1.palette_uploads && palette_upload < game->screen_1.palette_uploads + 0x7F)
		return &world->screen_1_palette_uploads[palette_upload - game->screen_1.palette_uploads];
	if (palette_upload >= game->screen_2.palette_uploads && palette_upload < game->screen_2.palette_uploads + 0x7F)
		return &world->screen_2_palette_uploads[palette_upload - game->screen_2.palette_uploads];
	word = palette_upload_word(palette_upload);
	elsewhere.colour_record = (word & 0x80000000u) != 0u ? queue_view(ROM_RECORD_palette_block_list, word & 0x7FFFFFFFu) : rom_pointer(word & 0x7FFFFFFFu);
	elsewhere.list_flag = word & 0x80000000u;
	return &elsewhere;
}

/* a link and its other bits into a struct palette_upload, its host part and its bytes:
   the address the original holds there, with those bits */
void host_set_palette_upload(struct palette_upload *palette_upload, const void *link, uint32_t bits)
{
	struct palette_upload_host *host;

	palette_upload_set_word(palette_upload, queue_address(link) | bits);
	host = palette_upload_host(palette_upload);
	host->colour_record = link;
	host->list_flag = bits;
}

/* a struct unpack_request's host part from its bytes */
static void unpack_request_unproject(const struct unpack_request *record, struct unpack_request_host *host)
{
	const uint32_t word = record->packed_data;

	host->packed_data = queue_link(word);
}

/* the host part of a struct unpack_request (host_of): of the state's arrays, in struct world, by its place; of
   any other, one made from its bytes each time */
struct unpack_request_host *unpack_request_host(const struct unpack_request *unpack_request)
{
	static struct unpack_request_host elsewhere;
	uint32_t word;

	if (unpack_request >= game->screen_1.unpack_queue && unpack_request < game->screen_1.unpack_queue + 0x40)
		return &world->screen_1_unpack_queue[unpack_request - game->screen_1.unpack_queue];
	if (unpack_request >= game->screen_2.unpack_queue && unpack_request < game->screen_2.unpack_queue + 0x40)
		return &world->screen_2_unpack_queue[unpack_request - game->screen_2.unpack_queue];
	word = unpack_request->packed_data;
	elsewhere.packed_data = rom_pointer(word);
	return &elsewhere;
}

/* a link into a struct unpack_request, its host part and its bytes:
   the address the original holds there */
void host_set_unpack_request(struct unpack_request *unpack_request, const uint8_t *link)
{
	struct unpack_request_host *host;

	unpack_request->packed_data = address_of(link);
	host = unpack_request_host(unpack_request);
	host->packed_data = link;
}

/* a struct car_hit_box's ROM fields into its bytes: the addresses the original holds there */
static void car_hit_box_project(struct car_hit_box *record, const struct car_hit_box_host *host)
{
	record->racer_record = ram_link_address(host->racer_record, record->racer_record);
}

/* and back: the pointers from its bytes */
static void car_hit_box_unproject(const struct car_hit_box *record, struct car_hit_box_host *host)
{
	host->racer_record = ram_link(record->racer_record);
}

/* the host part of a struct car_hit_box of the state's (host_of): its struct car_hit_box_host in struct world, by its place */
struct car_hit_box_host *car_hit_box_host(const struct car_hit_box *car_hit_box)
{
	if (car_hit_box >= game->screen_1.car_hit_boxes && car_hit_box < game->screen_1.car_hit_boxes + 0x8)
		return &world->screen_1.car_hit_boxes[car_hit_box - game->screen_1.car_hit_boxes];
	if (car_hit_box == &game->screen_1.player_car_hit_box)
		return &world->screen_1.player_car_hit_box;
	if (car_hit_box >= game->screen_2.car_hit_boxes && car_hit_box < game->screen_2.car_hit_boxes + 0x8)
		return &world->screen_2.car_hit_boxes[car_hit_box - game->screen_2.car_hit_boxes];
	if (car_hit_box == &game->screen_2.player_car_hit_box)
		return &world->screen_2.player_car_hit_box;
	host_outside(car_hit_box);
}

/* a struct depth_list's ROM fields into its bytes: the addresses the original holds there */
static void depth_list_project(struct depth_list *record, const struct depth_list_host *host)
{
	if (host->tail != NULL)
		record->tail = (uint16_t)address_of(host->tail);
}

/* and back: the pointers from its bytes, in the page of the address 'page' (its holder's sprite_list_last) */
static void depth_list_unproject(const struct depth_list *record, struct depth_list_host *host, uint32_t page)
{
	host->tail = board_array_link((page & 0xFFFF0000u) | record->tail, sprites->entries, sizeof sprites->entries);
}

/* the host part of a struct depth_list of the state's (host_of): its struct depth_list_host in struct world, by its place */
struct depth_list_host *depth_list_host(const struct depth_list *depth_list)
{
	if (depth_list >= game->screen_1.depth_layers && depth_list < game->screen_1.depth_layers + 0x200)
		return &world->screen_1.depth_layers[depth_list - game->screen_1.depth_layers];
	if (depth_list >= game->screen_2.depth_layers && depth_list < game->screen_2.depth_layers + 0x200)
		return &world->screen_2.depth_layers[depth_list - game->screen_2.depth_layers];
	host_outside(depth_list);
}

/* the offset in a struct object_area of an object of its own: the low half of the address the original keeps for
   it (the blocks start a 64 KB page each: memory.STATE_LOW_LINK_ARRAYS) */
static uint16_t object_area_offset(const struct object_area *holder, const struct object *object)
{
	if (object == &holder->spare_object)
		return 0x100u;
	for (uint32_t index = 0; index < 0x7Cu; index++)
		if (object == &holder->objects[index])
			return 0x400u + 0x100u * index;
	host_outside(object);
}

/* and back: the object of a struct object_area's that starts at 'offset' in it; none for any other offset */
static struct object *object_area_object(const struct object_area *holder, uint16_t offset)
{
	struct object_area *area = NULL;

	if (holder == &game->object_area_1)
		area = &game->object_area_1;
	else if (holder == &game->object_area_2)
		area = &game->object_area_2;
	else
		host_outside(holder);
	if (offset == 0x100u)
		return &area->spare_object;
	if (offset >= 0x400u && (offset - 0x400u) % 0x100u == 0u && (offset - 0x400u) / 0x100u < 0x7Cu)
		return &area->objects[(offset - 0x400u) / 0x100u];
	return NULL;
}

/* a struct object_list's links into its bytes: each object's offset in its holder 'holder' */
static void object_list_project(struct object_list *record, const struct object_list_host *host, const struct object_area *holder)
{
	for (size_t index = 0; index < 0x7F; index++)
		if (host->objects[index] != NULL)
			record->objects[index] = object_area_offset(holder, host->objects[index]);
}

/* and back: the objects of its holder that start at its bytes (none for any other value) */
static void object_list_unproject(const struct object_list *record, struct object_list_host *host, const struct object_area *holder)
{
	for (size_t index = 0; index < 0x7F; index++)
		host->objects[index] = object_area_object(holder, record->objects[index]);
}

/* the host part of a struct object_list of the state's (host_of): its struct object_list_host in its holder's, by its place */
struct object_list_host *object_list_host(const struct object_list *object_list)
{
	if (object_list >= game->object_area_1.object_lists && object_list < game->object_area_1.object_lists + 0x2)
		return &world->object_area_1.object_lists[object_list - game->object_area_1.object_lists];
	if (object_list >= game->object_area_2.object_lists && object_list < game->object_area_2.object_lists + 0x2)
		return &world->object_area_2.object_lists[object_list - game->object_area_2.object_lists];
	host_outside(object_list);
}

/* a struct object_list's host part made again from its bytes, after a clear of them (memory.STATE_LOW_LINK_ARRAYS) */
void object_list_sync(const struct object_list *object_list)
{
	if (object_list >= game->object_area_1.object_lists && object_list < game->object_area_1.object_lists + 0x2)
		object_list_unproject(object_list, object_list_host(object_list), &game->object_area_1);
	else if (object_list >= game->object_area_2.object_lists && object_list < game->object_area_2.object_lists + 0x2)
		object_list_unproject(object_list, object_list_host(object_list), &game->object_area_2);
	else
		host_outside(object_list);
}

/* a struct car's ROM fields into its bytes: the addresses the original holds there */
static void car_project(struct car *record, const struct car_host *host)
{
	record->object = ram_link_address(host->object, record->object);
	record->window_record = ram_link_address(host->window_record, record->window_record);
	record->torque_curves = rom_link_address(host->torque_curves, record->torque_curves, 0u);
	record->gear_ratios = rom_link_address(host->gear_ratios, record->gear_ratios, 0u);
	record->handling = rom_link_address(host->handling, record->handling, 0u);
	record->course_entry = rom_link_address(host->course_entry, record->course_entry, 0u);
	record->crash_table = rom_link_address(host->crash_table, record->crash_table, 0u);
	record->surface_entry_1 = rom_link_address(host->surface_entry_1, record->surface_entry_1, 0u);
	record->surface_entry_2 = rom_link_address(host->surface_entry_2, record->surface_entry_2, 0u);
}

/* and back: the pointers from its bytes */
static void car_unproject(const struct car *record, struct car_host *host)
{
	host->object = ram_link(record->object);
	host->window_record = ram_link(record->window_record);
	host->torque_curves = rom_link(record->torque_curves, 0u);
	host->gear_ratios = rom_link(record->gear_ratios, 0u);
	host->handling = rom_view_link(ROM_RECORD_car_handling, record->handling, 0u);
	host->course_entry = rom_view_link(ROM_RECORD_course_entry, record->course_entry, 0u);
	host->crash_table = rom_link(record->crash_table, 0u);
	host->surface_entry_1 = rom_link(record->surface_entry_1, 0u);
	host->surface_entry_2 = rom_link(record->surface_entry_2, 0u);
}

/* the host part of a struct car of the state's (host_of): its struct car_host in struct world, by its place */
struct car_host *car_host(const struct car *car)
{
	if (car == &game->screen_1.car)
		return &world->screen_1_car;
	if (car == &game->screen_2.car)
		return &world->screen_2_car;
	host_outside(car);
}

/* a struct car's host part made again from its bytes, after a clear of them (memory.ROM_FIELD_SYNCS) */
void car_sync(const struct car *car)
{
	car_unproject(car, car_host(car));
}

/* a struct object_area's ROM fields into its bytes: the addresses the original holds there */
static void object_area_project(struct object_area *record, const struct object_area_host *host)
{
	record->frame_list = ram_link_address(host->frame_list, record->frame_list);
	if (host->list_first == NULL)    /* (memory.STATE_LOW_LINK_CURSORS) */
		record->list_first = ram_link_address(NULL, record->list_first);
	for (size_t index = 0; index < 0x2; index++)
		if (host->list_first != NULL && host->list_first >= host->object_lists[index].objects && host->list_first < host->object_lists[index].objects + 0x7F)
			record->list_first = ram_link_address(&record->object_lists[index].objects[host->list_first - host->object_lists[index].objects], record->list_first);
	record->next_frame_list = ram_link_address(host->next_frame_list, record->next_frame_list);
	if (host->list_end == NULL)    /* (memory.STATE_LOW_LINK_CURSORS) */
		record->list_end = ram_link_address(NULL, record->list_end);
	for (size_t index = 0; index < 0x2; index++)
		if (host->list_end != NULL && host->list_first != NULL && host->list_first >= host->object_lists[index].objects && host->list_first < host->object_lists[index].objects + 0x7F)
			record->list_end = ram_link_address(&record->object_lists[index].objects[host->list_end - host->object_lists[index].objects], record->list_end);
	for (size_t index = 0; index < 0x2; index++)
		object_list_project(&record->object_lists[index], &host->object_lists[index], record);
}

/* and back: the pointers from its bytes */
static void object_area_unproject(const struct object_area *record, struct object_area_host *host)
{
	host->frame_list = ram_link(record->frame_list);
	{    /* (memory.STATE_LOW_LINK_CURSORS) */
		const uint16_t *entry = ram_link(record->list_first);

		host->list_first = NULL;
		for (size_t index = 0; index < 0x2; index++)
			if (entry != NULL && entry >= record->object_lists[index].objects && entry < record->object_lists[index].objects + 0x7F)
				host->list_first = &host->object_lists[index].objects[entry - record->object_lists[index].objects];
	}
	host->next_frame_list = ram_link(record->next_frame_list);
	{    /* (memory.STATE_LOW_LINK_CURSORS) */
		const uint16_t *entry = ram_link(record->list_end);
		const uint16_t *first = ram_link(record->list_first);

		host->list_end = NULL;
		for (size_t index = 0; index < 0x2; index++)
			if (entry != NULL && first != NULL && first >= record->object_lists[index].objects && first < record->object_lists[index].objects + 0x7F)
				host->list_end = &host->object_lists[index].objects[entry - record->object_lists[index].objects];
	}
	for (size_t index = 0; index < 0x2; index++)
		object_list_unproject(&record->object_lists[index], &host->object_lists[index], record);
}

/* the host part of a struct object_area of the state's (host_of): its struct object_area_host in struct world, by its place */
struct object_area_host *object_area_host(const struct object_area *object_area)
{
	if (object_area == &game->object_area_1)
		return &world->object_area_1;
	if (object_area == &game->object_area_2)
		return &world->object_area_2;
	host_outside(object_area);
}

/* a struct object_area's host part made again from its bytes, after a clear of them (memory.ROM_FIELD_SYNCS) */
void object_area_sync(const struct object_area *object_area)
{
	object_area_unproject(object_area, object_area_host(object_area));
}

/* a struct screen's ROM fields into its bytes: the addresses the original holds there */
static void screen_project(struct screen *record, const struct screen_host *host)
{
	record->race_copy = ram_link_address(host->race_copy, record->race_copy);
	record->race = ram_link_address(host->race, record->race);
	record->leader_record = ram_link_address(host->leader_record, record->leader_record);
	record->last_record = ram_link_address(host->last_record, record->last_record);
	record->ahead_record = ram_link_address(host->ahead_record, record->ahead_record);
	record->behind_record = ram_link_address(host->behind_record, record->behind_record);
	record->next_sprite_place = ram_link_address(host->next_sprite_place, record->next_sprite_place);
	if (host->sprite_list_last != NULL)
		record->sprite_list_last = address_of(host->sprite_list_last);
	if (host->sprite_list_limit != NULL)
		record->sprite_list_limit = address_of(host->sprite_list_limit);
	record->shown_view = ram_link_address(host->shown_view, record->shown_view);
	record->road_palette_fades = rom_link_address(host->road_palette_fades, record->road_palette_fades, 0u);
	record->host_record = ram_link_address(host->host_record, record->host_record);
	record->own_hit_box = ram_link_address(host->own_hit_box, record->own_hit_box);
	record->unpack_source = rom_link_address(host->unpack_source, record->unpack_source, 0u);
	record->dj_mouth_shapes = rom_link_address(host->dj_mouth_shapes, record->dj_mouth_shapes, 0u);
	record->lcd_scroll_request = rom_link_address(host->lcd_scroll_request, record->lcd_scroll_request, 0u);
	if (host->lcd_scroll != NULL)
		record->lcd_scroll = rom_address(host->lcd_scroll, 0u);
	record->traffic_racer_list = ram_link_address(host->traffic_racer_list, record->traffic_racer_list);
	for (size_t index = 0; index < 0x200; index++)
		depth_list_project(&record->depth_layers[index], &host->depth_layers[index]);
	for (size_t index = 0; index < 0x8; index++)
		car_hit_box_project(&record->car_hit_boxes[index], &host->car_hit_boxes[index]);
	car_hit_box_project(&record->player_car_hit_box, &host->player_car_hit_box);
}

/* and back: the pointers from its bytes */
static void screen_unproject(const struct screen *record, struct screen_host *host)
{
	host->race_copy = ram_link(record->race_copy);
	host->race = ram_link(record->race);
	host->leader_record = ram_link(record->leader_record);
	host->last_record = ram_link(record->last_record);
	host->ahead_record = ram_link(record->ahead_record);
	host->behind_record = ram_link(record->behind_record);
	host->next_sprite_place = ram_link(record->next_sprite_place);
	host->sprite_list_last = board_array_link(record->sprite_list_last, sprites->entries, sizeof sprites->entries);
	host->sprite_list_limit = board_array_link(record->sprite_list_limit, sprites->entries, sizeof sprites->entries);
	host->shown_view = ram_link(record->shown_view);
	host->road_palette_fades = rom_view_link(ROM_RECORD_palette_fade_list, record->road_palette_fades, 0u);
	host->host_record = ram_link(record->host_record);
	host->own_hit_box = ram_link(record->own_hit_box);
	host->unpack_source = rom_link(record->unpack_source, 0u);
	host->dj_mouth_shapes = rom_link(record->dj_mouth_shapes, 0u);
	host->lcd_scroll_request = rom_link(record->lcd_scroll_request, 0u);
	host->lcd_scroll = rom_link(record->lcd_scroll, 0u);
	host->traffic_racer_list = ram_link(record->traffic_racer_list);
	for (size_t index = 0; index < 0x200; index++)
		depth_list_unproject(&record->depth_layers[index], &host->depth_layers[index], record->sprite_list_last);
	for (size_t index = 0; index < 0x8; index++)
		car_hit_box_unproject(&record->car_hit_boxes[index], &host->car_hit_boxes[index]);
	car_hit_box_unproject(&record->player_car_hit_box, &host->player_car_hit_box);
}

/* the host part of a struct screen of the state's (host_of): its struct screen_host in struct world, by its place */
struct screen_host *screen_host(const struct screen *screen)
{
	if (screen == &game->screen_1)
		return &world->screen_1;
	if (screen == &game->screen_2)
		return &world->screen_2;
	host_outside(screen);
}

/* a struct screen's host part made again from its bytes, after a clear of them (memory.ROM_FIELD_SYNCS) */
void screen_sync(const struct screen *screen)
{
	screen_unproject(screen, screen_host(screen));
}

/* the host part of the record at an address made again from its bytes, after a clear of them by address
   (memory.ROM_FIELD_SYNCS) */
void host_sync_at(uint32_t address)
{
	const void *place = ram(address);

	if (place == &game->screen_1.car)
	{
		car_unproject(&game->screen_1.car, &world->screen_1_car);
		return;
	}
	if (place == &game->screen_2.car)
	{
		car_unproject(&game->screen_2.car, &world->screen_2_car);
		return;
	}
	if (place == &game->object_area_1)
	{
		object_area_unproject(&game->object_area_1, &world->object_area_1);
		return;
	}
	if (place == &game->object_area_2)
	{
		object_area_unproject(&game->object_area_2, &world->object_area_2);
		return;
	}
	if (place == &game->screen_1)
	{
		screen_unproject(&game->screen_1, &world->screen_1);
		return;
	}
	if (place == &game->screen_2)
	{
		screen_unproject(&game->screen_2, &world->screen_2);
		return;
	}
	object_sync((const struct object *)place);
}

/* the game's variables the C keeps in the host's memory (struct world), the runtime's one world's */
static struct world first_world;
struct world *world = &first_world;

/* cleared with the work RAM */
void world_clear(void)
{
	memset(world, 0, sizeof *world);
}

/* into the work RAM at their places, where the state's hash and the code that reaches memory by its
   address read them */
void world_project(void)
{
	game->waiting_task_stack = world->waiting_task_stack;
	game->vblanks_since_start = world->vblanks_since_start;
	game->debug_timer_rounds = world->debug_timer_rounds;
	game->sprite_list_buffers = world->sprite_list_buffers;
	game->sprite_lists_set_up = world->sprite_lists_set_up;
	game->single_task = world->single_task;
	game->game_frame_count = world->game_frame_count;
	game->send_video_registers = world->send_video_registers;
	game->task_swapping = world->task_swapping;
	game->second_task_waiting = world->second_task_waiting;
	game->timer_interrupts_left = world->timer_interrupts_left;
	game->vblank_counter = world->vblank_counter;
	game->cleared_on_race_over = world->cleared_on_race_over;
	for (size_t index = 0; index < 0x8; index++)
		game->car_numbers[index] = world->car_numbers[index];
	game->link_wait_frames_start = world->link_wait_frames_start;
	game->total_time_count = world->total_time_count;
	game->player_count = world->player_count;
	game->link_off = world->link_off;
	game->link_failed = world->link_failed;
	game->link_wait_frames = world->link_wait_frames;
	game->network_check_blink_counter = world->network_check_blink_counter;
	game->isdn_players_this_side = world->isdn_players_this_side;
	game->isdn_players_other_side = world->isdn_players_other_side;
	game->link_wait_count = world->link_wait_count;
	game->chute_entry_offset = world->chute_entry_offset;
	for (size_t index = 0; index < 0x2; index++)
		game->wheel_motor[index] = world->wheel_motor[index];
	game->switches = world->switches;
	game->previous_switches = world->previous_switches;
	game->switches_pressed = world->switches_pressed;
	game->switches_released = world->switches_released;
	game->second_io_chip_port_f = world->second_io_chip_port_f;
	game->seat_1_player = world->seat_1_player;
	game->seat_2_player = world->seat_2_player;
	for (size_t index = 0; index < 0x10; index++)
		game->lcd_send_buffer_1[index] = world->lcd_send_buffer_1[index];
	for (size_t index = 0; index < 0x10; index++)
		game->lcd_send_buffer_2[index] = world->lcd_send_buffer_2[index];
	game->lcd_restart_frames = world->lcd_restart_frames;
	game->lcd_send_step = world->lcd_send_step;
	game->lcd_busy = world->lcd_busy;
	game->lcd_init_step = world->lcd_init_step;
	game->test_mode_on = world->test_mode_on;
	game->test_mode_flags = world->test_mode_flags;
	game->test_mode_cursor = world->test_mode_cursor;
	game->test_mode_page_cursor = world->test_mode_page_cursor;
	game->test_mode_routine = function_address(world->test_mode_routine);
	game->test_mode_buttons = world->test_mode_buttons;
	game->test_mode_buttons_previous = world->test_mode_buttons_previous;
	game->test_mode_buttons_pressed = world->test_mode_buttons_pressed;
	game->test_mode_buttons_released = world->test_mode_buttons_released;
	game->test_mode_blink_timer = world->test_mode_blink_timer;
	game->sound_test_number_a = world->sound_test_number_a;
	game->sound_test_number_b = world->sound_test_number_b;
	game->test_mode_sound_queue_write = world->test_mode_sound_queue_write;
	game->test_mode_sound_queue_read = world->test_mode_sound_queue_read;
	for (size_t index = 0; index < 0x10; index++)
		game->test_mode_sound_queue[index] = world->test_mode_sound_queue[index];
	game->test_mode_privilege_mode = world->test_mode_privilege_mode;
	spare_object_project(&game->object_area_1.spare_object, &world->object_area_1_spare_object);
	for (size_t index = 0; index < 0x7C; index++)
		object_project(&game->object_area_1.objects[index], &world->object_area_1_objects[index]);
	spare_object_project(&game->object_area_2.spare_object, &world->object_area_2_spare_object);
	for (size_t index = 0; index < 0x7C; index++)
		object_project(&game->object_area_2.objects[index], &world->object_area_2_objects[index]);
	car_project(&game->screen_1.car, &world->screen_1_car);
	car_project(&game->screen_2.car, &world->screen_2_car);
	object_area_project(&game->object_area_1, &world->object_area_1);
	object_area_project(&game->object_area_2, &world->object_area_2);
	screen_project(&game->screen_1, &world->screen_1);
	screen_project(&game->screen_2, &world->screen_2);
	if (world->test_mode_prompt_text != NULL)
		game->test_mode_prompt_text = rom_address(world->test_mode_prompt_text, 0u);
	else if (world->test_mode_blink_address != NULL)
		game->test_mode_prompt_text = address_of(world->test_mode_blink_address);
	game->screen_1.io_chip = device_field_address(game->screen_1.io_chip);
	game->screen_2.io_chip = device_field_address(game->screen_2.io_chip);
	game->screen_1.mixer = device_field_address(game->screen_1.mixer);
	game->screen_2.mixer = device_field_address(game->screen_2.mixer);
	game->screen_1.palette_ram = device_field_address(game->screen_1.palette_ram);
	game->screen_2.palette_ram = device_field_address(game->screen_2.palette_ram);
	game->screen_1.unpack_copy_source = device_field_address(game->screen_1.unpack_copy_source);
	game->screen_2.unpack_copy_source = device_field_address(game->screen_2.unpack_copy_source);
	game->screen_1.unpack_destination = device_field_address(game->screen_1.unpack_destination);
	game->screen_2.unpack_destination = device_field_address(game->screen_2.unpack_destination);
	for (size_t index = 0; index < 0x40; index++)
		game->screen_1.unpack_queue[index].destination = device_field_address(game->screen_1.unpack_queue[index].destination);
	for (size_t index = 0; index < 0x40; index++)
		game->screen_2.unpack_queue[index].destination = device_field_address(game->screen_2.unpack_queue[index].destination);
	object_devices(&game->object_area_1.spare_object, device_field_address);
	for (size_t index = 0; index < 0x7C; index++)
		object_devices(&game->object_area_1.objects[index], device_field_address);
	object_devices(&game->object_area_2.spare_object, device_field_address);
	for (size_t index = 0; index < 0x7C; index++)
		object_devices(&game->object_area_2.objects[index], device_field_address);
	game->object_area_1.spare_object.handler = function_address(game->object_area_1.spare_object.handler);
	for (size_t index = 0; index < 0x7C; index++)
		game->object_area_1.objects[index].handler = function_address(game->object_area_1.objects[index].handler);
	game->object_area_2.spare_object.handler = function_address(game->object_area_2.spare_object.handler);
	for (size_t index = 0; index < 0x7C; index++)
		game->object_area_2.objects[index].handler = function_address(game->object_area_2.objects[index].handler);
}

/* back from the work RAM, after code that reaches memory by its address */
void world_unproject(void)
{
	game->object_area_1.spare_object.handler = address_function(game->object_area_1.spare_object.handler);
	for (size_t index = 0; index < 0x7C; index++)
		game->object_area_1.objects[index].handler = address_function(game->object_area_1.objects[index].handler);
	game->object_area_2.spare_object.handler = address_function(game->object_area_2.spare_object.handler);
	for (size_t index = 0; index < 0x7C; index++)
		game->object_area_2.objects[index].handler = address_function(game->object_area_2.objects[index].handler);
	game->screen_1.io_chip = device_field_place(game->screen_1.io_chip);
	game->screen_2.io_chip = device_field_place(game->screen_2.io_chip);
	game->screen_1.mixer = device_field_place(game->screen_1.mixer);
	game->screen_2.mixer = device_field_place(game->screen_2.mixer);
	game->screen_1.palette_ram = device_field_place(game->screen_1.palette_ram);
	game->screen_2.palette_ram = device_field_place(game->screen_2.palette_ram);
	game->screen_1.unpack_copy_source = device_field_place(game->screen_1.unpack_copy_source);
	game->screen_2.unpack_copy_source = device_field_place(game->screen_2.unpack_copy_source);
	game->screen_1.unpack_destination = device_field_place(game->screen_1.unpack_destination);
	game->screen_2.unpack_destination = device_field_place(game->screen_2.unpack_destination);
	for (size_t index = 0; index < 0x40; index++)
		game->screen_1.unpack_queue[index].destination = device_field_place(game->screen_1.unpack_queue[index].destination);
	for (size_t index = 0; index < 0x40; index++)
		game->screen_2.unpack_queue[index].destination = device_field_place(game->screen_2.unpack_queue[index].destination);
	object_devices(&game->object_area_1.spare_object, device_field_place);
	for (size_t index = 0; index < 0x7C; index++)
		object_devices(&game->object_area_1.objects[index], device_field_place);
	object_devices(&game->object_area_2.spare_object, device_field_place);
	for (size_t index = 0; index < 0x7C; index++)
		object_devices(&game->object_area_2.objects[index], device_field_place);
	memset(&world->object_area_1_spare_object, 0, sizeof world->object_area_1_spare_object);
	for (size_t index = 0; index < 0x7C; index++)
		object_unproject(&game->object_area_1.objects[index], &world->object_area_1_objects[index]);
	memset(&world->object_area_2_spare_object, 0, sizeof world->object_area_2_spare_object);
	for (size_t index = 0; index < 0x7C; index++)
		object_unproject(&game->object_area_2.objects[index], &world->object_area_2_objects[index]);
	for (size_t index = 0; index < 0x7F; index++)
		palette_upload_unproject(&game->screen_1.palette_uploads[index], &world->screen_1_palette_uploads[index]);
	for (size_t index = 0; index < 0x7F; index++)
		palette_upload_unproject(&game->screen_2.palette_uploads[index], &world->screen_2_palette_uploads[index]);
	for (size_t index = 0; index < 0x40; index++)
		unpack_request_unproject(&game->screen_1.unpack_queue[index], &world->screen_1_unpack_queue[index]);
	for (size_t index = 0; index < 0x40; index++)
		unpack_request_unproject(&game->screen_2.unpack_queue[index], &world->screen_2_unpack_queue[index]);
	car_unproject(&game->screen_1.car, &world->screen_1_car);
	car_unproject(&game->screen_2.car, &world->screen_2_car);
	object_area_unproject(&game->object_area_1, &world->object_area_1);
	object_area_unproject(&game->object_area_2, &world->object_area_2);
	screen_unproject(&game->screen_1, &world->screen_1);
	screen_unproject(&game->screen_2, &world->screen_2);
	world->test_mode_blink_address = board_array_link(game->test_mode_prompt_text, video->text_layer, sizeof video->text_layer);
	world->test_mode_prompt_text = rom_view_link(ROM_RECORD_test_mode_text_line, game->test_mode_prompt_text, 0u);
	world->waiting_task_stack = game->waiting_task_stack;
	world->vblanks_since_start = game->vblanks_since_start;
	world->debug_timer_rounds = game->debug_timer_rounds;
	world->sprite_list_buffers = game->sprite_list_buffers;
	world->sprite_lists_set_up = game->sprite_lists_set_up;
	world->single_task = game->single_task;
	world->game_frame_count = game->game_frame_count;
	world->send_video_registers = game->send_video_registers;
	world->task_swapping = game->task_swapping;
	world->second_task_waiting = game->second_task_waiting;
	world->timer_interrupts_left = game->timer_interrupts_left;
	world->vblank_counter = game->vblank_counter;
	world->cleared_on_race_over = game->cleared_on_race_over;
	for (size_t index = 0; index < 0x8; index++)
		world->car_numbers[index] = game->car_numbers[index];
	world->link_wait_frames_start = game->link_wait_frames_start;
	world->total_time_count = game->total_time_count;
	world->player_count = game->player_count;
	world->link_off = game->link_off;
	world->link_failed = game->link_failed;
	world->link_wait_frames = game->link_wait_frames;
	world->network_check_blink_counter = game->network_check_blink_counter;
	world->isdn_players_this_side = game->isdn_players_this_side;
	world->isdn_players_other_side = game->isdn_players_other_side;
	world->link_wait_count = game->link_wait_count;
	world->chute_entry_offset = game->chute_entry_offset;
	for (size_t index = 0; index < 0x2; index++)
		world->wheel_motor[index] = game->wheel_motor[index];
	world->switches = game->switches;
	world->previous_switches = game->previous_switches;
	world->switches_pressed = game->switches_pressed;
	world->switches_released = game->switches_released;
	world->second_io_chip_port_f = game->second_io_chip_port_f;
	world->seat_1_player = game->seat_1_player;
	world->seat_2_player = game->seat_2_player;
	for (size_t index = 0; index < 0x10; index++)
		world->lcd_send_buffer_1[index] = game->lcd_send_buffer_1[index];
	for (size_t index = 0; index < 0x10; index++)
		world->lcd_send_buffer_2[index] = game->lcd_send_buffer_2[index];
	world->lcd_restart_frames = game->lcd_restart_frames;
	world->lcd_send_step = game->lcd_send_step;
	world->lcd_busy = game->lcd_busy;
	world->lcd_init_step = game->lcd_init_step;
	world->test_mode_on = game->test_mode_on;
	world->test_mode_flags = game->test_mode_flags;
	world->test_mode_cursor = game->test_mode_cursor;
	world->test_mode_page_cursor = game->test_mode_page_cursor;
	world->test_mode_routine = address_function(game->test_mode_routine);
	world->test_mode_buttons = game->test_mode_buttons;
	world->test_mode_buttons_previous = game->test_mode_buttons_previous;
	world->test_mode_buttons_pressed = game->test_mode_buttons_pressed;
	world->test_mode_buttons_released = game->test_mode_buttons_released;
	world->test_mode_blink_timer = game->test_mode_blink_timer;
	world->sound_test_number_a = game->sound_test_number_a;
	world->sound_test_number_b = game->sound_test_number_b;
	world->test_mode_sound_queue_write = game->test_mode_sound_queue_write;
	world->test_mode_sound_queue_read = game->test_mode_sound_queue_read;
	for (size_t index = 0; index < 0x10; index++)
		world->test_mode_sound_queue[index] = game->test_mode_sound_queue[index];
	world->test_mode_privilege_mode = game->test_mode_privilege_mode;
}


/* the arrays of the board's areas table.c's descriptors name by number (enum board_array): their first and
   last values' addresses and the bytes of a value, what the loader holds a link of the program's data to */
const game_board_array game_board_arrays[] =
{
	[BOARD_ARRAY_bookkeeping] = { 0x00701F00u, 0x00701FF8u, 2u },
	[BOARD_ARRAY_entries] = { 0x00400000u, 0x0041FFF0u, 16u },
	[BOARD_ARRAY_line_tables] = { 0x0031C000u, 0x0031DFFEu, 2u },
	[BOARD_ARRAY_text_layer] = { 0x0031F000u, 0x0031FEFEu, 2u },
};
/* the halfword at 'offset' (even) of a struct volume_range as the V70 holds it, made of the fields there */
static uint16_t volume_range_halfword_at(const struct volume_range *record, size_t offset)
{
	switch (offset)
	{
	case 0x0:
		return record->low | record->high << 8u;
	}
	host_outside((const uint8_t *)record + offset);
}

/* the store of a halfword at 'offset' (even) of a struct volume_range, as the V70 holds it, into the fields there */
static void volume_range_set_halfword_at(struct volume_range *record, size_t offset, uint16_t value)
{
	switch (offset)
	{
	case 0x0:
		record->low = value & 0xFFu;
		record->high = value >> 8u;
		return;
	}
	host_outside((const uint8_t *)record + offset);
}

/* the halfword at 'offset' (even) of a struct settings as the V70 holds it, made of the fields there */
static uint16_t settings_halfword_at(const struct settings *record, size_t offset)
{
	if (offset >= 0x30u && offset < 0x32u)
		return volume_range_halfword_at(&record->volume_ranges[0], offset - 0x30u);
	if (offset >= 0x32u && offset < 0x34u)
		return volume_range_halfword_at(&record->volume_ranges[1], offset - 0x32u);
	if (offset >= 0x34u && offset < 0x36u)
		return volume_range_halfword_at(&record->volume_ranges[2], offset - 0x34u);
	if (offset >= 0x36u && offset < 0x38u)
		return volume_range_halfword_at(&record->volume_ranges[3], offset - 0x36u);
	if (offset >= 0x38u && offset < 0x3Au)
		return volume_range_halfword_at(&record->volume_ranges[4], offset - 0x38u);
	if (offset >= 0x3Au && offset < 0x3Cu)
		return volume_range_halfword_at(&record->volume_ranges[5], offset - 0x3Au);
	switch (offset)
	{
	case 0x0:
		return record->checksum;
	case 0x2:
		return record->eeprom_write_count;
	case 0x4:
		return record->flip_screen | record->advertise_sound << 8u;
	case 0x6:
		return record->pad_06[0] | record->pad_06[1] << 8u;
	case 0x8:
		return record->coins_per_credit | record->first_chute_multiplier << 8u;
	case 0xA:
		return record->second_chute_multiplier | record->bonus_adder << 8u;
	case 0xC:
		return record->coin_setting | record->free_play << 8u;
	case 0xE:
		return record->pad_0E[0] | record->pad_0E[1] << 8u;
	case 0x10:
		return record->pad_0E[2] | record->pad_0E[3] << 8u;
	case 0x12:
		return record->pad_0E[4] | record->pad_0E[5] << 8u;
	case 0x14:
		return record->pad_0E[6] | record->pad_0E[7] << 8u;
	case 0x16:
		return record->pad_0E[8] | record->pad_0E[9] << 8u;
	case 0x18:
		return record->stand_alone | record->link_master << 8u;
	case 0x1A:
		return record->cabinet_id | record->isdn_mode << 8u;
	case 0x1C:
		return record->steering_wheel_reaction | record->pad_1D[0] << 8u;
	case 0x1E:
		return record->pad_1D[1] | record->pad_1D[2] << 8u;
	case 0x20:
		return record->pad_1D[3] | record->pad_1D[4] << 8u;
	case 0x22:
		return record->pad_1D[5] | record->pad_1D[6] << 8u;
	case 0x24:
		return record->pad_1D[7] | record->pad_1D[8] << 8u;
	case 0x26:
		return record->pad_1D[9] | record->pad_1D[10] << 8u;
	case 0x28:
		return record->game_difficulty | record->pad_29[0] << 8u;
	case 0x2A:
		return (record->time_difficulty[0] & 0xFFu) | (record->time_difficulty[1] & 0xFFu) << 8u;
	case 0x2C:
		return (record->time_difficulty[2] & 0xFFu) | (record->time_difficulty[3] & 0xFFu) << 8u;
	case 0x2E:
		return (record->time_difficulty[4] & 0xFFu) | (record->time_difficulty[5] & 0xFFu) << 8u;
	}
	host_outside((const uint8_t *)record + offset);
}

/* the store of a halfword at 'offset' (even) of a struct settings, as the V70 holds it, into the fields there */
static void settings_set_halfword_at(struct settings *record, size_t offset, uint16_t value)
{
	if (offset >= 0x30u && offset < 0x32u)
	{
		volume_range_set_halfword_at(&record->volume_ranges[0], offset - 0x30u, value);
		return;
	}
	if (offset >= 0x32u && offset < 0x34u)
	{
		volume_range_set_halfword_at(&record->volume_ranges[1], offset - 0x32u, value);
		return;
	}
	if (offset >= 0x34u && offset < 0x36u)
	{
		volume_range_set_halfword_at(&record->volume_ranges[2], offset - 0x34u, value);
		return;
	}
	if (offset >= 0x36u && offset < 0x38u)
	{
		volume_range_set_halfword_at(&record->volume_ranges[3], offset - 0x36u, value);
		return;
	}
	if (offset >= 0x38u && offset < 0x3Au)
	{
		volume_range_set_halfword_at(&record->volume_ranges[4], offset - 0x38u, value);
		return;
	}
	if (offset >= 0x3Au && offset < 0x3Cu)
	{
		volume_range_set_halfword_at(&record->volume_ranges[5], offset - 0x3Au, value);
		return;
	}
	switch (offset)
	{
	case 0x0:
		record->checksum = value;
		return;
	case 0x2:
		record->eeprom_write_count = value;
		return;
	case 0x4:
		record->flip_screen = value & 0xFFu;
		record->advertise_sound = value >> 8u;
		return;
	case 0x6:
		record->pad_06[0] = value & 0xFFu;
		record->pad_06[1] = value >> 8u;
		return;
	case 0x8:
		record->coins_per_credit = value & 0xFFu;
		record->first_chute_multiplier = value >> 8u;
		return;
	case 0xA:
		record->second_chute_multiplier = value & 0xFFu;
		record->bonus_adder = value >> 8u;
		return;
	case 0xC:
		record->coin_setting = value & 0xFFu;
		record->free_play = value >> 8u;
		return;
	case 0xE:
		record->pad_0E[0] = value & 0xFFu;
		record->pad_0E[1] = value >> 8u;
		return;
	case 0x10:
		record->pad_0E[2] = value & 0xFFu;
		record->pad_0E[3] = value >> 8u;
		return;
	case 0x12:
		record->pad_0E[4] = value & 0xFFu;
		record->pad_0E[5] = value >> 8u;
		return;
	case 0x14:
		record->pad_0E[6] = value & 0xFFu;
		record->pad_0E[7] = value >> 8u;
		return;
	case 0x16:
		record->pad_0E[8] = value & 0xFFu;
		record->pad_0E[9] = value >> 8u;
		return;
	case 0x18:
		record->stand_alone = value & 0xFFu;
		record->link_master = value >> 8u;
		return;
	case 0x1A:
		record->cabinet_id = value & 0xFFu;
		record->isdn_mode = value >> 8u;
		return;
	case 0x1C:
		record->steering_wheel_reaction = value & 0xFFu;
		record->pad_1D[0] = value >> 8u;
		return;
	case 0x1E:
		record->pad_1D[1] = value & 0xFFu;
		record->pad_1D[2] = value >> 8u;
		return;
	case 0x20:
		record->pad_1D[3] = value & 0xFFu;
		record->pad_1D[4] = value >> 8u;
		return;
	case 0x22:
		record->pad_1D[5] = value & 0xFFu;
		record->pad_1D[6] = value >> 8u;
		return;
	case 0x24:
		record->pad_1D[7] = value & 0xFFu;
		record->pad_1D[8] = value >> 8u;
		return;
	case 0x26:
		record->pad_1D[9] = value & 0xFFu;
		record->pad_1D[10] = value >> 8u;
		return;
	case 0x28:
		record->game_difficulty = value & 0xFFu;
		record->pad_29[0] = value >> 8u;
		return;
	case 0x2A:
		record->time_difficulty[0] = value & 0xFFu;
		record->time_difficulty[1] = value >> 8u;
		return;
	case 0x2C:
		record->time_difficulty[2] = value & 0xFFu;
		record->time_difficulty[3] = value >> 8u;
		return;
	case 0x2E:
		record->time_difficulty[4] = value & 0xFFu;
		record->time_difficulty[5] = value >> 8u;
		return;
	}
	host_outside((const uint8_t *)record + offset);
}

/* the halfword at 'offset' (even) of a struct eeprom_contents as the V70 holds it, made of the fields there */
static uint16_t eeprom_contents_halfword_at(const struct eeprom_contents *record, size_t offset)
{
	if (offset >= 0x8u && offset < 0x44u)
		return settings_halfword_at(&record->settings, offset - 0x8u);
	if (offset >= 0x44u && offset < 0x80u)
		return settings_halfword_at(&record->backup_settings, offset - 0x44u);
	switch (offset)
	{
	case 0x0:
		return record->magic & 0xFFFFu;
	case 0x2:
		return record->magic >> 16u;
	case 0x4:
		return record->signature;
	case 0x6:
		return record->pad_06[0] | record->pad_06[1] << 8u;
	}
	host_outside((const uint8_t *)record + offset);
}

/* the store of a halfword at 'offset' (even) of a struct eeprom_contents, as the V70 holds it, into the fields there */
static void eeprom_contents_set_halfword_at(struct eeprom_contents *record, size_t offset, uint16_t value)
{
	if (offset >= 0x8u && offset < 0x44u)
	{
		settings_set_halfword_at(&record->settings, offset - 0x8u, value);
		return;
	}
	if (offset >= 0x44u && offset < 0x80u)
	{
		settings_set_halfword_at(&record->backup_settings, offset - 0x44u, value);
		return;
	}
	switch (offset)
	{
	case 0x0:
		record->magic = (record->magic & 0xFFFF0000u) | value;
		return;
	case 0x2:
		record->magic = (record->magic & 0xFFFFu) | value * 0x10000u;
		return;
	case 0x4:
		record->signature = value;
		return;
	case 0x6:
		record->pad_06[0] = value & 0xFFu;
		record->pad_06[1] = value >> 8u;
		return;
	}
	host_outside((const uint8_t *)record + offset);
}

/* the halfword 'number' of a struct eeprom_contents, from its start, as the V70 holds it (the program moves the
   structure by halfwords by their number: memory.V70_ORDER_INDEXES), made of the fields there: on a
   little-endian processor the host's own halfword there */
uint16_t eeprom_contents_halfword(const struct eeprom_contents *record, uint32_t number)
{
	if (number >= sizeof *record / 2u)
		host_outside(record + 1);
	return eeprom_contents_halfword_at(record, number * 2u);
}

/* the store of the halfword 'number' of a struct eeprom_contents, as the V70 holds it, into the fields there */
void eeprom_contents_set_halfword(struct eeprom_contents *record, uint32_t number, uint16_t value)
{
	if (number >= sizeof *record / 2u)
		host_outside(record + 1);
	eeprom_contents_set_halfword_at(record, number * 2u, value);
}

/* the byte at 'place' in a struct eeprom_contents as the V70 holds it */
uint8_t eeprom_contents_byte(const struct eeprom_contents *record, const void *place)
{
	const size_t offset = (size_t)((const uint8_t *)place - (const uint8_t *)record);

	if (offset >= sizeof *record)
		host_outside(place);
	return eeprom_contents_halfword_at(record, offset - offset % 2u) >> offset % 2u * 8u;
}

/* a struct race's first 0x70 bytes from the bytes the V70 keeps of them, one after the other (a value's
   lowest byte first): each field whatever the host's order (memory.STATE_RECORD_BYTES) */
void race_from_bytes(struct race *record, const uint8_t *bytes)
{
	record->machine = bytes[0x0];
	record->player = bytes[0x1];
	record->car_number = bytes[0x2];
	record->master_advertise_sound = bytes[0x3];
	record->master_steering_wheel_reaction = bytes[0x4];
	record->master_coins_per_credit = bytes[0x5];
	record->master_first_chute_multiplier = bytes[0x6];
	record->master_bonus_adder = bytes[0x7];
	record->master_coin_setting = bytes[0x8];
	record->master_free_play = bytes[0x9];
	record->master_game_difficulty = bytes[0xA];
	record->master_time_difficulty[0] = bytes[0xB];
	record->master_time_difficulty[1] = bytes[0xC];
	record->master_time_difficulty[2] = bytes[0xD];
	record->master_time_difficulty[3] = bytes[0xE];
	record->master_time_difficulty[4] = bytes[0xF];
	record->master_time_difficulty[5] = bytes[0x10];
	record->record_serial = bytes[0x11];
	record->record_model = bytes[0x12];
	record->record_name = bytes[0x13];
	record->record_name_rest = bytes[0x14] | bytes[0x15] << 8;
	record->finish_time = bytes[0x16] | bytes[0x17] << 8;
	record->record_course = bytes[0x18];
	record->entry_request = bytes[0x19];
	record->entry_frames = bytes[0x1A] | bytes[0x1B] << 8;
	record->entry_serial_seen = bytes[0x1C];
	record->entry_serial = bytes[0x1D];
	record->entrant = bytes[0x1E];
	record->racer_count = bytes[0x1F];
	record->race_order[0] = bytes[0x20];
	record->race_order[1] = bytes[0x21];
	record->race_order[2] = bytes[0x22];
	record->race_order[3] = bytes[0x23];
	record->race_order[4] = bytes[0x24];
	record->race_order[5] = bytes[0x25];
	record->race_order[6] = bytes[0x26];
	record->race_order[7] = bytes[0x27];
	record->game_over = bytes[0x28];
	record->players_this_side = bytes[0x29];
	record->players_other_side = bytes[0x2A];
	record->link_status = bytes[0x2B];
	record->link_inputs.buttons = bytes[0x2C];
	record->link_inputs.wheel = bytes[0x2D];
	record->link_inputs.gas = bytes[0x2E];
	record->link_inputs.brake = bytes[0x2F];
	record->state.world_x = (bytes[0x30] | bytes[0x31] << 8 | bytes[0x32] << 16) + bytes[0x33] * 0x1000000u;
	record->state.world_y = (bytes[0x34] | bytes[0x35] << 8 | bytes[0x36] << 16) + bytes[0x37] * 0x1000000u;
	record->state.world_z = (bytes[0x38] | bytes[0x39] << 8 | bytes[0x3A] << 16) + bytes[0x3B] * 0x1000000u;
	record->state.animation = bytes[0x3C] | bytes[0x3D] << 8;
	record->state.palette = bytes[0x3E] | bytes[0x3F] << 8;
	record->state.segment_fraction = bytes[0x40] | bytes[0x41] << 8;
	record->state.segment = bytes[0x42] | bytes[0x43] << 8;
	record->state.road_x = bytes[0x44] | bytes[0x45] << 8;
	record->state.window_segment = bytes[0x46] | bytes[0x47] << 8;
	record->state.car_choice_and_model = bytes[0x48] | bytes[0x49] << 8;
	record->state.frame = bytes[0x4A];
	record->state.view_slot = bytes[0x4B];
	record->state.speed = bytes[0x4C] | bytes[0x4D] << 8;
	record->state.sideways_speed = bytes[0x4E] | bytes[0x4F] << 8;
	record->state.wheel_effect_sides = bytes[0x50];
	record->state.wheel_effect_1 = bytes[0x51];
	record->state.wheel_effect_2 = bytes[0x52];
	record->state.hard_acceleration = bytes[0x53];
	record->state.segment_pitch = bytes[0x54] | bytes[0x55] << 8;
	record->state.bounce_height = bytes[0x56] | bytes[0x57] << 8;
	record->state.car_flags = bytes[0x58] | bytes[0x59] << 8;
	record->state.link_pad_5A = bytes[0x5A];
	record->state.link_pad_5B = bytes[0x5B];
	record->state.ready = bytes[0x5C];
	record->state.started = bytes[0x5D];
	record->state.finished = bytes[0x5E];
	record->state.published = bytes[0x5F];
	record->state.stage_count = bytes[0x60];
	record->state.pass_seen = bytes[0x61];
	record->state.stage = bytes[0x62];
	record->state.pass_count = bytes[0x63];
	record->state.pass_player = bytes[0x64];
	record->state.pass_checkpoint = bytes[0x65];
	record->state.pass_order = bytes[0x66];
	record->state.pass_branch = bytes[0x67];
	record->state.pass_time = bytes[0x68] | bytes[0x69] << 8;
	record->state.time_left = bytes[0x6A] | bytes[0x6B] << 8;
	record->state.race_time = (bytes[0x6C] | bytes[0x6D] << 8 | bytes[0x6E] << 16) + bytes[0x6F] * 0x1000000u;
}

/* a struct race_state's first 0x1E halfwords from the halfwords the V70 keeps of them (a value's
   lowest byte first): each field whatever the host's order (memory.STATE_HALFWORD_COPIES) */
void race_state_from_halfwords(struct race_state *record, const uint16_t *halfwords)
{
	record->world_x = halfwords[0x0] + halfwords[0x1] * 0x10000u;
	record->world_y = halfwords[0x2] + halfwords[0x3] * 0x10000u;
	record->world_z = halfwords[0x4] + halfwords[0x5] * 0x10000u;
	record->animation = halfwords[0x6];
	record->palette = halfwords[0x7];
	record->segment_fraction = halfwords[0x8];
	record->segment = halfwords[0x9];
	record->road_x = halfwords[0xA];
	record->window_segment = halfwords[0xB];
	record->car_choice_and_model = halfwords[0xC];
	record->frame = halfwords[0xD] & 0xFFu;
	record->view_slot = halfwords[0xD] >> 8;
	record->speed = halfwords[0xE];
	record->sideways_speed = halfwords[0xF];
	record->wheel_effect_sides = halfwords[0x10] & 0xFFu;
	record->wheel_effect_1 = halfwords[0x10] >> 8;
	record->wheel_effect_2 = halfwords[0x11] & 0xFFu;
	record->hard_acceleration = halfwords[0x11] >> 8;
	record->segment_pitch = halfwords[0x12];
	record->bounce_height = halfwords[0x13];
	record->car_flags = halfwords[0x14];
	record->link_pad_5A = halfwords[0x15] & 0xFFu;
	record->link_pad_5B = halfwords[0x15] >> 8;
	record->ready = halfwords[0x16] & 0xFFu;
	record->started = halfwords[0x16] >> 8;
	record->finished = halfwords[0x17] & 0xFFu;
	record->published = halfwords[0x17] >> 8;
	record->stage_count = halfwords[0x18] & 0xFFu;
	record->pass_seen = halfwords[0x18] >> 8;
	record->stage = halfwords[0x19] & 0xFFu;
	record->pass_count = halfwords[0x19] >> 8;
	record->pass_player = halfwords[0x1A] & 0xFFu;
	record->pass_checkpoint = halfwords[0x1A] >> 8;
	record->pass_order = halfwords[0x1B] & 0xFFu;
	record->pass_branch = halfwords[0x1B] >> 8;
	record->pass_time = halfwords[0x1C];
	record->time_left = halfwords[0x1D];
}

/* the halfwords the V70 keeps of a struct race_state's first 0x1E halfwords, from its fields,
   whatever the host's order (memory.STATE_HALFWORD_COPIES) */
void race_state_to_halfwords(const struct race_state *record, uint16_t *halfwords)
{
	halfwords[0x0] = record->world_x & 0xFFFFu;
	halfwords[0x1] = record->world_x >> 16;
	halfwords[0x2] = record->world_y & 0xFFFFu;
	halfwords[0x3] = record->world_y >> 16;
	halfwords[0x4] = record->world_z & 0xFFFFu;
	halfwords[0x5] = record->world_z >> 16;
	halfwords[0x6] = record->animation;
	halfwords[0x7] = record->palette;
	halfwords[0x8] = record->segment_fraction;
	halfwords[0x9] = record->segment;
	halfwords[0xA] = record->road_x;
	halfwords[0xB] = record->window_segment;
	halfwords[0xC] = record->car_choice_and_model;
	halfwords[0xD] = record->frame | record->view_slot << 8;
	halfwords[0xE] = record->speed;
	halfwords[0xF] = record->sideways_speed;
	halfwords[0x10] = record->wheel_effect_sides | record->wheel_effect_1 << 8;
	halfwords[0x11] = record->wheel_effect_2 | record->hard_acceleration << 8;
	halfwords[0x12] = record->segment_pitch;
	halfwords[0x13] = record->bounce_height;
	halfwords[0x14] = record->car_flags;
	halfwords[0x15] = record->link_pad_5A | record->link_pad_5B << 8;
	halfwords[0x16] = record->ready | record->started << 8;
	halfwords[0x17] = record->finished | record->published << 8;
	halfwords[0x18] = record->stage_count | record->pass_seen << 8;
	halfwords[0x19] = record->stage | record->pass_count << 8;
	halfwords[0x1A] = record->pass_player | record->pass_checkpoint << 8;
	halfwords[0x1B] = record->pass_order | record->pass_branch << 8;
	halfwords[0x1C] = record->pass_time;
	halfwords[0x1D] = record->time_left;
}


/* a link of turntable_scenery's item_places into the object's previous_place (memory.STATE_PAIR_LINKS): the address the
   original holds into the bytes, for none (0 in the pair) the start of the object's page, as the
   original's LINKED(page, 0) makes it; then the slot from the bytes (object_sync_field) */
void host_set_item_previous_place(struct object *object, const void *place)
{
	object->previous_place = place != NULL ? ram_link_address(place, 0u) : object_page(object);
	object_sync_field(object, &object->previous_place);
}

