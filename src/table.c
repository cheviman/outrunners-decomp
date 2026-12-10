/**
 *    Name:        table.c
 *    Description: the registers the whole program shares, the code calls through memory slots reach (by address), and the reset entry
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    10-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the game's V70 program decompiled into C by
 *    tools/decompile.py, with the names of symbols.txt.
 */
#include "game.h"

uint32_t r12, r14, stack_pointer = 0x21F400u;
union current_views current;
struct car *player_car;
struct screen *screen;

/* the same, for the runtime to keep a copy for each of the game's tasks (1: a pointer into the game's
   state, where the original holds its address) */
const game_register game_context[] = { { &r12, 0 }, { &r14, 0 }, { &current_object, 1 }, { &player_car, 1 }, { &screen, 1 }, { &stack_pointer, 0 } };
const uint8_t game_context_registers[] = { 12, 14, 20, 23, 25, 32 };
const size_t game_context_count = 6;

/* How call_code() runs second_task from a slot that holds its address: with 0 for what it takes, and
   what it hands back dropped. */
void call_second_task(void)
{
	second_task(0u);
}

/* How call_code() runs draw_object from a slot that holds its address: with 0 for what it takes, and
   what it hands back dropped. */
void call_draw_object(void)
{
	draw_object(0);
}

/* How call_code() runs test_mode_memory_test_run from a slot that holds its address: with 0 for what it
   takes, and what it hands back dropped. */
void call_test_mode_memory_test_run(void)
{
	test_mode_memory_test_run(0);
}

/* How call_code() runs test_mode_volume_adjustment_select from a slot that holds its address: with 0 for
   what it takes, and what it hands back dropped. */
void call_test_mode_volume_adjustment_select(void)
{
	test_mode_volume_adjustment_select(0);
}

/* How call_code() runs test_mode_input_test_run from a slot that holds its address: with 0 for what it
   takes, and what it hands back dropped. */
void call_test_mode_input_test_run(void)
{
	test_mode_input_test_run(0);
}

/* How call_code() runs test_mode_crt_test_bars_run from a slot that holds its address: with 0 for what
   it takes, and what it hands back dropped. */
void call_test_mode_crt_test_bars_run(void)
{
	test_mode_crt_test_bars_run(0);
}

/* How call_code() runs test_mode_crt_test_grid_run from a slot that holds its address: with 0 for what
   it takes, and what it hands back dropped. */
void call_test_mode_crt_test_grid_run(void)
{
	test_mode_crt_test_grid_run(0);
}

/* How call_code() runs test_mode_coin_assignments_run from a slot that holds its address: with 0 for
   what it takes, and what it hands back dropped. */
void call_test_mode_coin_assignments_run(void)
{
	test_mode_coin_assignments_run(0);
}

/* How call_code() runs test_mode_bookkeeping_wait from a slot that holds its address: with 0 for what it
   takes, and what it hands back dropped. */
void call_test_mode_bookkeeping_wait(void)
{
	test_mode_bookkeeping_wait(0);
}

/* How call_code() runs test_mode_bookkeeping_second_page_wait from a slot that holds its address: with 0
   for what it takes, and what it hands back dropped. */
void call_test_mode_bookkeeping_second_page_wait(void)
{
	test_mode_bookkeeping_second_page_wait(0);
}

/* The start of the task the frame second_task_start_frame describes (the original copies the frame into the
   task's stack, for the VBLANK's task swap to return into): the registers the whole program shares as
   the frame has them (R12, R14, R20, R23, R25), then second_task (task_start: the runtime runs it with
   the interrupts on, the frame's PSW) */
void second_task_start(void)
{
	r12 = 0u;
	r14 = 0u;
	current_object = NULL;
	player_car = &game->screen_1.car;
	screen = &game->screen_1;
	call_second_task();
}
/* the C function for each number: a slot's handler, which the runtime's call_function runs (0,
   NO_FUNCTION, is none: call_function refuses it, as a number past the table) */
void (*const game_functions[])(void) =
{
	NULL,
	call_second_task,
	isdn_status_update,
	bar_picture_bar_start,
	bar_picture_bar_fly,
	bar_picture_bar_draw,
	car_presentation_update,
	staff_credits_code_start,
	staff_credits_code_watch,
	staff_credits_code_show,
	staff_credits_code_done,
	car_name_start,
	car_name_letter_update,
	name_entry_update,
	name_entry_letter_update,
	name_entry_lcd_update,
	name_entry_car_update,
	name_entry_drivers_update,
	name_entry_course_name_update,
	ranking_update,
	ranking_background_update,
	ranking_title_left_update,
	ranking_title_right_update,
	ranking_course_banner_update,
	ranking_record_start,
	ranking_record_character_update,
	ranking_record_car_update,
	passing_traffic_start,
	passing_traffic_update,
	passing_car_update,
	route_map_update,
	route_map_car_update,
	route_map_sign_update,
	route_map_landmark_update,
	stage_result_line_draw,
	route_map_leg_show,
	route_map_leg_car_show,
	route_map_checkpoint_show,
	route_map_direction_sign_show,
	route_map_wait_banner_show,
	game_over_banner_show,
	car_select_start,
	car_select_run,
	car_attendant_run,
	turntable_car_show,
	turntable_scenery_show,
	welcome_letter_start,
	welcome_letter_show,
	select_car_heading_show,
	select_instruction_show,
	transmission_choice_run,
	automatic_panel_show,
	manual_panel_show,
	transmission_label_start_automatic,
	transmission_label_start_manual,
	transmission_label_follow,
	driver_couple_start,
	car_caption_show,
	car_gears_caption_show,
	waiting_banner_show,
	car_select_entries_run,
	choice_flag_start,
	choice_flag_follow,
	stacked_choice_flag_start,
	stacked_choice_flag_follow,
	choice_flag_number_start,
	choice_flag_number_follow,
	entry_countdown_start,
	entry_countdown_count,
	entry_countdown_done,
	entry_banner_start,
	entry_banner_blink,
	entry_car_ring_start,
	entry_car_ring_draw,
	entry_traffic_run,
	entry_traffic_car_drive,
	player_car_update,
	rival_warning_update,
	rival_alarm_update,
	race_cars_start,
	race_car_draw,
	distance_offset_from_x,
	distance_offset_from_z,
	rev_meter_update,
	speedometer_update,
	speed_unit_update,
	gear_indicator_update,
	shift_up_hint_update,
	place_count_update,
	place_number_update,
	lap_timer_update,
	stage_indicator_start,
	stage_indicator_draw,
	start_message_update,
	time_left_display_update,
	extend_time_message_start,
	extend_time_message_blink,
	stage_entry_update,
	goal_update,
	race_result_start,
	race_result_hold,
	race_result_verdict_start,
	race_result_verdict_blink,
	branch_arrow_update,
	checkpoint_board_update,
	call_draw_object,
	road_object_stream_read,
	crest_clip_update,
	scenery_update,
	flashing_scenery_update,
	scenery_pair_update,
	overhead_scenery_update,
	aurora_update,
	fork_sign_update,
	animated_scenery_update,
	animated_scenery_pair_update,
	road_crosser_update,
	kangaroo_update,
	moving_scenery_update,
	swooping_helicopter_update,
	start_gate_update,
	start_flagman_update,
	flagman_update,
	start_balloon_update,
	ambient_sound_update,
	one_shot_sound_update,
	west_east_panel_update,
	santa_sleigh_update,
	goal_parade_rightward_update,
	sounding_scenery_update,
	goal_parade_leftward_update,
	goal_parade_dragon_update,
	traffic_spawner_update,
	traffic_car_start_convoy,
	traffic_car_update,
	traffic_follower_update,
	pulled_vehicle_update,
	traffic_stopping_car_update,
	traffic_figure_start_team,
	traffic_figure_update,
	traffic_hit_sound_wait,
	fork_branch_start_right,
	fork_branch_start_left,
	fork_branch_draw,
	race_car_occupant_update,
	rider_gesture_update,
	race_opening_update,
	stage_end_sounds_update,
	fork_camera_update,
	race_car_start_ending,
	goal_actor_car_start,
	goal_actor_driver_start,
	goal_actor_passenger_start,
	goal_actor_start,
	goal_actor_run,
	road_surface_update,
	road_tiles_change_update,
	race_background_update,
	race_background_lower_animation_wait,
	race_background_lower_animation_cycle,
	race_background_upper_animation_wait,
	race_background_upper_animation_cycle,
	palette_cycle_update,
	sunset_fade_start,
	sunset_fade_wait,
	backdrop_far_update,
	backdrop_near_start,
	backdrop_near_update,
	backdrop_landmark_start,
	backdrop_landmark_update,
	backdrop_flashing_update,
	backdrop_translucent_start,
	backdrop_translucent_update,
	race_background_fade_watch_update,
	palette_fade_prepare,
	palette_fade_step,
	lcd_race_info_start,
	lcd_race_info_update,
	lcd_race_info_finish,
	lcd_race_info_paused,
	car_radio_start,
	car_radio_wait_start,
	car_radio_read_buttons,
	car_radio_update,
	car_radio_dj_leader,
	car_radio_dj_own_car,
	car_radio_dj_remark_2a,
	car_radio_dj_remark_2b,
	car_radio_dj_remark_2d,
	car_radio_dj_remark_2f,
	car_radio_dj_remark_2c,
	song_title_show,
	title_screen_update,
	title_car_drive,
	title_car_driver_update,
	title_car_passenger_update,
	title_palm_tree_update,
	title_logo_update,
	title_logo_copy_update,
	title_logo_car_update,
	title_logo_stripe_update,
	title_board_palms_update,
	title_seagull_fly,
	title_picture_draw,
	coin_prompt_update,
	coin_prompt_car_drive,
	coin_prompt_message_update,
	ignition_key_prompt_update,
	credit_display_update,
	demo_captions_run,
	demo_captions_head_to_head,
	demo_captions_checkpoint,
	demo_captions_music_select,
	demo_caption_update,
	test_mode_menu,
	test_mode_menu_run,
	test_mode_menu_toggle_continue,
	test_mode_memory_test,
	call_test_mode_memory_test_run,
	test_mode_volume_adjustment,
	call_test_mode_volume_adjustment_select,
	test_mode_volume_adjustment_adjust,
	test_mode_input_test,
	call_test_mode_input_test_run,
	test_mode_input_test_release,
	test_mode_output_test,
	test_mode_output_test_run,
	test_mode_sound_test,
	test_mode_sound_test_run,
	test_mode_crt_test,
	call_test_mode_crt_test_bars_run,
	test_mode_crt_test_grid,
	call_test_mode_crt_test_grid_run,
	test_mode_game_assignments,
	test_mode_game_assignments_run,
	test_mode_coin_assignments,
	test_mode_coin_assignments_show,
	call_test_mode_coin_assignments_run,
	test_mode_coin_assignments_manual_run,
	test_mode_network_assignments_start,
	test_mode_network_assignments_run,
	test_mode_bookkeeping_start,
	call_test_mode_bookkeeping_wait,
	test_mode_bookkeeping_second_page_start,
	call_test_mode_bookkeeping_second_page_wait,
	test_mode_backup_data_clear_start,
	test_mode_backup_data_clear_run,
	test_mode_backup_data_clear_wait,
	test_mode_exit,
	test_mode_exit_caution_wait,
	int_vector_40,
	int_vector_41,
	int_vector_42,
	int_vector_43,
	int_vector_44,
	int_default,
	int_vector_02,
};

const size_t game_function_count = FUNCTION_COUNT;

/* the program's tables of code, as the numbers of the functions they hold (enum game_function) */
const uint32_t race_car_driver_handlers[8] =
{
	FUNCTION_race_car_occupant_update,
	FUNCTION_race_car_occupant_update,
	FUNCTION_race_car_occupant_update,
	FUNCTION_race_car_occupant_update,
	FUNCTION_race_car_occupant_update,
	FUNCTION_race_car_occupant_update,
	FUNCTION_race_car_occupant_update,
	FUNCTION_race_car_occupant_update,
};

const uint32_t race_car_passenger_handlers[8] =
{
	FUNCTION_race_car_occupant_update,
	FUNCTION_race_car_occupant_update,
	FUNCTION_race_car_occupant_update,
	FUNCTION_race_car_occupant_update,
	FUNCTION_race_car_occupant_update,
	FUNCTION_race_car_occupant_update,
	FUNCTION_race_car_occupant_update,
	FUNCTION_race_car_occupant_update,
};

const uint32_t race_car_ending_handlers[8] =
{
	FUNCTION_race_car_start_ending,
	FUNCTION_race_car_start_ending,
	FUNCTION_race_car_start_ending,
	FUNCTION_race_car_start_ending,
	FUNCTION_race_car_start_ending,
	FUNCTION_race_car_start_ending,
	FUNCTION_race_car_start_ending,
	FUNCTION_race_car_start_ending,
};

const uint32_t test_mode_page_jumps[13] =
{
	FUNCTION_test_mode_menu_toggle_continue,
	FUNCTION_test_mode_memory_test,
	FUNCTION_test_mode_volume_adjustment,
	FUNCTION_test_mode_input_test,
	FUNCTION_test_mode_output_test,
	FUNCTION_test_mode_sound_test,
	FUNCTION_test_mode_crt_test,
	FUNCTION_test_mode_game_assignments,
	FUNCTION_test_mode_coin_assignments,
	FUNCTION_test_mode_network_assignments_start,
	FUNCTION_test_mode_bookkeeping_start,
	FUNCTION_test_mode_backup_data_clear_start,
	FUNCTION_test_mode_exit,
};

const uint32_t vector_table[320] =
{
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_vector_02, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_vector_40, FUNCTION_int_vector_41, FUNCTION_int_vector_42, FUNCTION_int_vector_43,
	FUNCTION_int_vector_44, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
	FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default, FUNCTION_int_default,
};

/* the program's lists of code: a count, then the numbers of the functions (enum game_function) */
const uint32_t isdn_connection_objects[2] =
{
	1u,
	FUNCTION_isdn_status_update,
};

const uint32_t car_presentation_objects[4] =
{
	3u,
	FUNCTION_credit_display_update,
	FUNCTION_coin_prompt_update,
	FUNCTION_car_presentation_update,
};

const uint32_t ranking_objects[3] =
{
	2u,
	FUNCTION_credit_display_update,
	FUNCTION_coin_prompt_update,
};

const uint32_t name_entry_objects[5] =
{
	4u,
	FUNCTION_passing_traffic_start,
	FUNCTION_name_entry_car_update,
	FUNCTION_name_entry_drivers_update,
	FUNCTION_name_entry_course_name_update,
};

const uint32_t player_car_objects[2] =
{
	1u,
	FUNCTION_player_car_update,
};

const uint32_t race_objects[20] =
{
	19u,
	FUNCTION_road_surface_update,
	FUNCTION_race_background_update,
	FUNCTION_race_cars_start,
	FUNCTION_crest_clip_update,
	FUNCTION_road_object_stream_read,
	FUNCTION_traffic_spawner_update,
	FUNCTION_speedometer_update,
	FUNCTION_gear_indicator_update,
	FUNCTION_rev_meter_update,
	FUNCTION_speed_unit_update,
	FUNCTION_lcd_race_info_start,
	FUNCTION_car_radio_start,
	FUNCTION_start_message_update,
	FUNCTION_time_left_display_update,
	FUNCTION_race_opening_update,
	FUNCTION_checkpoint_board_update,
	FUNCTION_place_count_update,
	FUNCTION_lap_timer_update,
	FUNCTION_stage_indicator_start,
};

const uint32_t demo_race_objects[10] =
{
	9u,
	FUNCTION_road_surface_update,
	FUNCTION_race_background_update,
	FUNCTION_race_cars_start,
	FUNCTION_crest_clip_update,
	FUNCTION_road_object_stream_read,
	FUNCTION_traffic_spawner_update,
	FUNCTION_credit_display_update,
	FUNCTION_coin_prompt_update,
	FUNCTION_demo_captions_run,
};

const uint32_t route_map_objects[2] =
{
	1u,
	FUNCTION_route_map_update,
};

const uint32_t entry_invitation_objects[4] =
{
	3u,
	FUNCTION_entry_countdown_start,
	FUNCTION_credit_display_update,
	FUNCTION_coin_prompt_update,
};

