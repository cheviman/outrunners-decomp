/**
 *    Name:        board.c
 *    Description: what the runtime's bus and asset loader still ask in the board's addresses: the code's V70 addresses, the registers' and devices' places, the layers' areas and the links of the program's data
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    18-12-2026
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

/* the link of a slot that holds links to two kinds (memory.ROM_ALIASES), by the kind of the moment:
   the pointer the address stands for; none where there is no such record or data, or only by another
   address, so that the projection leaves such bytes as they are */
static const void *rom_exact_link(unsigned kind, uint32_t address)
{
	const void *pointer = kind == ROM_RECORD_NONE ? rom_pointer_if_any(address) : rom_view(kind, address);

	return pointer != NULL && address_of(pointer) == address ? pointer : NULL;
}

/* the family of an object's handler (OBJECT_FAMILY_NONE for a number that is no function's) */
static unsigned object_family(const struct object *object)
{
	return object->handler < FUNCTION_COUNT ? function_families[object->handler] : OBJECT_FAMILY_NONE;
}

/* the links an object takes at the places of memory.ROM_OBJECT_LINKS, by its handler's family, from the
   addresses of the program's data its bytes hold there (object_link's, the loader's) */
static void object_link_slots(const struct object *object, union object_host *host)
{
	memset(host, 0, sizeof *host);
	switch (object_family(object))
	{
	case OBJECT_FAMILY_aurora:
		if (object->state == 0u)
			host->aurora.record = rom_exact_link(ROM_RECORD_aurora_record, object->aurora.animation_list);
		else
			host->aurora.animation_list = rom_exact_link(ROM_RECORD_NONE, object->aurora.animation_list);
		break;
	case OBJECT_FAMILY_automatic_panel:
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
	case OBJECT_FAMILY_car_name_letter:
		host->car_name_letter.palette_list = rom_place(object->car_name_letter.palette_list, 0u);
		break;
	case OBJECT_FAMILY_car_radio:
		host->car_radio.title = ram_link(object->car_radio.title);
		break;
	case OBJECT_FAMILY_car_select_entries:
		host->car_select_entries.race_order = ram_link(object->car_select_entries.race_order);
		break;
	case OBJECT_FAMILY_checkpoint_board:
		host->checkpoint_board.checkpoint_count = ram_link(object->checkpoint_board.checkpoint_count);
		break;
	case OBJECT_FAMILY_choice_flag:
		host->choice_flag.top_flag = ram_link(object->choice_flag.top_flag);
		break;
	case OBJECT_FAMILY_demo_captions:
		host->demo_captions.timeline = rom_view_link(ROM_RECORD_demo_caption_cue, object->demo_captions.timeline, 0u);
		break;
	case OBJECT_FAMILY_flagman:
		host->flagman.record = rom_place(object->flagman.record, 0u);
		break;
	case OBJECT_FAMILY_flashing_scenery:
		if (object->state == 0u)
			host->flashing_scenery.record = rom_exact_link(ROM_RECORD_flashing_scenery_record, object->flashing_scenery.palette_cycle);
		else
			host->flashing_scenery.palette_cycle = rom_exact_link(ROM_RECORD_NONE, object->flashing_scenery.palette_cycle);
		break;
	case OBJECT_FAMILY_goal_actor:
		host->goal_actor.script = rom_place(object->goal_actor.script, 0u);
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
		host->manual_panel.palette_list = rom_place(object->manual_panel.palette_list, 0u);
		break;
	case OBJECT_FAMILY_moving_scenery:
		host->moving_scenery.record = rom_place(object->moving_scenery.record, 0u);
		break;
	case OBJECT_FAMILY_palette_cycle:
		host->palette_cycle.data = rom_view_link(ROM_RECORD_palette_cycle_record, object->palette_cycle.data, 0u);
		break;
	case OBJECT_FAMILY_palette_fade:
		host->palette_fade.from = rom_place(object->palette_fade.from, 0u);
		break;
	case OBJECT_FAMILY_pulled_vehicle:
		host->pulled_vehicle.record = rom_view_link(ROM_RECORD_traffic_record, object->pulled_vehicle.record, 0u);
		break;
	case OBJECT_FAMILY_race_background:
		host->race_background.scroll_x_address = ram_link(object->race_background.scroll_x_address);
		break;
	case OBJECT_FAMILY_race_car:
		host->race_car.record = ram_link(object->race_car.record);
		break;
	case OBJECT_FAMILY_race_opening:
		host->race_opening.sound_list = rom_place(object->race_opening.sound_list, 1u);
		break;
	case OBJECT_FAMILY_ranking_background:
		host->ranking_background.tile_bank_address = ram_link(object->ranking_background.tile_bank_address);
		break;
	case OBJECT_FAMILY_road_crosser:
		host->road_crosser.record = rom_place(object->road_crosser.record, 0u);
		break;
	case OBJECT_FAMILY_road_object_stream:
		host->road_object_stream.stream = rom_view_link(ROM_RECORD_road_object_stream_entry, object->road_object_stream.stream, 0u);
		break;
	case OBJECT_FAMILY_road_row:
		host->road_row.record = rom_place(object->road_row.record, 0u);
		break;
	case OBJECT_FAMILY_route_map:
		host->route_map.pages_address = ram_link(object->route_map.pages_address);
		break;
	case OBJECT_FAMILY_santa_sleigh:
		host->santa_sleigh.record = rom_place(object->santa_sleigh.record, 0u);
		break;
	case OBJECT_FAMILY_song_title:
		if (object->state == 0u)
			host->song_title.record = rom_exact_link(ROM_RECORD_song_title_record, object->song_title.text);
		else
			host->song_title.text = rom_exact_link(ROM_RECORD_NONE, object->song_title.text);
		break;
	case OBJECT_FAMILY_sounding_scenery:
		host->sounding_scenery.record = rom_place(object->sounding_scenery.record, 0u);
		break;
	case OBJECT_FAMILY_staff_credits_code:
		host->staff_credits_code.code_place = rom_place(object->staff_credits_code.code_place, 0u);
		break;
	case OBJECT_FAMILY_stage_end_sounds:
		host->stage_end_sounds.sound_list = rom_place(object->stage_end_sounds.sound_list, 1u);
		break;
	case OBJECT_FAMILY_start_balloon:
		host->start_balloon.record = rom_place(object->start_balloon.record, 0u);
		break;
	case OBJECT_FAMILY_start_flagman:
		host->start_flagman.record = rom_place(object->start_flagman.record, 0u);
		break;
	case OBJECT_FAMILY_start_gate:
		host->start_gate.record = rom_place(object->start_gate.record, 0u);
		break;
	case OBJECT_FAMILY_step_palette:
		host->step_palette.palette_list = rom_place(object->step_palette.palette_list, 0u);
		break;
	case OBJECT_FAMILY_sunset_fade:
		host->sunset_fade.data = rom_view_link(ROM_RECORD_sunset_fade_record, object->sunset_fade.data, 0u);
		break;
	case OBJECT_FAMILY_swooping_helicopter:
		host->swooping_helicopter.record = rom_place(object->swooping_helicopter.record, 0u);
		break;
	case OBJECT_FAMILY_title_logo:
		host->title_logo.palette_list = rom_place(object->title_logo.palette_list, 0u);
		break;
	case OBJECT_FAMILY_title_logo_copy:
		host->title_logo_copy.palette_list = rom_place(object->title_logo_copy.palette_list, 0u);
		break;
	case OBJECT_FAMILY_title_screen:
		host->title_screen.wave_times = rom_place(object->title_screen.wave_times, 0u);
		break;
	case OBJECT_FAMILY_traffic:
		if (object->handler == FUNCTION_traffic_car_start_convoy || object->handler == FUNCTION_traffic_figure_start_team)
			host->traffic.line = rom_exact_link(ROM_RECORD_traffic_line_record, object->traffic.record);
		else
			host->traffic.record = rom_exact_link(ROM_RECORD_traffic_record, object->traffic.record);
		break;
	case OBJECT_FAMILY_traffic_follower:
		host->traffic_follower.record = rom_view_link(ROM_RECORD_traffic_record, object->traffic_follower.record, 0u);
		break;
	case OBJECT_FAMILY_traffic_spawner:
		host->traffic_spawner.list = rom_view_link(ROM_RECORD_traffic_spawn_entry, object->traffic_spawner.list, 0u);
		break;
	case OBJECT_FAMILY_turntable_scenery:
		host->turntable_scenery.item_list = rom_place(object->turntable_scenery.item_list, 0u);
		break;
	case OBJECT_FAMILY_welcome_letter:
		host->welcome_letter.palette_list = rom_place(object->welcome_letter.palette_list, 0u);
		break;
	default:
		break;
	}
}

/* the link 'address' a record of the program's data gives an object to start with at 'place', as the
   objects of the function's family keep it there (memory.ROM_OBJECT_LINKS, what the loader asks for when
   it makes the record): a native record, or the data in place, as object_link_slots makes it of the bytes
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
		object_link_slots(&object, &host);
		return host.parameter;
	case offsetof(struct object, list_data):
		object.list_data = address;
		object_link_slots(&object, &host);
		return host.list_data;
	default:
		return NULL;
	}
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