const void *boot_e00000_bytes_data;
const void *boot_e80000_bytes_data;
const void *boot_interrupt_control_bytes_data;
const void *signature_text_data;
const void *default_settings_data;
const void *seat_credits_addresses_data;
const void *game_mode_jumps_data;
const void *analog_calibration_addresses_data;
const void *analog_input_counts_data;
const void *second_task_start_frame_data;
const void *first_attract_car_lists_data;
const void *isdn_connection_step_jumps_data;
const void *isdn_status_state_jumps_data;
const void *isdn_connecting_texts_data;
const void *isdn_failed_text_data;
const void *isdn_success_text_data;
const void *isdn_this_side_text_data;
const void *isdn_other_side_text_data;
const void *isdn_total_text_data;
const void *title_step_jumps_data;
const void *bar_picture_bars_data;
const void *car_presentation_step_jumps_data;
const void *demo_race_step_jumps_data;
const void *attract_lamp_steps_data;
const void *car_presentation_state_jumps_data;
const void *unused_attract_car_name_sounds_data;
const void *unused_attract_car_animations_2_data;
const void *unused_attract_car_palettes_2_data;
const void *unused_attract_car_animations_1_data;
const void *unused_attract_car_palettes_1_data;
const void *unused_attract_car_caption_palettes_data;
const void *car_name_letter_state_jumps_data;
const void *attract_car_picture_animations_data;
const void *attract_car_scene_palettes_data;
const void *car_presentation_backgrounds_data;
const void *car_presentation_palette_cycle_data;
const void *staff_credits_code_sequence_data;
const void *staff_credits_texts_data;
const void *attract_car_names_data;
const void *car_name_letter_palette_steps_data;
const void *ranking_step_jumps_data;
const void *name_entry_state_jumps_data;
const void *name_entry_gas_step_jumps_data;
const void *name_entry_place_jumps_data;
const void *name_entry_letter_state_jumps_data;
const void *name_entry_lcd_state_jumps_data;
const void *name_entry_car_state_jumps_data;
const void *name_entry_drivers_state_jumps_data;
const void *name_entry_course_name_state_jumps_data;
const void *ranking_state_jumps_data;
const void *ranking_background_state_jumps_data;
const void *ranking_title_left_state_jumps_data;
const void *ranking_title_right_state_jumps_data;
const void *ranking_course_banner_state_jumps_data;
const void *ranking_record_character_state_jumps_data;
const void *ranking_record_car_state_jumps_data;
const void *passing_traffic_state_jumps_data;
const void *passing_car_state_jumps_data;
const void *ranking_background_tile_banks_data;
const void *ranking_background_register_sets_data;
const void *ranking_mixer_addresses_data;
const void *ranking_background_page_numbers_data;
const void *ranking_background_scroll_xs_data;
const void *default_course_records_data;
const void *name_entry_letters_data;
const void *course_backgrounds_data;
const void *ranking_record_character_xs_data;
const void *ranking_record_character_ys_data;
const void *name_entry_turn_rates_data;
const void *name_entry_rejected_names_data;
const void *name_entry_place_sounds_data;
const void *certificate_car_animations_data;
const void *car_model_palettes_data;
const void *certificate_driver_animations_data;
const void *certificate_driver_palettes_data;
const void *car_model_turn_animations_data;
const void *ranking_record_character_palettes_data;
const void *ranking_course_banner_animations_data;
const void *ranking_course_banner_palettes_data;
const void *certificate_course_animations_data;
const void *certificate_course_palettes_data;
const void *name_entry_backgrounds_data;
const void *game_step_jumps_data;
const void *game_start_c00074_bytes_data;
const void *game_end_c00074_bytes_data;
const void *game_end_c00074_next_bytes_data;
const void *attract_demo_races_data;
const void *meaning_of_the_light_title_data;
const void *route_map_state_jumps_data;
const void *route_map_car_state_jumps_data;
const void *route_map_sign_state_jumps_data;
const void *route_map_sign_animations_data;
const void *route_map_sign_palettes_data;
const void *route_map_goal_xs_data;
const void *route_map_landmark_state_jumps_data;
const void *route_map_leg_state_jumps_data;
const void *route_map_leg_jumps_data;
const void *route_map_leg_car_state_jumps_data;
const void *route_map_leg_car_leg_jumps_data;
const void *route_map_checkpoint_state_jumps_data;
const void *route_map_finish_x_offsets_data;
const void *route_map_finish_y_offsets_data;
const void *route_map_direction_sign_state_jumps_data;
const void *route_map_wait_banner_state_jumps_data;
const void *game_over_banner_state_jumps_data;
const void *route_map_register_sets_data;
const void *route_map_backgrounds_data;
const void *route_map_close_up_pages_data;
const void *route_map_routes_pages_data;
const void *route_map_world_pages_data;
const void *route_map_start_scroll_xs_data;
const void *route_map_whole_scroll_xs_data;
const void *route_map_sea_colour_addresses_data;
const void *route_map_car_animations_data;
const void *route_map_car_palettes_data;
const void *route_map_stage_xs_data;
const void *route_map_stage_ys_data;
const void *route_map_direction_x_shifts_data;
const void *route_map_first_fork_leg_animations_data;
const void *route_map_fork_leg_animations_data;
const void *route_map_start_leg_car_places_data;
const void *route_map_first_fork_leg_car_places_data;
const void *route_map_fork_leg_car_places_data;
const void *stage_result_labels_data;
const void *stage_result_places_data;
const void *stage_result_retire_data;
const void *route_map_landmarks_data;
const void *thank_you_lcd_text_data;
const void *car_select_state_jumps_data;
const void *car_select_choice_turn_jumps_data;
const void *car_select_rowscroll_copies_jumps_data;
const void *car_attendant_state_jumps_data;
const void *turntable_car_state_jumps_data;
const void *turntable_scenery_state_jumps_data;
const void *welcome_letter_state_jumps_data;
const void *select_car_heading_state_jumps_data;
const void *select_instruction_state_jumps_data;
const void *transmission_choice_state_jumps_data;
const void *automatic_panel_state_jumps_data;
const void *manual_panel_state_jumps_data;
const void *car_caption_state_jumps_data;
const void *car_gears_caption_state_jumps_data;
const void *waiting_banner_state_jumps_data;
const void *car_select_entries_state_jumps_data;
const void *car_select_gas_down_jumps_data;
const void *entry_countdown_lcd_texts_data;
const void *entry_traffic_state_jumps_data;
const void *entry_traffic_car_state_jumps_data;
const void *car_pass_sounds_data;
const void *traffic_path_data;
const void *car_select_tilemap_setups_data;
const void *entry_countdown_backgrounds_data;
const void *car_select_default_cars_data;
const void *turntable_car_looks_data;
const void *turntable_car_frames_data;
const void *turntable_scenery_groups_data;
const void *turntable_scenery_items_data;
const void *car_select_turn_delays_data;
const void *car_select_wheel_transmissions_data;
const void *welcome_letter_places_data;
const void *welcome_letter_palette_steps_data;
const void *car_caption_palettes_data;
const void *car_select_car_sounds_data;
const void *select_instruction_pieces_data;
const void *transmission_panel_palette_steps_data;
const void *automatic_panel_palette_lists_data;
const void *manual_panel_palette_lists_data;
const void *driver_couple_looks_data;
const void *car_gears_caption_frames_data;
const void *choice_flag_palettes_data;
const void *choice_flag_number_animations_data;
const void *car_select_entries_flag_blink_data;
const void *entry_lcd_text_data;
const void *mega_driver_title_data;
const void *unused_numbers_006EC8_data;
const void *player_car_state_jumps_data;
const void *player_car_time_up_step_jumps_data;
const void *player_car_goal_step_jumps_data;
const void *player_car_rival_step_jumps_data;
const void *rival_warning_state_jumps_data;
const void *rival_alarm_state_jumps_data;
const void *rival_warning_text_data;
const void *player_car_hit_kind_jumps_data;
const void *crash_place_offsets_data;
const void *car_weights_data;
const void *car_crash_physics_data;
const void *grid_road_place_lists_data;
const void *grid_segment_lists_data;
const void *player_car_steer_animations_data;
const void *steer_frames_by_steering_data;
const void *player_car_wheelspin_animations_data;
const void *player_car_skid_animations_wheel_high_data;
const void *player_car_skid_animations_wheel_low_data;
const void *player_car_palettes_data;
const void *player_car_arrival_animations_data;
const void *player_car_time_up_brakes_data;
const void *goal_stops_data;
const void *race_car_first_body_pieces_data;
const void *race_car_first_body_animations_data;
const void *race_car_driver_animations_data;
const void *race_car_passenger_animations_data;
const void *race_car_driver_gesture_masks_data;
const void *race_car_passenger_gesture_masks_data;
const void *race_car_driver_palettes_data;
const void *race_car_passenger_palettes_data;
const void *race_car_driver_frame_counts_data;
const void *race_car_passenger_frame_counts_data;
const void *race_car_body_wheel_kinds_data;
const void *unused_car_animations_data;
const void *race_car_spray_palettes_data;
const void *race_car_spray_2_animations_data;
const void *race_car_spray_1_animations_data;
const void *race_car_spray_frame_counts_data;
const void *race_car_tag_palettes_data;
const void *race_car_tag_animations_data;
const void *race_car_blink_starts_data;
const void *race_car_tag_blink_data;
const void *unused_numbers_009FE4_data;
const void *player_car_heading_quadrant_jumps_data;
const void *player_car_view_yaw_quadrant_jumps_data;
const void *car_skid_noises_data;
const void *gas_pedal_curve_data;
const void *brake_pedal_curve_data;
const void *car_handlings_data;
const void *car_gear_lists_data;
const void *car_torque_curves_data;
const void *car_model_off_road_noises_data;
const void *car_model_off_road_shakes_data;
const void *wheel_effect_1_jumps_data;
const void *wheel_effect_2_jumps_data;
const void *stage_roadside_surface_lists_data;
const void *rev_meter_state_jumps_data;
const void *speedometer_state_jumps_data;
const void *speed_unit_state_jumps_data;
const void *gear_indicator_state_jumps_data;
const void *shift_up_hint_state_jumps_data;
const void *place_count_state_jumps_data;
const void *place_number_state_jumps_data;
const void *lap_timer_state_jumps_data;
const void *start_message_state_jumps_data;
const void *time_left_display_state_jumps_data;
const void *stage_entry_state_jumps_data;
const void *goal_state_jumps_data;
const void *branch_arrow_state_jumps_data;
const void *check_point_lcd_text_branch_0_data;
const void *check_point_lcd_text_branch_1_data;
const void *checkpoint_board_state_jumps_data;
const void *checkpoint_board_row_state_jumps_data;
const void *checkpoint_board_car_places_data;
const void *checkpoint_board_number_places_data;
const void *checkpoint_board_behind_places_data;
const void *checkpoint_board_car_sprites_data;
const void *checkpoint_board_number_animations_data;
const void *checkpoint_board_time_places_data;
const void *gear_indicator_animations_data;
const void *stage_level_texts_data;
const void *total_time_text_data;
const void *branch_arrow_palette_steps_data;
const void *dream_flying_song_title_data;
const void *lap_timer_checkpoint_states_data;
const void *entry_invitation_step_jumps_data;
const void *network_check_text_data;
const void *communication_success_text_data;
const void *machine_id_text_data;
const void *communication_failed_text_data;
const void *stand_alone_machine_text_data;
const void *master_machine_text_data;
const void *slave_machine_text_data;
const void *isdn_machine_text_data;
const void *network_check_master_text_data;
const void *network_check_slave_text_data;
const void *network_check_isdn_text_data;
const void *board_check_text_data;
const void *wait_text_data;
const void *check_dualport_ram_characters_data;
const void *check_network_status_text_data;
const void *check_trans_end_text_data;
const void *network_error_text_data;
const void *connection_error_texts_data;
const void *communication_board_error_texts_data;
const void *communication_time_out_texts_data;
const void *link_board_ic_texts_data;
const void *stage_start_times_data;
const void *fork_next_stages_data;
const void *entry_frames_by_machines_data;
const void *draw_object_mode_jumps_data;
const void *sprite_flip_x_signs_data;
const void *sprite_flip_y_signs_data;
const void *animation_order_jumps_data;
const void *smoothed_flip_x_signs_data;
const void *smoothed_flip_signs_data;
const void *sprite_list_switches_data;
const void *sprite_list_switch_records_data;
const void *course_command_jumps_data;
const void *unused_segment_steps_data;
const void *unused_segment_shifts_data;
const void *segment_projection_pattern_data;
const void *unused_numbers_01060C_data;
const void *mixer_register_defaults_data;
const void *hidden_layer_pairs_data;
const void *sprite_control_mode_data;
const void *sprite_control_flip_data;
const void *sprite_control_rest_data;
const void *video_control_default_data;
const void *video_register_defaults_data;
const void *screen_hardware_records_data;
const void *screen_view_defaults_data;
const void *model_view_pitch_bases_data;
const void *sprite_ram_start_entries_data;
const void *last_colour_tables_data;
const void *bookkeeping_defaults_data;
const void *seat1_first_chute_entry_data;
const void *seat1_second_chute_entry_data;
const void *seat2_first_chute_entry_data;
const void *seat2_second_chute_entry_data;
const void *screen_fade_kind_jumps_data;
const void *screen_fade_starts_data;
const void *screen_fade_from_black_data;
const void *screen_fade_to_white_data;
const void *screen_fade_from_white_data;
const void *screen_fade_to_red_tint_data;
const void *screen_fade_from_red_tint_data;
const void *music_fade_addresses_data;
const void *car_model_engine_samples_data;
const void *demo_sounds_data;
const void *demo_second_sounds_data;
const void *octant_base_angles_data;
const void *octant_angle_factors_data;
const void *car_hit_box_sizes_data;
const void *road_object_stream_state_jumps_data;
const void *road_object_stream_command_jumps_data;
const void *crest_clip_state_jumps_data;
const void *scenery_state_jumps_data;
const void *flashing_scenery_state_jumps_data;
const void *scenery_pair_state_jumps_data;
const void *unused_0129D0_state_jumps_data;
const void *overhead_scenery_state_jumps_data;
const void *aurora_state_jumps_data;
const void *fork_sign_state_jumps_data;
const void *animated_scenery_state_jumps_data;
const void *animated_scenery_pair_state_jumps_data;
const void *road_crosser_state_jumps_data;
const void *kangaroo_state_jumps_data;
const void *moving_scenery_state_jumps_data;
const void *swooping_helicopter_state_jumps_data;
const void *start_gate_state_jumps_data;
const void *start_gate_light_palettes_data;
const void *start_flagman_state_jumps_data;
const void *flagman_state_jumps_data;
const void *start_balloon_state_jumps_data;
const void *ambient_sound_state_jumps_data;
const void *west_east_panel_state_jumps_data;
const void *santa_sleigh_state_jumps_data;
const void *goal_parade_rightward_state_jumps_data;
const void *sounding_scenery_state_jumps_data;
const void *goal_parade_leftward_state_jumps_data;
const void *goal_parade_dragon_state_jumps_data;
const void *traffic_spawner_state_jumps_data;
const void *traffic_car_state_jumps_data;
const void *traffic_stopping_car_state_jumps_data;
const void *traffic_figure_state_jumps_data;
const void *traffic_shake_frame_offsets_data;
const void *course_length_command_jumps_data;
const void *fork_branch_state_jumps_data;
const void *fork_branch_stage_palettes_data;
const void *race_car_occupant_state_jumps_data;
const void *rider_gesture_state_jumps_data;
const void *rider_gesture_x_offsets_data;
const void *rider_gesture_y_offsets_data;
const void *rider_gesture_car_states_data;
const void *rider_gesture_views_data;
const void *race_car_occupant_animations_data;
const void *race_car_rider_palettes_data;
const void *rider_gesture_animations_data;
const void *race_opening_state_jumps_data;
const void *race_opening_sound_step_jumps_data;
const void *race_opening_camera_step_jumps_data;
const void *stage_end_sounds_state_jumps_data;
const void *fork_camera_state_jumps_data;
const void *race_opening_sound_cues_data;
const void *stage_end_sound_cues_data;
const void *fork_camera_lift_steps_data;
const void *fork_camera_tilt_steps_data;
const void *race_car_ending_state_jumps_data;
const void *goal_actor_command_jumps_data;
const void *goal_actor_place_waits_data;
const void *ending_actor_lists_data;
const void *unfinished_ending_actor_count_data;
const void *unfinished_ending_actors_data;
const void *ending_actors_data;
const void *goal_actor_scripts_data;
const void *road_surface_state_jumps_data;
const void *road_surface_event_jumps_data;
const void *road_surface_layer_setups_data;
const void *road_surface_page_words_data;
const void *road_tiles_change_state_jumps_data;
const void *road_tiles_change_first_data_data;
const void *road_tiles_change_second_data_data;
const void *race_background_state_jumps_data;
const void *race_background_change_step_jumps_data;
const void *background_lower_animation_tile_pages_data;
const void *background_lower_animation_page_pairs_data;
const void *background_upper_animation_tile_pages_data;
const void *background_upper_animation_page_pairs_data;
const void *race_background_layer_setups_data;
const void *background_register_lists_data;
const void *background_page_words_data;
const void *stage_backgrounds_data;
const void *background_tile_banks_data;
const void *stage_tile_banks_data;
const void *palette_cycle_state_jumps_data;
const void *palette_cycle_running_jumps_data;
const void *sunset_fade_state_jumps_data;
const void *backdrop_far_state_jumps_data;
const void *backdrop_near_state_jumps_data;
const void *backdrop_landmark_state_jumps_data;
const void *backdrop_flashing_state_jumps_data;
const void *backdrop_translucent_state_jumps_data;
const void *stage_background_object_lists_data;
const void *lcd_scroll_step_jumps_data;
const void *dj_face_characters_data;
const void *lcd_restart_nibbles_data;
const void *lcd_custom_characters_data;
const void *lcd_boot_text_data;
const void *lcd_race_info_state_jumps_data;
const void *lcd_race_info_page_jumps_data;
const void *lcd_race_info_time_step_jumps_data;
const void *lcd_race_info_order_step_jumps_data;
const void *lcd_race_info_speed_step_jumps_data;
const void *lcd_race_info_maximum_step_jumps_data;
const void *lcd_race_info_average_step_jumps_data;
const void *lcd_race_info_finish_state_jumps_data;
const void *lcd_countdown_bars_data;
const void *lcd_time_label_data;
const void *lcd_order_label_data;
const void *lcd_speed_label_data;
const void *lcd_maximum_label_data;
const void *lcd_average_label_data;
const void *lcd_finish_label_data;
const void *car_radio_state_jumps_data;
const void *car_radio_talk_step_jumps_data;
const void *song_title_state_jumps_data;
const void *car_model_songs_data;
const void *radio_songs_data;
const void *route_stage_radio_sounds_data;
const void *radio_station_title_data;
const void *song_title_colours_data;
const void *stage_level_radio_messages_data;
const void *dj_messages_data;
const void *dj_remark_lists_data;
const void *title_screen_state_jumps_data;
const void *title_car_state_jumps_data;
const void *title_car_driver_state_jumps_data;
const void *title_car_passenger_state_jumps_data;
const void *title_driver_animations_data;
const void *title_passenger_animations_data;
const void *title_driver_palettes_data;
const void *title_passenger_palettes_data;
const void *title_rider_scales_data;
const void *title_driver_x_offsets_data;
const void *title_driver_y_offsets_data;
const void *title_passenger_x_offsets_data;
const void *title_passenger_y_offsets_data;
const void *title_palm_tree_state_jumps_data;
const void *title_logo_state_jumps_data;
const void *title_logo_copy_state_jumps_data;
const void *title_logo_car_state_jumps_data;
const void *title_logo_stripe_state_jumps_data;
const void *title_board_palms_state_jumps_data;
const void *title_seagull_state_jumps_data;
const void *title_picture_state_jumps_data;
const void *coin_prompt_state_jumps_data;
const void *coin_prompt_screen_jumps_data;
const void *coin_prompt_car_state_jumps_data;
const void *coin_prompt_message_state_jumps_data;
const void *ignition_key_prompt_state_jumps_data;
const void *ignition_key_prompt_pieces_data;
const void *coin_prompt_car_animations_data;
const void *coin_prompt_car_palettes_data;
const void *coin_prompt_message_animations_data;
const void *coin_prompt_message_palettes_data;
const void *coin_prompt_lcd_texts_data;
const void *credit_display_state_jumps_data;
const void *credit_display_screen_jumps_data;
const void *credit_free_play_text_data;
const void *credit_singular_text_data;
const void *credit_plural_text_data;
const void *credit_digit_characters_data;
const void *credit_display_animations_data;
const void *credit_display_palettes_data;
const void *title_car_screen_offsets_data;
const void *title_car_records_data;
const void *title_car_animations_data;
const void *title_logo_car_palettes_data;
const void *title_logo_flash_palettes_data;
const void *title_logo_copy_flash_palettes_data;
const void *title_pictures_data;
const void *title_seagull_places_data;
const void *title_logo_stripe_places_data;
const void *title_logo_car_places_data;
const void *title_logo_car_wave_frames_data;
const void *title_screen_layer_setups_data;
const void *title_background_setups_data;
const void *demo_captions_state_jumps_data;
const void *demo_caption_state_jumps_data;
const void *demo_caption_pictures_data;
const void *timeline_1AFC0_data;
const void *kanji_text_viewer_state_jumps_data;
const void *unused_kanji_text_viewer_words_data;
const void *kanji_texts_data;
const void *test_mode_lcd_text_data;
const void *test_mode_lcd_text_4_to_7_data;
const void *test_mode_lcd_text_8_to_11_data;
const void *test_mode_lcd_text_12_to_15_data;
const void *test_mode_menu_text_data;
const void *test_mode_menu_headings_data;
const void *test_mode_menu_cursor_cells_data;
const void *test_mode_write_count_text_data;
const void *memory_test_page_text_data;
const void *memory_test_now_testing_text_data;
const void *memory_test_result_cells_data;
const void *memory_test_result_texts_data;
const void *volume_adjustment_page_text_data;
const void *volume_adjustment_cursor_cells_data;
const void *volume_adjustment_cancel_cell_data;
const void *volume_adjustment_controls_text_data;
const void *volume_adjusting_text_data;
const void *volume_adjustment_bar_cells_data;
const void *volume_adjustment_bars_text_data;
const void *input_test_page_text_data;
const void *input_test_bars_text_data;
const void *input_test_items_data;
const void *input_test_on_off_cells_data;
const void *input_test_bar_cells_data;
const void *output_test_page_text_data;
const void *output_test_cursor_cells_data;
const void *output_test_exit_cell_data;
const void *output_test_outputs_data;
const void *test_mode_output_test_item_jumps_data;
const void *output_test_on_off_cells_data;
const void *test_mode_sound_test_item_jumps_data;
const void *sound_test_page_text_data;
const void *sound_test_cursor_cells_data;
const void *sound_test_exit_cell_data;
const void *sound_test_codes_data;
const void *crt_test_first_page_text_data;
const void *crt_test_second_page_text_data;
const void *test_mode_game_assignments_item_jumps_data;
const void *game_assignments_page_text_data;
const void *game_assignments_cursor_cells_data;
const void *game_assignments_exit_cell_data;
const void *steering_wheel_reaction_texts_data;
const void *advertise_sound_texts_data;
const void *game_assignments_setting_places_data;
const void *test_mode_coin_assignments_item_jumps_data;
const void *test_mode_coin_assignments_manual_item_jumps_data;
const void *coin_assignments_page_text_data;
const void *coin_manual_page_text_data;
const void *coin_assignments_cursor_cells_data;
const void *coin_manual_cursor_cells_data;
const void *coin_manual_exit_cell_data;
const void *coin_assignments_line_text_data;
const void *coin_setting_descriptions_data;
const void *no_bonus_adder_text_data;
const void *bonus_free_play_text_data;
const void *bonus_adder_text_data;
const void *coin_setting_records_data;
const void *coin_assignments_setting_places_data;
const void *test_mode_network_assignments_item_jumps_data;
const void *network_assignments_page_text_data;
const void *network_assignments_cursor_cells_data;
const void *network_assignments_exit_cell_data;
const void *communication_texts_data;
const void *privilege_mode_texts_data;
const void *network_assignments_setting_places_data;
const void *privilege_mode_settings_data;
const void *time_digit_steps_data;
const void *bookkeeping_first_page_text_data;
const void *bookkeeping_second_page_text_data;
const void *car_colour_names_data;
const void *backup_data_clear_page_text_data;
const void *backup_data_clear_cursor_cells_data;
const void *backup_data_clear_no_cell_data;
const void *backup_data_clear_completed_text_data;
const void *eeprom_caution_text_data;
const void *test_mode_instructions_text_data;
const void *exit_prompt_text_data;
const void *continue_prompt_text_data;
const void *test_mode_palettes_1_bytes_data;
const void *test_mode_palettes_1_data;
const void *test_mode_palettes_2_bytes_data;
const void *test_mode_palettes_2_data;
const void *road_object_streams_data;
const void *stage_road_object_lists_data;
const void *boot_palette_9e00_data;
const void *black_background_palette_data;
const void *background_palettes_data;
const void *background_leaving_fades_data;
const void *background_palette_fades_data;
const void *stage_road_palettes_data;
const void *background_road_palettes_data;
const void *scene_palettes_data;
const void *car_select_palette_data;
const void *ranking_palette_data;
const void *route_map_palette_data;
const void *title_palette_data;
const void *route_map_background_palette_data;
const void *sprite_palettes_data;
const void *sprite_animations_data;
const void *fork_branch_piece_animation_data;
const void *stage_courses_data;
const void *stage_road_page_sets_data;
const void *vblank_timer_period_data;
const void *lcd_timer_period_data;
const void *link_message_kind_jumps_data;
const void *vblank_seat_inputs_jumps_data;
const void *screen_vblank_counters_data;
const void *ic37_checksum_data;
const void *ic40_checksum_data;
const void *ic36_checksum_data;
const void *ic39_checksum_data;
const void *blank_sprite_places_data;
const void *sine_table_data;
const void *cosine_table_data;
const void *arctangents_data;
const void *one_bit_font_data;
const void *text_font_data;
const void *indirect_colour_tables_data;
const void *boot_tile_pages_5d_data;
const void *boot_tile_pages_5e_data;
const void *boot_tile_pages_29_to_4e_data;
const void *no_background_tile_pages_data;
const void *background_tile_page_lists_data;
const void *background_packed_tile_pages_data;
const void *solid_colour_blocks_data;
const void *text_sprite_words_0_1_data;
const void *text_sprite_size_data;
const void *text_sprite_font_data;
const void *text_sprite_palette_data;
const void *sprite_size_steps_data;
const void *entry_countdown_palette_fades_data;
const void *name_entry_palette_fades_data;
const void *manual_picked_palettes_data;
const void *automatic_picked_palettes_data;
const void *no_background_palettes_data;
const void *boot_palette_8000_data;
const void *road_row_size_step_lists_data;
const void *road_row_size_shift_lists_data;
const void *race_car_rider_places_data;
const void *perspective_scales_data;
const void *depth_layers_by_depth_data;
const void *kanji_row_pixels_data;
const void *kanji_font_data;

/* the tables the game loads from its assets: their names, addresses and pointers */
const game_table game_tables[] =
{
	{ "boot_e00000_bytes", 0x0000A4u, &boot_e00000_bytes_data },
	{ "boot_e80000_bytes", 0x0000B4u, &boot_e80000_bytes_data },
	{ "boot_interrupt_control_bytes", 0x0000B8u, &boot_interrupt_control_bytes_data },
	{ "signature_text", 0x00010Cu, &signature_text_data },
	{ "default_settings", 0x0004C0u, &default_settings_data },
	{ "seat_credits_addresses", 0x0008C4u, &seat_credits_addresses_data },
	{ "game_mode_jumps", 0x0008CCu, &game_mode_jumps_data },
	{ "analog_calibration_addresses", 0x000B0Cu, &analog_calibration_addresses_data },
	{ "analog_input_counts", 0x000B14u, &analog_input_counts_data },
	{ "second_task_start_frame", 0x000C98u, &second_task_start_frame_data },
	{ "first_attract_car_lists", 0x000D14u, &first_attract_car_lists_data },
	{ "isdn_connection_step_jumps", 0x000DACu, &isdn_connection_step_jumps_data },
	{ "isdn_status_state_jumps", 0x000EB0u, &isdn_status_state_jumps_data },
	{ "isdn_connecting_texts", 0x000F78u, &isdn_connecting_texts_data },
	{ "isdn_failed_text", 0x000F80u, &isdn_failed_text_data },
	{ "isdn_success_text", 0x000F84u, &isdn_success_text_data },
	{ "isdn_this_side_text", 0x000F88u, &isdn_this_side_text_data },
	{ "isdn_other_side_text", 0x000F8Cu, &isdn_other_side_text_data },
	{ "isdn_total_text", 0x000F90u, &isdn_total_text_data },
	{ "title_step_jumps", 0x001014u, &title_step_jumps_data },
	{ "bar_picture_bars", 0x0011B1u, &bar_picture_bars_data },
	{ "car_presentation_step_jumps", 0x00146Cu, &car_presentation_step_jumps_data },
	{ "demo_race_step_jumps", 0x001530u, &demo_race_step_jumps_data },
	{ "attract_lamp_steps", 0x001607u, &attract_lamp_steps_data },
	{ "car_presentation_state_jumps", 0x001694u, &car_presentation_state_jumps_data },
	{ "unused_attract_car_name_sounds", 0x00183Bu, &unused_attract_car_name_sounds_data },
	{ "unused_attract_car_animations_2", 0x001844u, &unused_attract_car_animations_2_data },
	{ "unused_attract_car_palettes_2", 0x001854u, &unused_attract_car_palettes_2_data },
	{ "unused_attract_car_animations_1", 0x001864u, &unused_attract_car_animations_1_data },
	{ "unused_attract_car_palettes_1", 0x001874u, &unused_attract_car_palettes_1_data },
	{ "unused_attract_car_caption_palettes", 0x001884u, &unused_attract_car_caption_palettes_data },
	{ "car_name_letter_state_jumps", 0x0019CCu, &car_name_letter_state_jumps_data },
	{ "attract_car_picture_animations", 0x001A88u, &attract_car_picture_animations_data },
	{ "attract_car_scene_palettes", 0x001A98u, &attract_car_scene_palettes_data },
	{ "car_presentation_backgrounds", 0x001AA0u, &car_presentation_backgrounds_data },
	{ "car_presentation_palette_cycle", 0x001AC8u, &car_presentation_palette_cycle_data },
	{ "staff_credits_code_sequence", 0x001ADCu, &staff_credits_code_sequence_data },
	{ "staff_credits_texts", 0x001AE8u, &staff_credits_texts_data },
	{ "attract_car_names", 0x001CECu, &attract_car_names_data },
	{ "car_name_letter_palette_steps", 0x001D70u, &car_name_letter_palette_steps_data },
	{ "ranking_step_jumps", 0x001DE0u, &ranking_step_jumps_data },
	{ "name_entry_state_jumps", 0x001ED0u, &name_entry_state_jumps_data },
	{ "name_entry_gas_step_jumps", 0x002088u, &name_entry_gas_step_jumps_data },
	{ "name_entry_place_jumps", 0x0020C8u, &name_entry_place_jumps_data },
	{ "name_entry_letter_state_jumps", 0x00221Cu, &name_entry_letter_state_jumps_data },
	{ "name_entry_lcd_state_jumps", 0x002304u, &name_entry_lcd_state_jumps_data },
	{ "name_entry_car_state_jumps", 0x002384u, &name_entry_car_state_jumps_data },
	{ "name_entry_drivers_state_jumps", 0x0023D4u, &name_entry_drivers_state_jumps_data },
	{ "name_entry_course_name_state_jumps", 0x002424u, &name_entry_course_name_state_jumps_data },
	{ "ranking_state_jumps", 0x002488u, &ranking_state_jumps_data },
	{ "ranking_background_state_jumps", 0x002564u, &ranking_background_state_jumps_data },
	{ "ranking_title_left_state_jumps", 0x002620u, &ranking_title_left_state_jumps_data },
	{ "ranking_title_right_state_jumps", 0x00266Cu, &ranking_title_right_state_jumps_data },
	{ "ranking_course_banner_state_jumps", 0x0026B8u, &ranking_course_banner_state_jumps_data },
	{ "ranking_record_character_state_jumps", 0x00279Cu, &ranking_record_character_state_jumps_data },
	{ "ranking_record_car_state_jumps", 0x00287Cu, &ranking_record_car_state_jumps_data },
	{ "passing_traffic_state_jumps", 0x002960u, &passing_traffic_state_jumps_data },
	{ "passing_car_state_jumps", 0x0029A4u, &passing_car_state_jumps_data },
	{ "ranking_background_tile_banks", 0x002C18u, &ranking_background_tile_banks_data },
	{ "ranking_background_register_sets", 0x002C44u, &ranking_background_register_sets_data },
	{ "ranking_mixer_addresses", 0x002CA4u, &ranking_mixer_addresses_data },
	{ "ranking_background_page_numbers", 0x002CACu, &ranking_background_page_numbers_data },
	{ "ranking_background_scroll_xs", 0x002CB4u, &ranking_background_scroll_xs_data },
	{ "default_course_records", 0x002CC4u, &default_course_records_data },
	{ "name_entry_letters", 0x002D00u, &name_entry_letters_data },
	{ "course_backgrounds", 0x002D20u, &course_backgrounds_data },
	{ "ranking_record_character_xs", 0x002D2Au, &ranking_record_character_xs_data },
	{ "ranking_record_character_ys", 0x002D40u, &ranking_record_character_ys_data },
	{ "name_entry_turn_rates", 0x002D6Cu, &name_entry_turn_rates_data },
	{ "name_entry_rejected_names", 0x002D7Cu, &name_entry_rejected_names_data },
	{ "name_entry_place_sounds", 0x002D98u, &name_entry_place_sounds_data },
	{ "certificate_car_animations", 0x002D9Cu, &certificate_car_animations_data },
	{ "car_model_palettes", 0x002DACu, &car_model_palettes_data },
	{ "certificate_driver_animations", 0x002DBCu, &certificate_driver_animations_data },
	{ "certificate_driver_palettes", 0x002DCCu, &certificate_driver_palettes_data },
	{ "car_model_turn_animations", 0x002DDCu, &car_model_turn_animations_data },
	{ "ranking_record_character_palettes", 0x002DECu, &ranking_record_character_palettes_data },
	{ "ranking_course_banner_animations", 0x002DFCu, &ranking_course_banner_animations_data },
	{ "ranking_course_banner_palettes", 0x002E10u, &ranking_course_banner_palettes_data },
	{ "certificate_course_animations", 0x002E24u, &certificate_course_animations_data },
	{ "certificate_course_palettes", 0x002E38u, &certificate_course_palettes_data },
	{ "name_entry_backgrounds", 0x002E4Cu, &name_entry_backgrounds_data },
	{ "game_step_jumps", 0x002E80u, &game_step_jumps_data },
	{ "game_start_c00074_bytes", 0x003463u, &game_start_c00074_bytes_data },
	{ "game_end_c00074_bytes", 0x003465u, &game_end_c00074_bytes_data },
	{ "game_end_c00074_next_bytes", 0x003467u, &game_end_c00074_next_bytes_data },
	{ "attract_demo_races", 0x0034F4u, &attract_demo_races_data },
	{ "meaning_of_the_light_title", 0x003504u, &meaning_of_the_light_title_data },
	{ "route_map_state_jumps", 0x003540u, &route_map_state_jumps_data },
	{ "route_map_car_state_jumps", 0x003E28u, &route_map_car_state_jumps_data },
	{ "route_map_sign_state_jumps", 0x003F34u, &route_map_sign_state_jumps_data },
	{ "route_map_sign_animations", 0x00403Au, &route_map_sign_animations_data },
	{ "route_map_sign_palettes", 0x00403Eu, &route_map_sign_palettes_data },
	{ "route_map_goal_xs", 0x004042u, &route_map_goal_xs_data },
	{ "route_map_landmark_state_jumps", 0x004064u, &route_map_landmark_state_jumps_data },
	{ "route_map_leg_state_jumps", 0x00424Cu, &route_map_leg_state_jumps_data },
	{ "route_map_leg_jumps", 0x004280u, &route_map_leg_jumps_data },
	{ "route_map_leg_car_state_jumps", 0x00442Cu, &route_map_leg_car_state_jumps_data },
	{ "route_map_leg_car_leg_jumps", 0x004474u, &route_map_leg_car_leg_jumps_data },
	{ "route_map_checkpoint_state_jumps", 0x004588u, &route_map_checkpoint_state_jumps_data },
	{ "route_map_finish_x_offsets", 0x00462Cu, &route_map_finish_x_offsets_data },
	{ "route_map_finish_y_offsets", 0x004634u, &route_map_finish_y_offsets_data },
	{ "route_map_direction_sign_state_jumps", 0x004648u, &route_map_direction_sign_state_jumps_data },
	{ "route_map_wait_banner_state_jumps", 0x0046C8u, &route_map_wait_banner_state_jumps_data },
	{ "game_over_banner_state_jumps", 0x00477Cu, &game_over_banner_state_jumps_data },
	{ "route_map_register_sets", 0x0047E8u, &route_map_register_sets_data },
	{ "route_map_backgrounds", 0x004868u, &route_map_backgrounds_data },
	{ "route_map_close_up_pages", 0x0048B8u, &route_map_close_up_pages_data },
	{ "route_map_routes_pages", 0x0048C0u, &route_map_routes_pages_data },
	{ "route_map_world_pages", 0x0048C8u, &route_map_world_pages_data },
	{ "route_map_start_scroll_xs", 0x0048D0u, &route_map_start_scroll_xs_data },
	{ "route_map_whole_scroll_xs", 0x0048D4u, &route_map_whole_scroll_xs_data },
	{ "route_map_sea_colour_addresses", 0x0048D8u, &route_map_sea_colour_addresses_data },
	{ "route_map_car_animations", 0x0048E0u, &route_map_car_animations_data },
	{ "route_map_car_palettes", 0x0048F0u, &route_map_car_palettes_data },
	{ "route_map_stage_xs", 0x004900u, &route_map_stage_xs_data },
	{ "route_map_stage_ys", 0x00492Au, &route_map_stage_ys_data },
	{ "route_map_direction_x_shifts", 0x004954u, &route_map_direction_x_shifts_data },
	{ "route_map_first_fork_leg_animations", 0x004958u, &route_map_first_fork_leg_animations_data },
	{ "route_map_fork_leg_animations", 0x00495Cu, &route_map_fork_leg_animations_data },
	{ "route_map_start_leg_car_places", 0x004964u, &route_map_start_leg_car_places_data },
	{ "route_map_first_fork_leg_car_places", 0x0049A4u, &route_map_first_fork_leg_car_places_data },
	{ "route_map_fork_leg_car_places", 0x004A24u, &route_map_fork_leg_car_places_data },
	{ "stage_result_labels", 0x004BA4u, &stage_result_labels_data },
	{ "stage_result_places", 0x004BDAu, &stage_result_places_data },
	{ "stage_result_retire", 0x004C0Au, &stage_result_retire_data },
	{ "route_map_landmarks", 0x004C14u, &route_map_landmarks_data },
	{ "thank_you_lcd_text", 0x005014u, &thank_you_lcd_text_data },
	{ "car_select_state_jumps", 0x005058u, &car_select_state_jumps_data },
	{ "car_select_choice_turn_jumps", 0x0053ECu, &car_select_choice_turn_jumps_data },
	{ "car_select_rowscroll_copies_jumps", 0x00548Cu, &car_select_rowscroll_copies_jumps_data },
	{ "car_attendant_state_jumps", 0x005534u, &car_attendant_state_jumps_data },
	{ "turntable_car_state_jumps", 0x0056C0u, &turntable_car_state_jumps_data },
	{ "turntable_scenery_state_jumps", 0x005770u, &turntable_scenery_state_jumps_data },
	{ "welcome_letter_state_jumps", 0x005890u, &welcome_letter_state_jumps_data },
	{ "select_car_heading_state_jumps", 0x005914u, &select_car_heading_state_jumps_data },
	{ "select_instruction_state_jumps", 0x0059C4u, &select_instruction_state_jumps_data },
	{ "transmission_choice_state_jumps", 0x005A28u, &transmission_choice_state_jumps_data },
	{ "automatic_panel_state_jumps", 0x005B50u, &automatic_panel_state_jumps_data },
	{ "manual_panel_state_jumps", 0x005BE4u, &manual_panel_state_jumps_data },
	{ "car_caption_state_jumps", 0x005D68u, &car_caption_state_jumps_data },
	{ "car_gears_caption_state_jumps", 0x005E1Cu, &car_gears_caption_state_jumps_data },
	{ "waiting_banner_state_jumps", 0x005EC0u, &waiting_banner_state_jumps_data },
	{ "car_select_entries_state_jumps", 0x005F5Cu, &car_select_entries_state_jumps_data },
	{ "car_select_gas_down_jumps", 0x0062B0u, &car_select_gas_down_jumps_data },
	{ "entry_countdown_lcd_texts", 0x006464u, &entry_countdown_lcd_texts_data },
	{ "entry_traffic_state_jumps", 0x00661Cu, &entry_traffic_state_jumps_data },
	{ "entry_traffic_car_state_jumps", 0x00665Cu, &entry_traffic_car_state_jumps_data },
	{ "car_pass_sounds", 0x0067A9u, &car_pass_sounds_data },
	{ "traffic_path", 0x0067B2u, &traffic_path_data },
	{ "car_select_tilemap_setups", 0x006920u, &car_select_tilemap_setups_data },
	{ "entry_countdown_backgrounds", 0x006988u, &entry_countdown_backgrounds_data },
	{ "car_select_default_cars", 0x0069B0u, &car_select_default_cars_data },
	{ "turntable_car_looks", 0x0069B8u, &turntable_car_looks_data },
	{ "turntable_car_frames", 0x0069D8u, &turntable_car_frames_data },
	{ "turntable_scenery_groups", 0x006A18u, &turntable_scenery_groups_data },
	{ "turntable_scenery_items", 0x006A78u, &turntable_scenery_items_data },
	{ "car_select_turn_delays", 0x006D9Cu, &car_select_turn_delays_data },
	{ "car_select_wheel_transmissions", 0x006DA4u, &car_select_wheel_transmissions_data },
	{ "welcome_letter_places", 0x006DACu, &welcome_letter_places_data },
	{ "welcome_letter_palette_steps", 0x006DCCu, &welcome_letter_palette_steps_data },
	{ "car_caption_palettes", 0x006DDEu, &car_caption_palettes_data },
	{ "car_select_car_sounds", 0x006DEEu, &car_select_car_sounds_data },
	{ "select_instruction_pieces", 0x006DF6u, &select_instruction_pieces_data },
	{ "transmission_panel_palette_steps", 0x006E18u, &transmission_panel_palette_steps_data },
	{ "automatic_panel_palette_lists", 0x006E30u, &automatic_panel_palette_lists_data },
	{ "manual_panel_palette_lists", 0x006E44u, &manual_panel_palette_lists_data },
	{ "driver_couple_looks", 0x006E58u, &driver_couple_looks_data },
	{ "car_gears_caption_frames", 0x006E78u, &car_gears_caption_frames_data },
	{ "choice_flag_palettes", 0x006E80u, &choice_flag_palettes_data },
	{ "choice_flag_number_animations", 0x006E90u, &choice_flag_number_animations_data },
	{ "car_select_entries_flag_blink", 0x006EA0u, &car_select_entries_flag_blink_data },
	{ "entry_lcd_text", 0x006EB0u, &entry_lcd_text_data },
	{ "mega_driver_title", 0x006EB6u, &mega_driver_title_data },
	{ "unused_numbers_006EC8", 0x006EC8u, &unused_numbers_006EC8_data },
	{ "player_car_state_jumps", 0x006F18u, &player_car_state_jumps_data },
	{ "player_car_time_up_step_jumps", 0x007164u, &player_car_time_up_step_jumps_data },
	{ "player_car_goal_step_jumps", 0x00720Cu, &player_car_goal_step_jumps_data },
	{ "player_car_rival_step_jumps", 0x007917u, &player_car_rival_step_jumps_data },
	{ "rival_warning_state_jumps", 0x007C44u, &rival_warning_state_jumps_data },
	{ "rival_alarm_state_jumps", 0x007CACu, &rival_alarm_state_jumps_data },
	{ "rival_warning_text", 0x007CDBu, &rival_warning_text_data },
	{ "player_car_hit_kind_jumps", 0x007D28u, &player_car_hit_kind_jumps_data },
	{ "crash_place_offsets", 0x008026u, &crash_place_offsets_data },
	{ "car_weights", 0x008038u, &car_weights_data },
	{ "car_crash_physics", 0x00804Au, &car_crash_physics_data },
	{ "grid_road_place_lists", 0x0090ACu, &grid_road_place_lists_data },
	{ "grid_segment_lists", 0x0091CCu, &grid_segment_lists_data },
	{ "player_car_steer_animations", 0x00926Cu, &player_car_steer_animations_data },
	{ "steer_frames_by_steering", 0x00927Cu, &steer_frames_by_steering_data },
	{ "player_car_wheelspin_animations", 0x009300u, &player_car_wheelspin_animations_data },
	{ "player_car_skid_animations_wheel_high", 0x009310u, &player_car_skid_animations_wheel_high_data },
	{ "player_car_skid_animations_wheel_low", 0x009410u, &player_car_skid_animations_wheel_low_data },
	{ "player_car_palettes", 0x009510u, &player_car_palettes_data },
	{ "player_car_arrival_animations", 0x009520u, &player_car_arrival_animations_data },
	{ "player_car_time_up_brakes", 0x009530u, &player_car_time_up_brakes_data },
	{ "goal_stops", 0x009540u, &goal_stops_data },
	{ "race_car_first_body_pieces", 0x009DCCu, &race_car_first_body_pieces_data },
	{ "race_car_first_body_animations", 0x009DDCu, &race_car_first_body_animations_data },
	{ "race_car_driver_animations", 0x009DECu, &race_car_driver_animations_data },
	{ "race_car_passenger_animations", 0x009DFCu, &race_car_passenger_animations_data },
	{ "race_car_driver_gesture_masks", 0x009E0Cu, &race_car_driver_gesture_masks_data },
	{ "race_car_passenger_gesture_masks", 0x009E14u, &race_car_passenger_gesture_masks_data },
	{ "race_car_driver_palettes", 0x009E1Cu, &race_car_driver_palettes_data },
	{ "race_car_passenger_palettes", 0x009E2Cu, &race_car_passenger_palettes_data },
	{ "race_car_driver_frame_counts", 0x009E3Cu, &race_car_driver_frame_counts_data },
	{ "race_car_passenger_frame_counts", 0x009E44u, &race_car_passenger_frame_counts_data },
	{ "race_car_body_wheel_kinds", 0x009E4Cu, &race_car_body_wheel_kinds_data },
	{ "unused_car_animations", 0x009EFCu, &unused_car_animations_data },
	{ "race_car_spray_palettes", 0x009F0Cu, &race_car_spray_palettes_data },
	{ "race_car_spray_2_animations", 0x009F2Cu, &race_car_spray_2_animations_data },
	{ "race_car_spray_1_animations", 0x009F4Cu, &race_car_spray_1_animations_data },
	{ "race_car_spray_frame_counts", 0x009F6Cu, &race_car_spray_frame_counts_data },
	{ "race_car_tag_palettes", 0x009F7Cu, &race_car_tag_palettes_data },
	{ "race_car_tag_animations", 0x009F8Cu, &race_car_tag_animations_data },
	{ "race_car_blink_starts", 0x009F9Cu, &race_car_blink_starts_data },
	{ "race_car_tag_blink", 0x009FA4u, &race_car_tag_blink_data },
	{ "unused_numbers_009FE4", 0x009FE4u, &unused_numbers_009FE4_data },
	{ "player_car_heading_quadrant_jumps", 0x00A5F4u, &player_car_heading_quadrant_jumps_data },
	{ "player_car_view_yaw_quadrant_jumps", 0x00A798u, &player_car_view_yaw_quadrant_jumps_data },
	{ "car_skid_noises", 0x00ABC3u, &car_skid_noises_data },
	{ "gas_pedal_curve", 0x00ABCBu, &gas_pedal_curve_data },
	{ "brake_pedal_curve", 0x00ACCBu, &brake_pedal_curve_data },
	{ "car_handlings", 0x00ADCCu, &car_handlings_data },
	{ "car_gear_lists", 0x00B04Cu, &car_gear_lists_data },
	{ "car_torque_curves", 0x00B0C0u, &car_torque_curves_data },
	{ "car_model_off_road_noises", 0x00B6FCu, &car_model_off_road_noises_data },
	{ "car_model_off_road_shakes", 0x00B704u, &car_model_off_road_shakes_data },
	{ "wheel_effect_1_jumps", 0x00B70Cu, &wheel_effect_1_jumps_data },
	{ "wheel_effect_2_jumps", 0x00B74Cu, &wheel_effect_2_jumps_data },
	{ "stage_roadside_surface_lists", 0x00B78Cu, &stage_roadside_surface_lists_data },
	{ "rev_meter_state_jumps", 0x00BFCCu, &rev_meter_state_jumps_data },
	{ "speedometer_state_jumps", 0x00C024u, &speedometer_state_jumps_data },
	{ "speed_unit_state_jumps", 0x00C0D4u, &speed_unit_state_jumps_data },
	{ "gear_indicator_state_jumps", 0x00C118u, &gear_indicator_state_jumps_data },
	{ "shift_up_hint_state_jumps", 0x00C23Cu, &shift_up_hint_state_jumps_data },
	{ "place_count_state_jumps", 0x00C2B8u, &place_count_state_jumps_data },
	{ "place_number_state_jumps", 0x00C350u, &place_number_state_jumps_data },
	{ "lap_timer_state_jumps", 0x00C44Cu, &lap_timer_state_jumps_data },
	{ "start_message_state_jumps", 0x00C5A8u, &start_message_state_jumps_data },
	{ "time_left_display_state_jumps", 0x00C66Cu, &time_left_display_state_jumps_data },
	{ "stage_entry_state_jumps", 0x00C880u, &stage_entry_state_jumps_data },
	{ "goal_state_jumps", 0x00C8C4u, &goal_state_jumps_data },
	{ "branch_arrow_state_jumps", 0x00CAC8u, &branch_arrow_state_jumps_data },
	{ "check_point_lcd_text_branch_0", 0x00CB98u, &check_point_lcd_text_branch_0_data },
	{ "check_point_lcd_text_branch_1", 0x00CBACu, &check_point_lcd_text_branch_1_data },
	{ "checkpoint_board_state_jumps", 0x00CBCCu, &checkpoint_board_state_jumps_data },
	{ "checkpoint_board_row_state_jumps", 0x00CC70u, &checkpoint_board_row_state_jumps_data },
	{ "checkpoint_board_car_places", 0x00CF68u, &checkpoint_board_car_places_data },
	{ "checkpoint_board_number_places", 0x00CF88u, &checkpoint_board_number_places_data },
	{ "checkpoint_board_behind_places", 0x00CFA8u, &checkpoint_board_behind_places_data },
	{ "checkpoint_board_car_sprites", 0x00CFC8u, &checkpoint_board_car_sprites_data },
	{ "checkpoint_board_number_animations", 0x00CFE8u, &checkpoint_board_number_animations_data },
	{ "checkpoint_board_time_places", 0x00CFF8u, &checkpoint_board_time_places_data },
	{ "gear_indicator_animations", 0x00D018u, &gear_indicator_animations_data },
	{ "stage_level_texts", 0x00D034u, &stage_level_texts_data },
	{ "total_time_text", 0x00D08Eu, &total_time_text_data },
	{ "branch_arrow_palette_steps", 0x00D0A0u, &branch_arrow_palette_steps_data },
	{ "dream_flying_song_title", 0x00D0AEu, &dream_flying_song_title_data },
	{ "lap_timer_checkpoint_states", 0x00D0C0u, &lap_timer_checkpoint_states_data },
	{ "entry_invitation_step_jumps", 0x00DDB4u, &entry_invitation_step_jumps_data },
	{ "network_check_text", 0x00DF84u, &network_check_text_data },
	{ "communication_success_text", 0x00DF98u, &communication_success_text_data },
	{ "machine_id_text", 0x00DFB4u, &machine_id_text_data },
	{ "communication_failed_text", 0x00DFCEu, &communication_failed_text_data },
	{ "stand_alone_machine_text", 0x00DFEAu, &stand_alone_machine_text_data },
	{ "master_machine_text", 0x00E00Cu, &master_machine_text_data },
	{ "slave_machine_text", 0x00E034u, &slave_machine_text_data },
	{ "isdn_machine_text", 0x00E055u, &isdn_machine_text_data },
	{ "network_check_master_text", 0x00E10Cu, &network_check_master_text_data },
	{ "network_check_slave_text", 0x00E128u, &network_check_slave_text_data },
	{ "network_check_isdn_text", 0x00E143u, &network_check_isdn_text_data },
	{ "board_check_text", 0x00E15Eu, &board_check_text_data },
	{ "wait_text", 0x00E170u, &wait_text_data },
	{ "check_dualport_ram_characters", 0x00E17Au, &check_dualport_ram_characters_data },
	{ "check_network_status_text", 0x00E1B6u, &check_network_status_text_data },
	{ "check_trans_end_text", 0x00E1D6u, &check_trans_end_text_data },
	{ "network_error_text", 0x00E40Eu, &network_error_text_data },
	{ "connection_error_texts", 0x00E422u, &connection_error_texts_data },
	{ "communication_board_error_texts", 0x00E464u, &communication_board_error_texts_data },
	{ "communication_time_out_texts", 0x00E484u, &communication_time_out_texts_data },
	{ "link_board_ic_texts", 0x00E4D0u, &link_board_ic_texts_data },
	{ "stage_start_times", 0x00E5B3u, &stage_start_times_data },
	{ "fork_next_stages", 0x00E5D3u, &fork_next_stages_data },
	{ "entry_frames_by_machines", 0x00E614u, &entry_frames_by_machines_data },
	{ "draw_object_mode_jumps", 0x00EB44u, &draw_object_mode_jumps_data },
	{ "sprite_flip_x_signs", 0x00F13Cu, &sprite_flip_x_signs_data },
	{ "sprite_flip_y_signs", 0x00F140u, &sprite_flip_y_signs_data },
	{ "animation_order_jumps", 0x00F34Cu, &animation_order_jumps_data },
	{ "smoothed_flip_x_signs", 0x00F4E8u, &smoothed_flip_x_signs_data },
	{ "smoothed_flip_signs", 0x00F4ECu, &smoothed_flip_signs_data },
	{ "sprite_list_switches", 0x00F508u, &sprite_list_switches_data },
	{ "sprite_list_switch_records", 0x00F528u, &sprite_list_switch_records_data },
	{ "course_command_jumps", 0x00FF40u, &course_command_jumps_data },
	{ "unused_segment_steps", 0x010309u, &unused_segment_steps_data },
	{ "unused_segment_shifts", 0x010425u, &unused_segment_shifts_data },
	{ "segment_projection_pattern", 0x010509u, &segment_projection_pattern_data },
	{ "unused_numbers_01060C", 0x01060Cu, &unused_numbers_01060C_data },
	{ "mixer_register_defaults", 0x010AB6u, &mixer_register_defaults_data },
	{ "hidden_layer_pairs", 0x010B06u, &hidden_layer_pairs_data },
	{ "sprite_control_mode", 0x010B0Au, &sprite_control_mode_data },
	{ "sprite_control_flip", 0x010B0Bu, &sprite_control_flip_data },
	{ "sprite_control_rest", 0x010B0Cu, &sprite_control_rest_data },
	{ "video_control_default", 0x010B10u, &video_control_default_data },
	{ "video_register_defaults", 0x010B12u, &video_register_defaults_data },
	{ "screen_hardware_records", 0x010BA0u, &screen_hardware_records_data },
	{ "screen_view_defaults", 0x010BC8u, &screen_view_defaults_data },
	{ "model_view_pitch_bases", 0x010BD2u, &model_view_pitch_bases_data },
	{ "sprite_ram_start_entries", 0x010BF4u, &sprite_ram_start_entries_data },
	{ "last_colour_tables", 0x010C44u, &last_colour_tables_data },
	{ "bookkeeping_defaults", 0x011458u, &bookkeeping_defaults_data },
	{ "seat1_first_chute_entry", 0x0114D4u, &seat1_first_chute_entry_data },
	{ "seat1_second_chute_entry", 0x011504u, &seat1_second_chute_entry_data },
	{ "seat2_first_chute_entry", 0x011534u, &seat2_first_chute_entry_data },
	{ "seat2_second_chute_entry", 0x011564u, &seat2_second_chute_entry_data },
	{ "screen_fade_kind_jumps", 0x01168Cu, &screen_fade_kind_jumps_data },
	{ "screen_fade_starts", 0x01173Au, &screen_fade_starts_data },
	{ "screen_fade_from_black", 0x01173Eu, &screen_fade_from_black_data },
	{ "screen_fade_to_white", 0x011742u, &screen_fade_to_white_data },
	{ "screen_fade_from_white", 0x011746u, &screen_fade_from_white_data },
	{ "screen_fade_to_red_tint", 0x01174Au, &screen_fade_to_red_tint_data },
	{ "screen_fade_from_red_tint", 0x01174Eu, &screen_fade_from_red_tint_data },
	{ "music_fade_addresses", 0x011FFCu, &music_fade_addresses_data },
	{ "car_model_engine_samples", 0x012026u, &car_model_engine_samples_data },
	{ "demo_sounds", 0x01202Eu, &demo_sounds_data },
	{ "demo_second_sounds", 0x01204Eu, &demo_second_sounds_data },
	{ "octant_base_angles", 0x0121D8u, &octant_base_angles_data },
	{ "octant_angle_factors", 0x0121E8u, &octant_angle_factors_data },
	{ "car_hit_box_sizes", 0x0126BCu, &car_hit_box_sizes_data },
	{ "road_object_stream_state_jumps", 0x012708u, &road_object_stream_state_jumps_data },
	{ "road_object_stream_command_jumps", 0x012748u, &road_object_stream_command_jumps_data },
	{ "crest_clip_state_jumps", 0x0127FCu, &crest_clip_state_jumps_data },
	{ "scenery_state_jumps", 0x012888u, &scenery_state_jumps_data },
	{ "flashing_scenery_state_jumps", 0x012914u, &flashing_scenery_state_jumps_data },
	{ "scenery_pair_state_jumps", 0x0129B8u, &scenery_pair_state_jumps_data },
	{ "unused_0129D0_state_jumps", 0x0129DCu, &unused_0129D0_state_jumps_data },
	{ "overhead_scenery_state_jumps", 0x012A00u, &overhead_scenery_state_jumps_data },
	{ "aurora_state_jumps", 0x012A2Cu, &aurora_state_jumps_data },
	{ "fork_sign_state_jumps", 0x012ADCu, &fork_sign_state_jumps_data },
	{ "animated_scenery_state_jumps", 0x012B00u, &animated_scenery_state_jumps_data },
	{ "animated_scenery_pair_state_jumps", 0x012B90u, &animated_scenery_pair_state_jumps_data },
	{ "road_crosser_state_jumps", 0x012BBCu, &road_crosser_state_jumps_data },
	{ "kangaroo_state_jumps", 0x012CB8u, &kangaroo_state_jumps_data },
	{ "moving_scenery_state_jumps", 0x012DC4u, &moving_scenery_state_jumps_data },
	{ "swooping_helicopter_state_jumps", 0x012EB0u, &swooping_helicopter_state_jumps_data },
	{ "start_gate_state_jumps", 0x012FC8u, &start_gate_state_jumps_data },
	{ "start_gate_light_palettes", 0x01306Eu, &start_gate_light_palettes_data },
	{ "start_flagman_state_jumps", 0x01308Cu, &start_flagman_state_jumps_data },
	{ "flagman_state_jumps", 0x013110u, &flagman_state_jumps_data },
	{ "start_balloon_state_jumps", 0x0131B0u, &start_balloon_state_jumps_data },
	{ "ambient_sound_state_jumps", 0x013238u, &ambient_sound_state_jumps_data },
	{ "west_east_panel_state_jumps", 0x0132A4u, &west_east_panel_state_jumps_data },
	{ "santa_sleigh_state_jumps", 0x013348u, &santa_sleigh_state_jumps_data },
	{ "goal_parade_rightward_state_jumps", 0x01345Cu, &goal_parade_rightward_state_jumps_data },
	{ "sounding_scenery_state_jumps", 0x01352Cu, &sounding_scenery_state_jumps_data },
	{ "goal_parade_leftward_state_jumps", 0x0135D8u, &goal_parade_leftward_state_jumps_data },
	{ "goal_parade_dragon_state_jumps", 0x0136A8u, &goal_parade_dragon_state_jumps_data },
	{ "traffic_spawner_state_jumps", 0x013778u, &traffic_spawner_state_jumps_data },
	{ "traffic_car_state_jumps", 0x0138F8u, &traffic_car_state_jumps_data },
	{ "traffic_stopping_car_state_jumps", 0x013B04u, &traffic_stopping_car_state_jumps_data },
	{ "traffic_figure_state_jumps", 0x013BB0u, &traffic_figure_state_jumps_data },
	{ "traffic_shake_frame_offsets", 0x013D45u, &traffic_shake_frame_offsets_data },
	{ "course_length_command_jumps", 0x013D94u, &course_length_command_jumps_data },
	{ "fork_branch_state_jumps", 0x013DF0u, &fork_branch_state_jumps_data },
	{ "fork_branch_stage_palettes", 0x0140C8u, &fork_branch_stage_palettes_data },
	{ "race_car_occupant_state_jumps", 0x014114u, &race_car_occupant_state_jumps_data },
	{ "rider_gesture_state_jumps", 0x014200u, &rider_gesture_state_jumps_data },
	{ "rider_gesture_x_offsets", 0x014360u, &rider_gesture_x_offsets_data },
	{ "rider_gesture_y_offsets", 0x014380u, &rider_gesture_y_offsets_data },
	{ "rider_gesture_car_states", 0x0143A0u, &rider_gesture_car_states_data },
	{ "rider_gesture_views", 0x0143A6u, &rider_gesture_views_data },
	{ "race_car_occupant_animations", 0x01440Eu, &race_car_occupant_animations_data },
	{ "race_car_rider_palettes", 0x01442Eu, &race_car_rider_palettes_data },
	{ "rider_gesture_animations", 0x01444Eu, &rider_gesture_animations_data },
	{ "race_opening_state_jumps", 0x01447Cu, &race_opening_state_jumps_data },
	{ "race_opening_sound_step_jumps", 0x0144A9u, &race_opening_sound_step_jumps_data },
	{ "race_opening_camera_step_jumps", 0x0144ECu, &race_opening_camera_step_jumps_data },
	{ "stage_end_sounds_state_jumps", 0x014520u, &stage_end_sounds_state_jumps_data },
	{ "fork_camera_state_jumps", 0x0145A0u, &fork_camera_state_jumps_data },
	{ "race_opening_sound_cues", 0x014660u, &race_opening_sound_cues_data },
	{ "stage_end_sound_cues", 0x01466Fu, &stage_end_sound_cues_data },
	{ "fork_camera_lift_steps", 0x014674u, &fork_camera_lift_steps_data },
	{ "fork_camera_tilt_steps", 0x014684u, &fork_camera_tilt_steps_data },
	{ "race_car_ending_state_jumps", 0x0146A0u, &race_car_ending_state_jumps_data },
	{ "goal_actor_command_jumps", 0x014994u, &goal_actor_command_jumps_data },
	{ "goal_actor_place_waits", 0x014A16u, &goal_actor_place_waits_data },
	{ "ending_actor_lists", 0x014A20u, &ending_actor_lists_data },
	{ "unfinished_ending_actor_count", 0x014A60u, &unfinished_ending_actor_count_data },
	{ "unfinished_ending_actors", 0x014A64u, &unfinished_ending_actors_data },
	{ "ending_actors", 0x014A7Cu, &ending_actors_data },
	{ "goal_actor_scripts", 0x01500Cu, &goal_actor_scripts_data },
	{ "road_surface_state_jumps", 0x016B0Cu, &road_surface_state_jumps_data },
	{ "road_surface_event_jumps", 0x016BBCu, &road_surface_event_jumps_data },
	{ "road_surface_layer_setups", 0x01710Cu, &road_surface_layer_setups_data },
	{ "road_surface_page_words", 0x01714Cu, &road_surface_page_words_data },
	{ "road_tiles_change_state_jumps", 0x0171E0u, &road_tiles_change_state_jumps_data },
	{ "road_tiles_change_first_data", 0x017444u, &road_tiles_change_first_data_data },
	{ "road_tiles_change_second_data", 0x0174B4u, &road_tiles_change_second_data_data },
	{ "race_background_state_jumps", 0x017530u, &race_background_state_jumps_data },
	{ "race_background_change_step_jumps", 0x017738u, &race_background_change_step_jumps_data },
	{ "background_lower_animation_tile_pages", 0x017904u, &background_lower_animation_tile_pages_data },
	{ "background_lower_animation_page_pairs", 0x01790Cu, &background_lower_animation_page_pairs_data },
	{ "background_upper_animation_tile_pages", 0x017988u, &background_upper_animation_tile_pages_data },
	{ "background_upper_animation_page_pairs", 0x0179A0u, &background_upper_animation_page_pairs_data },
	{ "race_background_layer_setups", 0x017A50u, &race_background_layer_setups_data },
	{ "background_register_lists", 0x017A78u, &background_register_lists_data },
	{ "background_page_words", 0x017AE0u, &background_page_words_data },
	{ "stage_backgrounds", 0x017B60u, &stage_backgrounds_data },
	{ "background_tile_banks", 0x017B7Fu, &background_tile_banks_data },
	{ "stage_tile_banks", 0x017BA9u, &stage_tile_banks_data },
	{ "palette_cycle_state_jumps", 0x017C08u, &palette_cycle_state_jumps_data },
	{ "palette_cycle_running_jumps", 0x017C68u, &palette_cycle_running_jumps_data },
	{ "sunset_fade_state_jumps", 0x017CB8u, &sunset_fade_state_jumps_data },
	{ "backdrop_far_state_jumps", 0x017DE4u, &backdrop_far_state_jumps_data },
	{ "backdrop_near_state_jumps", 0x017E98u, &backdrop_near_state_jumps_data },
	{ "backdrop_landmark_state_jumps", 0x017F7Cu, &backdrop_landmark_state_jumps_data },
	{ "backdrop_flashing_state_jumps", 0x018094u, &backdrop_flashing_state_jumps_data },
	{ "backdrop_translucent_state_jumps", 0x01814Cu, &backdrop_translucent_state_jumps_data },
	{ "stage_background_object_lists", 0x0181B8u, &stage_background_object_lists_data },
	{ "lcd_scroll_step_jumps", 0x018A70u, &lcd_scroll_step_jumps_data },
	{ "dj_face_characters", 0x018AE8u, &dj_face_characters_data },
	{ "lcd_restart_nibbles", 0x018B21u, &lcd_restart_nibbles_data },
	{ "lcd_custom_characters", 0x018B4Eu, &lcd_custom_characters_data },
	{ "lcd_boot_text", 0x018B90u, &lcd_boot_text_data },
	{ "lcd_race_info_state_jumps", 0x018BD4u, &lcd_race_info_state_jumps_data },
	{ "lcd_race_info_page_jumps", 0x018C64u, &lcd_race_info_page_jumps_data },
	{ "lcd_race_info_time_step_jumps", 0x018C84u, &lcd_race_info_time_step_jumps_data },
	{ "lcd_race_info_order_step_jumps", 0x018CF0u, &lcd_race_info_order_step_jumps_data },
	{ "lcd_race_info_speed_step_jumps", 0x018D5Cu, &lcd_race_info_speed_step_jumps_data },
	{ "lcd_race_info_maximum_step_jumps", 0x018D88u, &lcd_race_info_maximum_step_jumps_data },
	{ "lcd_race_info_average_step_jumps", 0x018DB4u, &lcd_race_info_average_step_jumps_data },
	{ "lcd_race_info_finish_state_jumps", 0x018E40u, &lcd_race_info_finish_state_jumps_data },
	{ "lcd_countdown_bars", 0x018EA0u, &lcd_countdown_bars_data },
	{ "lcd_time_label", 0x018F1Eu, &lcd_time_label_data },
	{ "lcd_order_label", 0x018F2Cu, &lcd_order_label_data },
	{ "lcd_speed_label", 0x018F3Au, &lcd_speed_label_data },
	{ "lcd_maximum_label", 0x018F48u, &lcd_maximum_label_data },
	{ "lcd_average_label", 0x018F56u, &lcd_average_label_data },
	{ "lcd_finish_label", 0x018F64u, &lcd_finish_label_data },
	{ "car_radio_state_jumps", 0x019044u, &car_radio_state_jumps_data },
	{ "car_radio_talk_step_jumps", 0x0191E0u, &car_radio_talk_step_jumps_data },
	{ "song_title_state_jumps", 0x019330u, &song_title_state_jumps_data },
	{ "car_model_songs", 0x019421u, &car_model_songs_data },
	{ "radio_songs", 0x01942Cu, &radio_songs_data },
	{ "route_stage_radio_sounds", 0x019458u, &route_stage_radio_sounds_data },
	{ "radio_station_title", 0x01954Cu, &radio_station_title_data },
	{ "song_title_colours", 0x019561u, &song_title_colours_data },
	{ "stage_level_radio_messages", 0x019571u, &stage_level_radio_messages_data },
	{ "dj_messages", 0x019576u, &dj_messages_data },
	{ "dj_remark_lists", 0x01966Cu, &dj_remark_lists_data },
	{ "title_screen_state_jumps", 0x019CB8u, &title_screen_state_jumps_data },
	{ "title_car_state_jumps", 0x019E78u, &title_car_state_jumps_data },
	{ "title_car_driver_state_jumps", 0x019F58u, &title_car_driver_state_jumps_data },
	{ "title_car_passenger_state_jumps", 0x019F6Cu, &title_car_passenger_state_jumps_data },
	{ "title_driver_animations", 0x01A012u, &title_driver_animations_data },
	{ "title_passenger_animations", 0x01A022u, &title_passenger_animations_data },
	{ "title_driver_palettes", 0x01A032u, &title_driver_palettes_data },
	{ "title_passenger_palettes", 0x01A042u, &title_passenger_palettes_data },
	{ "title_rider_scales", 0x01A052u, &title_rider_scales_data },
	{ "title_driver_x_offsets", 0x01A062u, &title_driver_x_offsets_data },
	{ "title_driver_y_offsets", 0x01A072u, &title_driver_y_offsets_data },
	{ "title_passenger_x_offsets", 0x01A082u, &title_passenger_x_offsets_data },
	{ "title_passenger_y_offsets", 0x01A092u, &title_passenger_y_offsets_data },
	{ "title_palm_tree_state_jumps", 0x01A0F0u, &title_palm_tree_state_jumps_data },
	{ "title_logo_state_jumps", 0x01A198u, &title_logo_state_jumps_data },
	{ "title_logo_copy_state_jumps", 0x01A2A8u, &title_logo_copy_state_jumps_data },
	{ "title_logo_car_state_jumps", 0x01A334u, &title_logo_car_state_jumps_data },
	{ "title_logo_stripe_state_jumps", 0x01A3F4u, &title_logo_stripe_state_jumps_data },
	{ "title_board_palms_state_jumps", 0x01A4A4u, &title_board_palms_state_jumps_data },
	{ "title_seagull_state_jumps", 0x01A544u, &title_seagull_state_jumps_data },
	{ "title_picture_state_jumps", 0x01A680u, &title_picture_state_jumps_data },
	{ "coin_prompt_state_jumps", 0x01A6DCu, &coin_prompt_state_jumps_data },
	{ "coin_prompt_screen_jumps", 0x01A744u, &coin_prompt_screen_jumps_data },
	{ "coin_prompt_car_state_jumps", 0x01A7D0u, &coin_prompt_car_state_jumps_data },
	{ "coin_prompt_message_state_jumps", 0x01A84Cu, &coin_prompt_message_state_jumps_data },
	{ "ignition_key_prompt_state_jumps", 0x01A8F0u, &ignition_key_prompt_state_jumps_data },
	{ "ignition_key_prompt_pieces", 0x01A95Bu, &ignition_key_prompt_pieces_data },
	{ "coin_prompt_car_animations", 0x01A986u, &coin_prompt_car_animations_data },
	{ "coin_prompt_car_palettes", 0x01A996u, &coin_prompt_car_palettes_data },
	{ "coin_prompt_message_animations", 0x01A9A6u, &coin_prompt_message_animations_data },
	{ "coin_prompt_message_palettes", 0x01A9ACu, &coin_prompt_message_palettes_data },
	{ "coin_prompt_lcd_texts", 0x01A9BCu, &coin_prompt_lcd_texts_data },
	{ "credit_display_state_jumps", 0x01AA0Cu, &credit_display_state_jumps_data },
	{ "credit_display_screen_jumps", 0x01AA4Cu, &credit_display_screen_jumps_data },
	{ "credit_free_play_text", 0x01AB62u, &credit_free_play_text_data },
	{ "credit_singular_text", 0x01AB72u, &credit_singular_text_data },
	{ "credit_plural_text", 0x01AB80u, &credit_plural_text_data },
	{ "credit_digit_characters", 0x01AB8Eu, &credit_digit_characters_data },
	{ "credit_display_animations", 0x01AB98u, &credit_display_animations_data },
	{ "credit_display_palettes", 0x01AB9Eu, &credit_display_palettes_data },
	{ "title_car_screen_offsets", 0x01ABA4u, &title_car_screen_offsets_data },
	{ "title_car_records", 0x01ABB4u, &title_car_records_data },
	{ "title_car_animations", 0x01AC34u, &title_car_animations_data },
	{ "title_logo_car_palettes", 0x01AC44u, &title_logo_car_palettes_data },
	{ "title_logo_flash_palettes", 0x01AC54u, &title_logo_flash_palettes_data },
	{ "title_logo_copy_flash_palettes", 0x01AC62u, &title_logo_copy_flash_palettes_data },
	{ "title_pictures", 0x01AC70u, &title_pictures_data },
	{ "title_seagull_places", 0x01ACA0u, &title_seagull_places_data },
	{ "title_logo_stripe_places", 0x01ACA8u, &title_logo_stripe_places_data },
	{ "title_logo_car_places", 0x01ACB4u, &title_logo_car_places_data },
	{ "title_logo_car_wave_frames", 0x01ACC0u, &title_logo_car_wave_frames_data },
	{ "title_screen_layer_setups", 0x01ACCCu, &title_screen_layer_setups_data },
	{ "title_background_setups", 0x01AD0Cu, &title_background_setups_data },
	{ "demo_captions_state_jumps", 0x01ADF4u, &demo_captions_state_jumps_data },
	{ "demo_caption_state_jumps", 0x01AE98u, &demo_caption_state_jumps_data },
	{ "demo_caption_pictures", 0x01AF00u, &demo_caption_pictures_data },
	{ "timeline_1AFC0", 0x01AFC0u, &timeline_1AFC0_data },
	{ "kanji_text_viewer_state_jumps", 0x01AFE8u, &kanji_text_viewer_state_jumps_data },
	{ "unused_kanji_text_viewer_words", 0x01B248u, &unused_kanji_text_viewer_words_data },
	{ "kanji_texts", 0x01B254u, &kanji_texts_data },
	{ "test_mode_lcd_text", 0x01C378u, &test_mode_lcd_text_data },
	{ "test_mode_lcd_text_4_to_7", 0x01C37Cu, &test_mode_lcd_text_4_to_7_data },
	{ "test_mode_lcd_text_8_to_11", 0x01C380u, &test_mode_lcd_text_8_to_11_data },
	{ "test_mode_lcd_text_12_to_15", 0x01C384u, &test_mode_lcd_text_12_to_15_data },
	{ "test_mode_menu_text", 0x01C490u, &test_mode_menu_text_data },
	{ "test_mode_menu_headings", 0x01C560u, &test_mode_menu_headings_data },
	{ "test_mode_menu_cursor_cells", 0x01C588u, &test_mode_menu_cursor_cells_data },
	{ "test_mode_write_count_text", 0x01C5A2u, &test_mode_write_count_text_data },
	{ "memory_test_page_text", 0x01CC9Cu, &memory_test_page_text_data },
	{ "memory_test_now_testing_text", 0x01CD87u, &memory_test_now_testing_text_data },
	{ "memory_test_result_cells", 0x01CD96u, &memory_test_result_cells_data },
	{ "memory_test_result_texts", 0x01CDC8u, &memory_test_result_texts_data },
	{ "volume_adjustment_page_text", 0x01CF71u, &volume_adjustment_page_text_data },
	{ "volume_adjustment_cursor_cells", 0x01CF9Cu, &volume_adjustment_cursor_cells_data },
	{ "volume_adjustment_cancel_cell", 0x01CF9Eu, &volume_adjustment_cancel_cell_data },
	{ "volume_adjustment_controls_text", 0x01CFA0u, &volume_adjustment_controls_text_data },
	{ "volume_adjusting_text", 0x01D021u, &volume_adjusting_text_data },
	{ "volume_adjustment_bar_cells", 0x01D030u, &volume_adjustment_bar_cells_data },
	{ "volume_adjustment_bars_text", 0x01D03Cu, &volume_adjustment_bars_text_data },
	{ "input_test_page_text", 0x01D26Cu, &input_test_page_text_data },
	{ "input_test_bars_text", 0x01D30Au, &input_test_bars_text_data },
	{ "input_test_items", 0x01D380u, &input_test_items_data },
	{ "input_test_on_off_cells", 0x01D3C0u, &input_test_on_off_cells_data },
	{ "input_test_bar_cells", 0x01D3D8u, &input_test_bar_cells_data },
	{ "output_test_page_text", 0x01D4F8u, &output_test_page_text_data },
	{ "output_test_cursor_cells", 0x01D5AAu, &output_test_cursor_cells_data },
	{ "output_test_exit_cell", 0x01D5BEu, &output_test_exit_cell_data },
	{ "output_test_outputs", 0x01D5C0u, &output_test_outputs_data },
	{ "test_mode_output_test_item_jumps", 0x01D5ECu, &test_mode_output_test_item_jumps_data },
	{ "output_test_on_off_cells", 0x01D618u, &output_test_on_off_cells_data },
	{ "test_mode_sound_test_item_jumps", 0x01D77Cu, &test_mode_sound_test_item_jumps_data },
	{ "sound_test_page_text", 0x01D788u, &sound_test_page_text_data },
	{ "sound_test_cursor_cells", 0x01D7C0u, &sound_test_cursor_cells_data },
	{ "sound_test_exit_cell", 0x01D7C4u, &sound_test_exit_cell_data },
	{ "sound_test_codes", 0x01D7C6u, &sound_test_codes_data },
	{ "crt_test_first_page_text", 0x01D9C7u, &crt_test_first_page_text_data },
	{ "crt_test_second_page_text", 0x01D9DCu, &crt_test_second_page_text_data },
	{ "test_mode_game_assignments_item_jumps", 0x01DBD0u, &test_mode_game_assignments_item_jumps_data },
	{ "game_assignments_page_text", 0x01DBF8u, &game_assignments_page_text_data },
	{ "game_assignments_cursor_cells", 0x01DCCEu, &game_assignments_cursor_cells_data },
	{ "game_assignments_exit_cell", 0x01DCE0u, &game_assignments_exit_cell_data },
	{ "steering_wheel_reaction_texts", 0x01DCE4u, &steering_wheel_reaction_texts_data },
	{ "advertise_sound_texts", 0x01DCECu, &advertise_sound_texts_data },
	{ "game_assignments_setting_places", 0x01DD14u, &game_assignments_setting_places_data },
	{ "test_mode_coin_assignments_item_jumps", 0x01E0D8u, &test_mode_coin_assignments_item_jumps_data },
	{ "test_mode_coin_assignments_manual_item_jumps", 0x01E0E4u, &test_mode_coin_assignments_manual_item_jumps_data },
	{ "coin_assignments_page_text", 0x01E0F4u, &coin_assignments_page_text_data },
	{ "coin_manual_page_text", 0x01E13Fu, &coin_manual_page_text_data },
	{ "coin_assignments_cursor_cells", 0x01E200u, &coin_assignments_cursor_cells_data },
	{ "coin_manual_cursor_cells", 0x01E206u, &coin_manual_cursor_cells_data },
	{ "coin_manual_exit_cell", 0x01E20Cu, &coin_manual_exit_cell_data },
	{ "coin_assignments_line_text", 0x01E20Eu, &coin_assignments_line_text_data },
	{ "coin_setting_descriptions", 0x01E220u, &coin_setting_descriptions_data },
	{ "no_bonus_adder_text", 0x01E39Eu, &no_bonus_adder_text_data },
	{ "bonus_free_play_text", 0x01E3BCu, &bonus_free_play_text_data },
	{ "bonus_adder_text", 0x01E3CBu, &bonus_adder_text_data },
	{ "coin_setting_records", 0x01E3E8u, &coin_setting_records_data },
	{ "coin_assignments_setting_places", 0x01E44Du, &coin_assignments_setting_places_data },
	{ "test_mode_network_assignments_item_jumps", 0x01E61Cu, &test_mode_network_assignments_item_jumps_data },
	{ "network_assignments_page_text", 0x01E62Cu, &network_assignments_page_text_data },
	{ "network_assignments_cursor_cells", 0x01E67Cu, &network_assignments_cursor_cells_data },
	{ "network_assignments_exit_cell", 0x01E682u, &network_assignments_exit_cell_data },
	{ "communication_texts", 0x01E684u, &communication_texts_data },
	{ "privilege_mode_texts", 0x01E68Cu, &privilege_mode_texts_data },
	{ "network_assignments_setting_places", 0x01E6E0u, &network_assignments_setting_places_data },
	{ "privilege_mode_settings", 0x01E6E5u, &privilege_mode_settings_data },
	{ "time_digit_steps", 0x01E970u, &time_digit_steps_data },
	{ "bookkeeping_first_page_text", 0x01EA5Cu, &bookkeeping_first_page_text_data },
	{ "bookkeeping_second_page_text", 0x01EBB9u, &bookkeeping_second_page_text_data },
	{ "car_colour_names", 0x01ED94u, &car_colour_names_data },
	{ "backup_data_clear_page_text", 0x01EE79u, &backup_data_clear_page_text_data },
	{ "backup_data_clear_cursor_cells", 0x01EEAEu, &backup_data_clear_cursor_cells_data },
	{ "backup_data_clear_no_cell", 0x01EEB0u, &backup_data_clear_no_cell_data },
	{ "backup_data_clear_completed_text", 0x01EEB2u, &backup_data_clear_completed_text_data },
	{ "eeprom_caution_text", 0x01EF12u, &eeprom_caution_text_data },
	{ "test_mode_instructions_text", 0x01F282u, &test_mode_instructions_text_data },
	{ "exit_prompt_text", 0x01F2BCu, &exit_prompt_text_data },
	{ "continue_prompt_text", 0x01F2DEu, &continue_prompt_text_data },
	{ "test_mode_palettes_1_bytes", 0x01F302u, &test_mode_palettes_1_bytes_data },
	{ "test_mode_palettes_1", 0x01F304u, &test_mode_palettes_1_data },
	{ "test_mode_palettes_2_bytes", 0x01F504u, &test_mode_palettes_2_bytes_data },
	{ "test_mode_palettes_2", 0x01F506u, &test_mode_palettes_2_data },
	{ "road_object_streams", 0x020800u, &road_object_streams_data },
	{ "stage_road_object_lists", 0x02E1F0u, &stage_road_object_lists_data },
	{ "boot_palette_9e00", 0x03153Cu, &boot_palette_9e00_data },
	{ "black_background_palette", 0x031740u, &black_background_palette_data },
	{ "background_palettes", 0x0318CCu, &background_palettes_data },
	{ "background_leaving_fades", 0x0319F0u, &background_leaving_fades_data },
	{ "background_palette_fades", 0x031B14u, &background_palette_fades_data },
	{ "stage_road_palettes", 0x031C38u, &stage_road_palettes_data },
	{ "background_road_palettes", 0x031CB8u, &background_road_palettes_data },
	{ "scene_palettes", 0x031DDCu, &scene_palettes_data },
	{ "car_select_palette", 0x031E7Cu, &car_select_palette_data },
	{ "ranking_palette", 0x031E80u, &ranking_palette_data },
	{ "route_map_palette", 0x031E84u, &route_map_palette_data },
	{ "title_palette", 0x031E88u, &title_palette_data },
	{ "route_map_background_palette", 0x031E8Cu, &route_map_background_palette_data },
	{ "sprite_palettes", 0x032BA4u, &sprite_palettes_data },
	{ "sprite_animations", 0x034138u, &sprite_animations_data },
	{ "fork_branch_piece_animation", 0x034308u, &fork_branch_piece_animation_data },
	{ "stage_courses", 0x03CC00u, &stage_courses_data },
	{ "stage_road_page_sets", 0x03CC80u, &stage_road_page_sets_data },
	{ "vblank_timer_period", 0x03F82Au, &vblank_timer_period_data },
	{ "lcd_timer_period", 0x03F82Cu, &lcd_timer_period_data },
	{ "link_message_kind_jumps", 0x03F85Cu, &link_message_kind_jumps_data },
	{ "vblank_seat_inputs_jumps", 0x03FAC4u, &vblank_seat_inputs_jumps_data },
	{ "screen_vblank_counters", 0x03FACCu, &screen_vblank_counters_data },
	{ "ic37_checksum", 0x03FFF8u, &ic37_checksum_data },
	{ "ic40_checksum", 0x03FFFAu, &ic40_checksum_data },
	{ "ic36_checksum", 0x03FFFCu, &ic36_checksum_data },
	{ "ic39_checksum", 0x03FFFEu, &ic39_checksum_data },
	{ "blank_sprite_places", 0x100000u, &blank_sprite_places_data },
	{ "sine_table", 0x100C00u, &sine_table_data },
	{ "cosine_table", 0x101400u, &cosine_table_data },
	{ "arctangents", 0x103400u, &arctangents_data },
	{ "one_bit_font", 0x103C20u, &one_bit_font_data },
	{ "text_font", 0x104020u, &text_font_data },
	{ "indirect_colour_tables", 0x107020u, &indirect_colour_tables_data },
	{ "boot_tile_pages_5d", 0x109420u, &boot_tile_pages_5d_data },
	{ "boot_tile_pages_5e", 0x109428u, &boot_tile_pages_5e_data },
	{ "boot_tile_pages_29_to_4e", 0x109578u, &boot_tile_pages_29_to_4e_data },
	{ "no_background_tile_pages", 0x109684u, &no_background_tile_pages_data },
	{ "background_tile_page_lists", 0x109694u, &background_tile_page_lists_data },
	{ "background_packed_tile_pages", 0x109E0Cu, &background_packed_tile_pages_data },
	{ "solid_colour_blocks", 0x12297Cu, &solid_colour_blocks_data },
	{ "text_sprite_words_0_1", 0x122B5Cu, &text_sprite_words_0_1_data },
	{ "text_sprite_size", 0x122B60u, &text_sprite_size_data },
	{ "text_sprite_font", 0x122B64u, &text_sprite_font_data },
	{ "text_sprite_palette", 0x122B66u, &text_sprite_palette_data },
	{ "sprite_size_steps", 0x122B74u, &sprite_size_steps_data },
	{ "entry_countdown_palette_fades", 0x13F66Cu, &entry_countdown_palette_fades_data },
	{ "name_entry_palette_fades", 0x13F6C0u, &name_entry_palette_fades_data },
	{ "manual_picked_palettes", 0x13F95Cu, &manual_picked_palettes_data },
	{ "automatic_picked_palettes", 0x13F998u, &automatic_picked_palettes_data },
	{ "no_background_palettes", 0x13F9D4u, &no_background_palettes_data },
	{ "boot_palette_8000", 0x153904u, &boot_palette_8000_data },
	{ "road_row_size_step_lists", 0x1598CCu, &road_row_size_step_lists_data },
	{ "road_row_size_shift_lists", 0x159AFCu, &road_row_size_shift_lists_data },
	{ "race_car_rider_places", 0x18D25Cu, &race_car_rider_places_data },
	{ "perspective_scales", 0x19A340u, &perspective_scales_data },
	{ "depth_layers_by_depth", 0x1A0340u, &depth_layers_by_depth_data },
	{ "kanji_row_pixels", 0x1A6340u, &kanji_row_pixels_data },
	{ "kanji_font", 0x1CF000u, &kanji_font_data },
};

const size_t game_table_count = 653;

/* those of them that hold links into the program's data, which the loader makes arrays of
   pointers of (memory.ROM_LINK_TABLES) */
const void **const game_link_tables[] =
{
	&seat_credits_addresses_data,
	&analog_calibration_addresses_data,
	&first_attract_car_lists_data,
	&isdn_connecting_texts_data,
	&isdn_failed_text_data,
	&isdn_success_text_data,
	&isdn_this_side_text_data,
	&isdn_other_side_text_data,
	&isdn_total_text_data,
	&car_presentation_palette_cycle_data,
	&attract_car_names_data,
	&ranking_mixer_addresses_data,
	&entry_countdown_lcd_texts_data,
	&automatic_panel_palette_lists_data,
	&manual_panel_palette_lists_data,
	&car_crash_physics_data,
	&grid_road_place_lists_data,
	&grid_segment_lists_data,
	&goal_stops_data,
	&car_handlings_data,
	&car_gear_lists_data,
	&car_torque_curves_data,
	&stage_level_texts_data,
	&link_board_ic_texts_data,
	&sprite_list_switches_data,
	&screen_hardware_records_data,
	&ending_actor_lists_data,
	&background_lower_animation_tile_pages_data,
	&background_upper_animation_tile_pages_data,
	&background_register_lists_data,
	&stage_background_object_lists_data,
	&lcd_countdown_bars_data,
	&dj_remark_lists_data,
	&coin_prompt_lcd_texts_data,
	&kanji_texts_data,
	&test_mode_menu_headings_data,
	&steering_wheel_reaction_texts_data,
	&advertise_sound_texts_data,
	&coin_setting_descriptions_data,
	&communication_texts_data,
	&privilege_mode_texts_data,
	&road_object_streams_data,
	&stage_road_object_lists_data,
	&background_palettes_data,
	&background_leaving_fades_data,
	&background_palette_fades_data,
	&stage_road_palettes_data,
	&background_road_palettes_data,
	&scene_palettes_data,
	&car_select_palette_data,
	&ranking_palette_data,
	&route_map_palette_data,
	&title_palette_data,
	&route_map_background_palette_data,
	&sprite_palettes_data,
	&sprite_animations_data,
	&fork_branch_piece_animation_data,
	&stage_courses_data,
	&screen_vblank_counters_data,
	&background_tile_page_lists_data,
	&road_row_size_step_lists_data,
	&road_row_size_shift_lists_data,
	&race_car_rider_places_data,
};

const size_t game_link_table_count = 63;

/* the kinds those tables lead to: the loader makes pointers to native records (game_record_kinds)
   where the kind is one, to places of the state (ROM_RECORD_STATE, memory.STATE_LINK_TABLES), to the
   pieces' bytes elsewhere (ROM_RECORD_NONE) */
const unsigned game_link_table_kinds[] =
{
	ROM_RECORD_STATE,
	ROM_RECORD_STATE,
	ROM_RECORD_NONE,
	ROM_RECORD_text_layer_record,
	ROM_RECORD_text_layer_record,
	ROM_RECORD_text_layer_record,
	ROM_RECORD_text_layer_record,
	ROM_RECORD_text_layer_record,
	ROM_RECORD_text_layer_record,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_STATE,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_car_handling,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_text_layer_record,
	ROM_RECORD_NONE,
	ROM_RECORD_screen_hardware,
	ROM_RECORD_object_start_list,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_background_registers,
	ROM_RECORD_object_start_list,
	ROM_RECORD_NONE,
	ROM_RECORD_remark_routines,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_test_mode_text_line,
	ROM_RECORD_test_mode_text_line,
	ROM_RECORD_test_mode_text_line,
	ROM_RECORD_NONE,
	ROM_RECORD_test_mode_text_line,
	ROM_RECORD_test_mode_text_line,
	ROM_RECORD_road_object_stream_entry,
	ROM_RECORD_traffic_spawn_entry,
	ROM_RECORD_NONE,
	ROM_RECORD_palette_fade_list,
	ROM_RECORD_palette_fade_list,
	ROM_RECORD_stage_road_palette_record,
	ROM_RECORD_road_palette_record,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_sprite_animation,
	ROM_RECORD_sprite_animation,
	ROM_RECORD_course_entry,
	ROM_RECORD_STATE,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
	ROM_RECORD_NONE,
};

/* the record kinds the loader makes native records of (memory.ROM_LINK_RECORDS): each member's place
   in the record as the V70 holds it and in the struct, what it is (a value, a link, the links after
   the record, the words after it in place), its width and count, and the kind its link leads to */
static const rom_record_member aurora_record_members[] =
{
	{ 0x00u, offsetof(struct aurora_record, animations), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct aurora_record, palette), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x06u, offsetof(struct aurora_record, flags), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
	{ 0x07u, offsetof(struct aurora_record, animation_frames), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member background_registers_members[] =
{
	{ 0x00u, offsetof(struct background_registers, pages_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct background_registers, tile_banks_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x08u, offsetof(struct background_registers, zoom_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x0Cu, offsetof(struct background_registers, zoom_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x10u, offsetof(struct background_registers, zoom_centre_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x14u, offsetof(struct background_registers, zoom_centre_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x18u, offsetof(struct background_registers, scroll_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x1Cu, offsetof(struct background_registers, scroll_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x20u, offsetof(struct background_registers, second_scroll_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x24u, offsetof(struct background_registers, second_scroll_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x28u, offsetof(struct background_registers, video_mask), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x2Cu, offsetof(struct background_registers, mixer_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member background_setup_members[] =
{
	{ 0x00u, offsetof(struct background_setup, pages), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct background_setup, second_pages), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x08u, offsetof(struct background_setup, tile_bank), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
	{ 0x09u, offsetof(struct background_setup, second_tile_bank), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
	{ 0x0Au, offsetof(struct background_setup, priority), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
	{ 0x0Bu, offsetof(struct background_setup, second_priority), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
	{ 0x0Cu, offsetof(struct background_setup, tile_pages), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x10u, offsetof(struct background_setup, palette_list), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member car_handling_members[] =
{
	{ 0x00u, offsetof(struct car_handling, steering), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x08u, offsetof(struct car_handling, off_road_drag), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x0Cu, offsetof(struct car_handling, spin_start_force), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x10u, offsetof(struct car_handling, spin_end_force), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x14u, offsetof(struct car_handling, spin_drive_force), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x1Au, offsetof(struct car_handling, half_width), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x1Cu, offsetof(struct car_handling, brake_factor), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x20u, offsetof(struct car_handling, grip), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x24u, offsetof(struct car_handling, slide_factor), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member car_select_tilemap_setup_members[] =
{
	{ 0x00u, offsetof(struct car_select_tilemap_setup, scroll_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct car_select_tilemap_setup, scroll_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x08u, offsetof(struct car_select_tilemap_setup, second_scroll_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x0Cu, offsetof(struct car_select_tilemap_setup, second_scroll_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x10u, offsetof(struct car_select_tilemap_setup, rowscroll_address), ROM_MEMBER_BOARD, 4u, 1u, ROM_RECORD_NONE, 0u, 0u, 0u, 0u, 0x0031C000u, 0x0031DFFEu },
	{ 0x14u, offsetof(struct car_select_tilemap_setup, rowselect_address), ROM_MEMBER_BOARD, 4u, 1u, ROM_RECORD_NONE, 0u, 0u, 0u, 0u, 0x0031C000u, 0x0031DFFEu },
	{ 0x18u, offsetof(struct car_select_tilemap_setup, background), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_background_setup },
	{ 0x1Cu, offsetof(struct car_select_tilemap_setup, video_register_bits), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member course_entry_members[] =
{
	{ 0x00u, offsetof(struct course_entry, length), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member course_entry_run_members[] =
{
	{ 0x02u, offsetof(struct course_entry, pitch_step), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
	{ 0x03u, offsetof(struct course_entry, heading_step), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct course_entry, width_code), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
	{ 0x05u, offsetof(struct course_entry, road_event), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member course_entry_stage_members[] =
{
	{ 0x02u, offsetof(struct course_entry, stage_level), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
	{ 0x03u, offsetof(struct course_entry, stage), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member course_entry_branches_members[] =
{
	{ 0x00u, offsetof(struct course_entry, branch_stages), ROM_MEMBER_VALUE, 1u, 2u, ROM_RECORD_NONE },
	{ 0x02u, offsetof(struct course_entry, branch_courses), ROM_MEMBER_LINK, 4u, 2u, ROM_RECORD_course_entry },
};

static const rom_record_case course_entry_cases[] =
{
	{ 1, 32767, 0x6u, ROM_NEXT_RECORD, 0u, course_entry_run_members, 4u },    /* run */
	{ 0, 0, 0x2u, ROM_NEXT_NONE, 0u, NULL, 0u },    /* end */
	{ -1, -1, 0x6u, ROM_NEXT_LINK, 0x02u, NULL, 0u },    /* jump */
	{ -2, -2, 0x2u, ROM_NEXT_CASE, 8u, NULL, 0u },    /* fork */
	{ -3, -3, 0x6u, ROM_NEXT_RECORD, 0u, NULL, 0u },    /* level_road */
	{ -4, -4, 0x4u, ROM_NEXT_RECORD, 0u, course_entry_stage_members, 2u },    /* stage */
	{ -5, -5, 0x6u, ROM_NEXT_RECORD, 0u, NULL, 0u },    /* straight_road */
	{ -6, -6, 0x2u, ROM_NEXT_RECORD, 0u, NULL, 0u },    /* goal */
	{ 1, 0, 0xAu, ROM_NEXT_NONE, 0u, course_entry_branches_members, 2u },    /* branches */
};

static const rom_record_variants course_entry_variants =
{
	0x00u, 2u, 1, offsetof(struct course_entry, next), course_entry_cases, 9u
};

static const rom_record_member demo_caption_cue_members[] =
{
	{ 0x00u, offsetof(struct demo_caption_cue, frame), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct demo_caption_cue, routine), ROM_MEMBER_FUNCTION, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member dj_message_members[] =
{
	{ 0x00u, offsetof(struct dj_message, mouth_shapes), ROM_MEMBER_LINK_24, 4u, 1u, ROM_RECORD_NONE },
	{ 0x00u, offsetof(struct dj_message, sound), ROM_MEMBER_TOP_BYTE, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member flashing_scenery_record_members[] =
{
	{ 0x00u, offsetof(struct flashing_scenery_record, animation), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x02u, offsetof(struct flashing_scenery_record, palettes), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x06u, offsetof(struct flashing_scenery_record, flags), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
	{ 0x07u, offsetof(struct flashing_scenery_record, size_table), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
	{ 0x08u, offsetof(struct flashing_scenery_record, scale_shift), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
	{ 0x09u, offsetof(struct flashing_scenery_record, side), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
	{ 0x0Au, offsetof(struct flashing_scenery_record, x_offset), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x0Cu, offsetof(struct flashing_scenery_record, y_offset), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x0Eu, offsetof(struct flashing_scenery_record, spacing), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x10u, offsetof(struct flashing_scenery_record, count), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x12u, offsetof(struct flashing_scenery_record, hit_box.along_start), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x14u, offsetof(struct flashing_scenery_record, hit_box.along_end), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x16u, offsetof(struct flashing_scenery_record, hit_box.across_start), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x18u, offsetof(struct flashing_scenery_record, hit_box.across_end), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member object_list_pair_members[] =
{
	{ 0x00u, offsetof(struct object_list_pair, handler), ROM_MEMBER_FUNCTION, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct object_list_pair, data), ROM_MEMBER_OBJECT_LINK, 4u, 1u, 0x00u, offsetof(struct object, list_data) },
};

static const rom_record_member object_start_list_members[] =
{
	{ 0x00u, offsetof(struct object_start_list, count), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct object_start_list, pairs), ROM_MEMBER_RECORDS_AFTER, 4u, 0u, ROM_RECORD_object_list_pair },
};

static const rom_record_member output_test_output_members[] =
{
	{ 0x00u, offsetof(struct output_test_output, cell), ROM_MEMBER_BOARD, 2u, 1u, ROM_RECORD_NONE, 0u, 0x00310000u },
	{ 0x02u, offsetof(struct output_test_output, variable), ROM_MEMBER_STATE_LINK, 1u, 1u, ROM_RECORD_NONE, 0u, 0x0020E000u },
	{ 0x03u, offsetof(struct output_test_output, bit), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member packed_block_entry_members[] =
{
	{ 0x00u, offsetof(struct packed_block_entry, source), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x00u, offsetof(struct packed_block_entry, end), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct packed_block_entry, destination), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member palette_cycle_record_members[] =
{
	{ 0x00u, offsetof(struct palette_cycle_record, delay), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x02u, offsetof(struct palette_cycle_record, frames_left), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct palette_cycle_record, palette_list), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_palette_cycle_step },
	{ 0x08u, offsetof(struct palette_cycle_record, step_frames), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member palette_cycle_step_members[] =
{
	{ 0x00u, offsetof(struct palette_cycle_step, palettes), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x00u, offsetof(struct palette_cycle_step, bytes_back), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member palette_fade_entry_members[] =
{
	{ 0x00u, offsetof(struct palette_fade_entry, from), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct palette_fade_entry, to), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x08u, offsetof(struct palette_fade_entry, palette_offset), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x0Au, offsetof(struct palette_fade_entry, blocks), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
	{ 0x0Bu, offsetof(struct palette_fade_entry, period), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member palette_fade_list_members[] =
{
	{ 0x00u, offsetof(struct palette_fade_list, length), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct palette_fade_list, fades), ROM_MEMBER_RECORDS_AFTER, 4u, 0u, ROM_RECORD_palette_fade_entry },
};

static const rom_record_member race_background_layer_setup_members[] =
{
	{ 0x00u, offsetof(struct race_background_layer_setup, scroll_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct race_background_layer_setup, scroll_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x08u, offsetof(struct race_background_layer_setup, tile_bank_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x0Cu, offsetof(struct race_background_layer_setup, page_word_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x10u, offsetof(struct race_background_layer_setup, mixer_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member radio_song_members[] =
{
	{ 0x00u, offsetof(struct radio_song, title), ROM_MEMBER_LINK_24, 4u, 1u, ROM_RECORD_song_title_record },
	{ 0x00u, offsetof(struct radio_song, sound), ROM_MEMBER_TOP_BYTE, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member ranking_background_registers_members[] =
{
	{ 0x00u, offsetof(struct ranking_background_registers, tile_bank_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct ranking_background_registers, pages_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x08u, offsetof(struct ranking_background_registers, scroll_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x0Cu, offsetof(struct ranking_background_registers, scroll_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x10u, offsetof(struct ranking_background_registers, zoom_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x14u, offsetof(struct ranking_background_registers, zoom_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x18u, offsetof(struct ranking_background_registers, zoom_center_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x1Cu, offsetof(struct ranking_background_registers, zoom_center_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x20u, offsetof(struct ranking_background_registers, cleared_scroll_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x24u, offsetof(struct ranking_background_registers, cleared_scroll_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x28u, offsetof(struct ranking_background_registers, second_scroll_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x2Cu, offsetof(struct ranking_background_registers, second_scroll_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member remark_routines_members[] =
{
	{ 0x00u, 0u, ROM_MEMBER_FUNCTION, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member road_object_stream_entry_members[] =
{
	{ 0x00u, offsetof(struct road_object_stream_entry, position), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x02u, offsetof(struct road_object_stream_entry, command), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member road_object_stream_entry_object_members[] =
{
	{ 0x04u, offsetof(struct road_object_stream_entry, handler), ROM_MEMBER_FUNCTION, 4u, 1u, ROM_RECORD_NONE },
	{ 0x08u, offsetof(struct road_object_stream_entry, record), ROM_MEMBER_OBJECT_LINK, 4u, 1u, 0x04u, offsetof(struct object, parameter) },
	{ 0x08u, offsetof(struct road_object_stream_entry, parameter), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member road_object_stream_entry_branches_members[] =
{
	{ 0x00u, offsetof(struct road_object_stream_entry, branch_streams), ROM_MEMBER_LINK, 4u, 2u, ROM_RECORD_road_object_stream_entry },
};

static const rom_record_case road_object_stream_entry_cases[] =
{
	{ 0, 0, 0xCu, ROM_NEXT_RECORD, 0u, road_object_stream_entry_object_members, 3u },    /* object */
	{ 1, 1, 0x4u, ROM_NEXT_NONE, 0u, NULL, 0u },    /* stage_end */
	{ 2, 2, 0x4u, ROM_NEXT_NONE, 0u, NULL, 0u },    /* end */
	{ 3, 3, 0x4u, ROM_NEXT_CASE, 4u, NULL, 0u },    /* fork */
	{ 1, 0, 0x8u, ROM_NEXT_NONE, 0u, road_object_stream_entry_branches_members, 1u },    /* branches */
};

static const rom_record_variants road_object_stream_entry_variants =
{
	0x02u, 2u, 0, offsetof(struct road_object_stream_entry, next), road_object_stream_entry_cases, 5u
};

static const rom_record_member road_palette_record_members[] =
{
	{ 0x00u, offsetof(struct road_palette_record, road_fades), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_palette_fade_list },
	{ 0x04u, offsetof(struct road_palette_record, fades), ROM_MEMBER_RECORDS_AFTER, 4u, 0u, ROM_RECORD_palette_fade_list },
};

static const rom_record_member road_surface_layer_setup_members[] =
{
	{ 0x00u, offsetof(struct road_surface_layer_setup, video_mask), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x02u, offsetof(struct road_surface_layer_setup, video_bits), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct road_surface_layer_setup, scroll_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x08u, offsetof(struct road_surface_layer_setup, scroll_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x0Cu, offsetof(struct road_surface_layer_setup, tile_bank_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x10u, offsetof(struct road_surface_layer_setup, page_register), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x14u, offsetof(struct road_surface_layer_setup, mixer_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x18u, offsetof(struct road_surface_layer_setup, line_scroll_table), ROM_MEMBER_BOARD, 4u, 1u, ROM_RECORD_NONE, 0u, 0u, 0u, 0u, 0x0031C000u, 0x0031DFFEu },
	{ 0x1Cu, offsetof(struct road_surface_layer_setup, line_select_table), ROM_MEMBER_BOARD, 4u, 1u, ROM_RECORD_NONE, 0u, 0u, 0u, 0u, 0x0031C000u, 0x0031DFFEu },
};

static const rom_record_member route_map_registers_members[] =
{
	{ 0x00u, offsetof(struct route_map_registers, pages_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct route_map_registers, scroll_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x08u, offsetof(struct route_map_registers, scroll_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x0Cu, offsetof(struct route_map_registers, zoom_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x10u, offsetof(struct route_map_registers, zoom_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x14u, offsetof(struct route_map_registers, zoom_center_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x18u, offsetof(struct route_map_registers, zoom_center_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x1Cu, offsetof(struct route_map_registers, register_scroll_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x20u, offsetof(struct route_map_registers, register_scroll_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x24u, offsetof(struct route_map_registers, tile_bank_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x28u, offsetof(struct route_map_registers, second_pages_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x2Cu, offsetof(struct route_map_registers, second_scroll_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x30u, offsetof(struct route_map_registers, second_scroll_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x34u, offsetof(struct route_map_registers, second_register_scroll_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x38u, offsetof(struct route_map_registers, second_register_scroll_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x3Cu, offsetof(struct route_map_registers, second_tile_bank_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member screen_hardware_members[] =
{
	{ 0x00u, offsetof(struct screen_hardware, sprite_screen_bit), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x02u, offsetof(struct screen_hardware, palette_ram), ROM_MEMBER_DEVICE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x06u, offsetof(struct screen_hardware, mixer), ROM_MEMBER_DEVICE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x0Au, offsetof(struct screen_hardware, io_chip), ROM_MEMBER_DEVICE, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member screen_view_default_members[] =
{
	{ 0x00u, offsetof(struct screen_view_default, draw_distances), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct screen_view_default, eye_distance), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x06u, offsetof(struct screen_view_default, sprite_origin_x), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x08u, offsetof(struct screen_view_default, sprite_origin_y), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x0Au, offsetof(struct screen_view_default, view_pitch_bases), ROM_MEMBER_VALUE, 2u, 8u, ROM_RECORD_NONE },
};

static const rom_record_member song_title_record_members[] =
{
	{ 0x00u, offsetof(struct song_title_record, x), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x02u, offsetof(struct song_title_record, text), ROM_MEMBER_RECORDS_AFTER, 4u, 0u, ROM_RECORD_NONE },
};

static const rom_record_member sprite_animation_members[] =
{
	{ 0x00u, offsetof(struct sprite_animation, frame_time), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct sprite_animation, frames), ROM_MEMBER_LINKS_AFTER, 4u, 0u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct sprite_animation, frame_orders), ROM_MEMBER_WORDS_AFTER, 4u, 0u, ROM_RECORD_NONE },
};

static const rom_record_member stage_road_palette_record_members[] =
{
	{ 0x00u, offsetof(struct stage_road_palette_record, road_fades), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_palette_fade_list },
	{ 0x04u, offsetof(struct stage_road_palette_record, palettes), ROM_MEMBER_RECORDS_AFTER, 4u, 0u, ROM_RECORD_NONE },
};

static const rom_record_member stage_roadside_surfaces_members[] =
{
	{ 0x00u, offsetof(struct stage_roadside_surfaces, first), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct stage_roadside_surfaces, second), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member sunset_fade_record_members[] =
{
	{ 0x00u, offsetof(struct sunset_fade_record, delay), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct sunset_fade_record, fade_list), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_palette_fade_list },
};

static const rom_record_member test_mode_text_line_members[] =
{
	{ 0x00u, offsetof(struct test_mode_text_line, cell), ROM_MEMBER_BOARD, 2u, 1u, ROM_RECORD_NONE, 0u, 0x00310000u },
	{ 0x02u, offsetof(struct test_mode_text_line, next), ROM_MEMBER_NEXT, 4u, 1u, ROM_RECORD_test_mode_text_line },
};

static const rom_record_member text_layer_record_members[] =
{
	{ 0x00u, offsetof(struct text_layer_record, cell), ROM_MEMBER_BOARD, 2u, 1u, ROM_RECORD_NONE, 0u, 0x00310000u, 0u, 0xFFFFu, 0xF000u, 0xFEFEu },
	{ 0x02u, offsetof(struct text_layer_record, attribute), ROM_MEMBER_VALUE, 1u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member time_digit_step_members[] =
{
	{ 0x00u, offsetof(struct time_digit_step, divisor), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct time_digit_step, cell_step), ROM_MEMBER_BOARD_STEP, 4u, 1u, ROM_RECORD_NONE, 0u, 0u, 2u },
};

static const rom_record_member title_screen_layer_setup_members[] =
{
	{ 0x00u, offsetof(struct title_screen_layer_setup, tile_bank_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct title_screen_layer_setup, pages_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x08u, offsetof(struct title_screen_layer_setup, scroll_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x0Cu, offsetof(struct title_screen_layer_setup, scroll_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x10u, offsetof(struct title_screen_layer_setup, second_tile_bank_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x14u, offsetof(struct title_screen_layer_setup, second_pages_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x18u, offsetof(struct title_screen_layer_setup, second_scroll_x_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x1Cu, offsetof(struct title_screen_layer_setup, second_scroll_y_address), ROM_MEMBER_STATE_LINK, 4u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member traffic_line_record_members[] =
{
	{ 0x00u, offsetof(struct traffic_line_record, spacing), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct traffic_line_record, followers), ROM_MEMBER_LINKS_CLOSED, 4u, 0u, ROM_RECORD_traffic_record },
};

static const rom_record_member traffic_record_members[] =
{
	{ 0x00u, offsetof(struct traffic_record, sprite), ROM_MEMBER_LINK, 4u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct traffic_record, side), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x06u, offsetof(struct traffic_record, x_offset), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x08u, offsetof(struct traffic_record, speed), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
};

static const rom_record_member traffic_spawn_entry_members[] =
{
	{ 0x00u, offsetof(struct traffic_spawn_entry, position), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x02u, offsetof(struct traffic_spawn_entry, level), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct traffic_spawn_entry, handler), ROM_MEMBER_FUNCTION, 4u, 1u, ROM_RECORD_NONE },
	{ 0x08u, offsetof(struct traffic_spawn_entry, stop_distance), ROM_MEMBER_VALUE, 4u, 1u, ROM_RECORD_NONE },
	{ 0x0Cu, offsetof(struct traffic_spawn_entry, record), ROM_MEMBER_OBJECT_LINK, 4u, 1u, 0x04u, offsetof(struct object, parameter) },
};

static const rom_record_member turntable_scenery_group_members[] =
{
	{ 0x00u, offsetof(struct turntable_scenery_group, animation), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x02u, offsetof(struct turntable_scenery_group, palette), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x04u, offsetof(struct turntable_scenery_group, size), ROM_MEMBER_VALUE, 2u, 1u, ROM_RECORD_NONE },
	{ 0x06u, offsetof(struct turntable_scenery_group, item_list), ROM_MEMBER_LINK_SELF, 2u, 1u, ROM_RECORD_NONE },
};

const rom_record_kind game_record_kinds[ROM_RECORD_COUNT] =
{
	[ROM_RECORD_aurora_record] = { "aurora_record", 0x8u, sizeof(struct aurora_record), aurora_record_members, 4u, NULL },
	[ROM_RECORD_background_registers] = { "background_registers", 0x30u, sizeof(struct background_registers), background_registers_members, 12u, NULL },
	[ROM_RECORD_background_setup] = { "background_setup", 0x14u, sizeof(struct background_setup), background_setup_members, 8u, NULL },
	[ROM_RECORD_car_handling] = { "car_handling", 0x28u, sizeof(struct car_handling), car_handling_members, 9u, NULL },
	[ROM_RECORD_car_select_tilemap_setup] = { "car_select_tilemap_setup", 0x20u, sizeof(struct car_select_tilemap_setup), car_select_tilemap_setup_members, 8u, NULL },
	[ROM_RECORD_course_entry] = { "course_entry", 0x2u, sizeof(struct course_entry), course_entry_members, 1u, &course_entry_variants },
	[ROM_RECORD_demo_caption_cue] = { "demo_caption_cue", 0x8u, sizeof(struct demo_caption_cue), demo_caption_cue_members, 2u, NULL },
	[ROM_RECORD_dj_message] = { "dj_message", 0x4u, sizeof(struct dj_message), dj_message_members, 2u, NULL },
	[ROM_RECORD_flashing_scenery_record] = { "flashing_scenery_record", 0x1Au, sizeof(struct flashing_scenery_record), flashing_scenery_record_members, 14u, NULL },
	[ROM_RECORD_object_list_pair] = { "object_list_pair", 0x8u, sizeof(struct object_list_pair), object_list_pair_members, 2u, NULL },
	[ROM_RECORD_object_start_list] = { "object_start_list", 0x4u, sizeof(struct object_start_list), object_start_list_members, 2u, NULL },
	[ROM_RECORD_output_test_output] = { "output_test_output", 0x4u, sizeof(struct output_test_output), output_test_output_members, 3u, NULL },
	[ROM_RECORD_packed_block_entry] = { "packed_block_entry", 0x8u, sizeof(struct packed_block_entry), packed_block_entry_members, 3u, NULL },
	[ROM_RECORD_palette_cycle_record] = { "palette_cycle_record", 0xCu, sizeof(struct palette_cycle_record), palette_cycle_record_members, 4u, NULL },
	[ROM_RECORD_palette_cycle_step] = { "palette_cycle_step", 0x4u, sizeof(struct palette_cycle_step), palette_cycle_step_members, 2u, NULL },
	[ROM_RECORD_palette_fade_entry] = { "palette_fade_entry", 0xCu, sizeof(struct palette_fade_entry), palette_fade_entry_members, 5u, NULL },
	[ROM_RECORD_palette_fade_list] = { "palette_fade_list", 0x4u, sizeof(struct palette_fade_list), palette_fade_list_members, 2u, NULL },
	[ROM_RECORD_race_background_layer_setup] = { "race_background_layer_setup", 0x14u, sizeof(struct race_background_layer_setup), race_background_layer_setup_members, 5u, NULL },
	[ROM_RECORD_radio_song] = { "radio_song", 0x4u, sizeof(struct radio_song), radio_song_members, 2u, NULL },
	[ROM_RECORD_ranking_background_registers] = { "ranking_background_registers", 0x30u, sizeof(struct ranking_background_registers), ranking_background_registers_members, 12u, NULL },
	[ROM_RECORD_remark_routines] = { "remark_routines", 0x4u, sizeof(uint32_t), remark_routines_members, 1u, NULL },
	[ROM_RECORD_road_object_stream_entry] = { "road_object_stream_entry", 0x4u, sizeof(struct road_object_stream_entry), road_object_stream_entry_members, 2u, &road_object_stream_entry_variants },
	[ROM_RECORD_road_palette_record] = { "road_palette_record", 0x4u, sizeof(struct road_palette_record), road_palette_record_members, 2u, NULL },
	[ROM_RECORD_road_surface_layer_setup] = { "road_surface_layer_setup", 0x20u, sizeof(struct road_surface_layer_setup), road_surface_layer_setup_members, 9u, NULL },
	[ROM_RECORD_route_map_registers] = { "route_map_registers", 0x40u, sizeof(struct route_map_registers), route_map_registers_members, 16u, NULL },
	[ROM_RECORD_screen_hardware] = { "screen_hardware", 0x10u, sizeof(struct screen_hardware), screen_hardware_members, 4u, NULL },
	[ROM_RECORD_screen_view_default] = { "screen_view_default", 0x1Au, sizeof(struct screen_view_default), screen_view_default_members, 5u, NULL },
	[ROM_RECORD_song_title_record] = { "song_title_record", 0x2u, sizeof(struct song_title_record), song_title_record_members, 2u, NULL },
	[ROM_RECORD_sprite_animation] = { "sprite_animation", 0x4u, sizeof(struct sprite_animation), sprite_animation_members, 3u, NULL },
	[ROM_RECORD_stage_road_palette_record] = { "stage_road_palette_record", 0x4u, sizeof(struct stage_road_palette_record), stage_road_palette_record_members, 2u, NULL },
	[ROM_RECORD_stage_roadside_surfaces] = { "stage_roadside_surfaces", 0x8u, sizeof(struct stage_roadside_surfaces), stage_roadside_surfaces_members, 2u, NULL },
	[ROM_RECORD_sunset_fade_record] = { "sunset_fade_record", 0x8u, sizeof(struct sunset_fade_record), sunset_fade_record_members, 2u, NULL },
	[ROM_RECORD_test_mode_text_line] = { "test_mode_text_line", 0x2u, sizeof(struct test_mode_text_line), test_mode_text_line_members, 2u, NULL, 1u },
	[ROM_RECORD_text_layer_record] = { "text_layer_record", 0x3u, sizeof(struct text_layer_record), text_layer_record_members, 2u, NULL, 1u },
	[ROM_RECORD_time_digit_step] = { "time_digit_step", 0x8u, sizeof(struct time_digit_step), time_digit_step_members, 2u, NULL },
	[ROM_RECORD_title_screen_layer_setup] = { "title_screen_layer_setup", 0x20u, sizeof(struct title_screen_layer_setup), title_screen_layer_setup_members, 8u, NULL },
	[ROM_RECORD_traffic_line_record] = { "traffic_line_record", 0x4u, sizeof(struct traffic_line_record), traffic_line_record_members, 2u, NULL },
	[ROM_RECORD_traffic_record] = { "traffic_record", 0xAu, sizeof(struct traffic_record), traffic_record_members, 4u, NULL },
	[ROM_RECORD_traffic_spawn_entry] = { "traffic_spawn_entry", 0x10u, sizeof(struct traffic_spawn_entry), traffic_spawn_entry_members, 5u, NULL },
	[ROM_RECORD_turntable_scenery_group] = { "turntable_scenery_group", 0x8u, sizeof(struct turntable_scenery_group), turntable_scenery_group_members, 4u, NULL },
};

const size_t game_record_kind_count = ROM_RECORD_COUNT;

/* the tables of records of those kinds (table NAME KIND): the loader sets their pointers to the
   native records */
const game_record_table game_record_tables[] =
{
	{ &car_presentation_backgrounds_data, ROM_RECORD_background_setup },
	{ &ranking_background_register_sets_data, ROM_RECORD_ranking_background_registers },
	{ &name_entry_backgrounds_data, ROM_RECORD_background_setup },
	{ &meaning_of_the_light_title_data, ROM_RECORD_song_title_record },
	{ &route_map_register_sets_data, ROM_RECORD_route_map_registers },
	{ &route_map_backgrounds_data, ROM_RECORD_background_setup },
	{ &car_select_tilemap_setups_data, ROM_RECORD_car_select_tilemap_setup },
	{ &entry_countdown_backgrounds_data, ROM_RECORD_background_setup },
	{ &turntable_scenery_groups_data, ROM_RECORD_turntable_scenery_group },
	{ &mega_driver_title_data, ROM_RECORD_song_title_record },
	{ &stage_roadside_surface_lists_data, ROM_RECORD_stage_roadside_surfaces },
	{ &dream_flying_song_title_data, ROM_RECORD_song_title_record },
	{ &network_check_text_data, ROM_RECORD_text_layer_record },
	{ &communication_success_text_data, ROM_RECORD_text_layer_record },
	{ &machine_id_text_data, ROM_RECORD_text_layer_record },
	{ &communication_failed_text_data, ROM_RECORD_text_layer_record },
	{ &stand_alone_machine_text_data, ROM_RECORD_text_layer_record },
	{ &master_machine_text_data, ROM_RECORD_text_layer_record },
	{ &slave_machine_text_data, ROM_RECORD_text_layer_record },
	{ &isdn_machine_text_data, ROM_RECORD_text_layer_record },
	{ &network_check_master_text_data, ROM_RECORD_text_layer_record },
	{ &network_check_slave_text_data, ROM_RECORD_text_layer_record },
	{ &network_check_isdn_text_data, ROM_RECORD_text_layer_record },
	{ &board_check_text_data, ROM_RECORD_text_layer_record },
	{ &wait_text_data, ROM_RECORD_text_layer_record },
	{ &check_network_status_text_data, ROM_RECORD_text_layer_record },
	{ &check_trans_end_text_data, ROM_RECORD_text_layer_record },
	{ &network_error_text_data, ROM_RECORD_text_layer_record },
	{ &connection_error_texts_data, ROM_RECORD_text_layer_record },
	{ &communication_board_error_texts_data, ROM_RECORD_text_layer_record },
	{ &communication_time_out_texts_data, ROM_RECORD_text_layer_record },
	{ &screen_view_defaults_data, ROM_RECORD_screen_view_default },
	{ &unfinished_ending_actors_data, ROM_RECORD_object_list_pair },
	{ &road_surface_layer_setups_data, ROM_RECORD_road_surface_layer_setup },
	{ &race_background_layer_setups_data, ROM_RECORD_race_background_layer_setup },
	{ &radio_songs_data, ROM_RECORD_radio_song },
	{ &radio_station_title_data, ROM_RECORD_song_title_record },
	{ &dj_messages_data, ROM_RECORD_dj_message },
	{ &title_screen_layer_setups_data, ROM_RECORD_title_screen_layer_setup },
	{ &title_background_setups_data, ROM_RECORD_background_setup },
	{ &timeline_1AFC0_data, ROM_RECORD_demo_caption_cue },
	{ &test_mode_menu_text_data, ROM_RECORD_test_mode_text_line },
	{ &test_mode_write_count_text_data, ROM_RECORD_test_mode_text_line },
	{ &memory_test_page_text_data, ROM_RECORD_test_mode_text_line },
	{ &volume_adjustment_page_text_data, ROM_RECORD_test_mode_text_line },
	{ &volume_adjustment_controls_text_data, ROM_RECORD_test_mode_text_line },
	{ &volume_adjusting_text_data, ROM_RECORD_test_mode_text_line },
	{ &volume_adjustment_bars_text_data, ROM_RECORD_test_mode_text_line },
	{ &input_test_page_text_data, ROM_RECORD_test_mode_text_line },
	{ &input_test_bars_text_data, ROM_RECORD_test_mode_text_line },
	{ &output_test_page_text_data, ROM_RECORD_test_mode_text_line },
	{ &output_test_outputs_data, ROM_RECORD_output_test_output },
	{ &sound_test_page_text_data, ROM_RECORD_test_mode_text_line },
	{ &crt_test_first_page_text_data, ROM_RECORD_test_mode_text_line },
	{ &crt_test_second_page_text_data, ROM_RECORD_test_mode_text_line },
	{ &game_assignments_page_text_data, ROM_RECORD_test_mode_text_line },
	{ &coin_assignments_page_text_data, ROM_RECORD_test_mode_text_line },
	{ &coin_manual_page_text_data, ROM_RECORD_test_mode_text_line },
	{ &no_bonus_adder_text_data, ROM_RECORD_test_mode_text_line },
	{ &bonus_free_play_text_data, ROM_RECORD_test_mode_text_line },
	{ &bonus_adder_text_data, ROM_RECORD_test_mode_text_line },
	{ &network_assignments_page_text_data, ROM_RECORD_test_mode_text_line },
	{ &time_digit_steps_data, ROM_RECORD_time_digit_step },
	{ &bookkeeping_first_page_text_data, ROM_RECORD_test_mode_text_line },
	{ &bookkeeping_second_page_text_data, ROM_RECORD_test_mode_text_line },
	{ &backup_data_clear_page_text_data, ROM_RECORD_test_mode_text_line },
	{ &backup_data_clear_completed_text_data, ROM_RECORD_test_mode_text_line },
	{ &eeprom_caution_text_data, ROM_RECORD_test_mode_text_line },
	{ &test_mode_instructions_text_data, ROM_RECORD_test_mode_text_line },
	{ &exit_prompt_text_data, ROM_RECORD_test_mode_text_line },
	{ &continue_prompt_text_data, ROM_RECORD_test_mode_text_line },
	{ &entry_countdown_palette_fades_data, ROM_RECORD_palette_fade_list },
	{ &name_entry_palette_fades_data, ROM_RECORD_palette_fade_list },
};

const size_t game_record_table_count = 73;

/* those of them that hold the low halves of the addresses of values of an array of the board's areas, which
   the loader makes arrays of pointers to those values of (memory.BOARD_LINK_TABLES: the page's high half) */
const game_board_link_table game_board_link_tables[] =
{
	{ &test_mode_menu_cursor_cells_data, 0x00310000u },
	{ &memory_test_result_cells_data, 0x00310000u },
	{ &volume_adjustment_cursor_cells_data, 0x00310000u },
	{ &volume_adjustment_cancel_cell_data, 0x00310000u },
	{ &volume_adjustment_bar_cells_data, 0x00310000u },
	{ &input_test_bar_cells_data, 0x00310000u },
	{ &output_test_cursor_cells_data, 0x00310000u },
	{ &output_test_exit_cell_data, 0x00310000u },
	{ &sound_test_cursor_cells_data, 0x00310000u },
	{ &sound_test_exit_cell_data, 0x00310000u },
	{ &game_assignments_cursor_cells_data, 0x00310000u },
	{ &game_assignments_exit_cell_data, 0x00310000u },
	{ &coin_assignments_cursor_cells_data, 0x00310000u },
	{ &coin_manual_cursor_cells_data, 0x00310000u },
	{ &coin_manual_exit_cell_data, 0x00310000u },
	{ &network_assignments_cursor_cells_data, 0x00310000u },
	{ &network_assignments_exit_cell_data, 0x00310000u },
	{ &backup_data_clear_cursor_cells_data, 0x00310000u },
	{ &backup_data_clear_no_cell_data, 0x00310000u },
};

const size_t game_board_link_table_count = 19;

/* those of them that hold the addresses of the board's devices, which the loader makes arrays of
   their places of (memory.DEVICE_FIELDS: DEVICE_PLACE, 0 as it is) */
const void **const game_device_tables[] =
{
	&route_map_sea_colour_addresses_data,
};

const size_t game_device_table_count = 1;

/* the code at the reset vector */
void game_entry(void)
{
	reset();
}
