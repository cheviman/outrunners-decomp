/**
 *    Name:        world.c
 *    Description: what the C keeps in the host's memory beside the game's state: struct world's host parts, their accessors and clears, and the records' halfwords as the program reads them
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    21-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the game's V70 program decompiled into C by
 *    tools/decompile.py, with the names of symbols.txt.
 */
#include "game.h"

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

/* the host part of a struct palette_upload of the state's arrays (host_of): in struct world, by its place */
struct palette_upload_host *palette_upload_host(const struct palette_upload *palette_upload)
{
	if (palette_upload >= game->screen_1.palette_uploads && palette_upload < game->screen_1.palette_uploads + 0x7F)
		return &world->screen_1_palette_uploads[palette_upload - game->screen_1.palette_uploads];
	if (palette_upload >= game->screen_2.palette_uploads && palette_upload < game->screen_2.palette_uploads + 0x7F)
		return &world->screen_2_palette_uploads[palette_upload - game->screen_2.palette_uploads];
	host_outside(palette_upload);
}

/* the host part of a struct unpack_request of the state's arrays (host_of): in struct world, by its place */
struct unpack_request_host *unpack_request_host(const struct unpack_request *unpack_request)
{
	if (unpack_request >= game->screen_1.unpack_queue && unpack_request < game->screen_1.unpack_queue + 0x40)
		return &world->screen_1_unpack_queue[unpack_request - game->screen_1.unpack_queue];
	if (unpack_request >= game->screen_2.unpack_queue && unpack_request < game->screen_2.unpack_queue + 0x40)
		return &world->screen_2_unpack_queue[unpack_request - game->screen_2.unpack_queue];
	host_outside(unpack_request);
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

/* the host part of a struct depth_list of the state's (host_of): its struct depth_list_host in struct world, by its place */
struct depth_list_host *depth_list_host(const struct depth_list *depth_list)
{
	if (depth_list >= game->screen_1.depth_layers && depth_list < game->screen_1.depth_layers + 0x201)
		return &world->screen_1.depth_layers[depth_list - game->screen_1.depth_layers];
	if (depth_list >= game->screen_2.depth_layers && depth_list < game->screen_2.depth_layers + 0x201)
		return &world->screen_2.depth_layers[depth_list - game->screen_2.depth_layers];
	host_outside(depth_list);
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

/* the host part of a struct car of the state's (host_of): its struct car_host in struct world, by its place */
struct car_host *car_host(const struct car *car)
{
	if (car == &game->screen_1.car)
		return &world->screen_1_car;
	if (car == &game->screen_2.car)
		return &world->screen_2_car;
	host_outside(car);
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

/* the host part of a struct screen of the state's (host_of): its struct screen_host in struct world, by its place */
struct screen_host *screen_host(const struct screen *screen)
{
	if (screen == &game->screen_1)
		return &world->screen_1;
	if (screen == &game->screen_2)
		return &world->screen_2;
	host_outside(screen);
}

/* the game's variables the C keeps in the host's memory (struct world), the runtime's one world's */
static struct world first_world;
struct world *world = &first_world;

/* cleared with the work RAM */
void world_clear(void)
{
	memset(world, 0, sizeof *world);
}

/* struct world for the state's hash (runtime/src/game.c): its variables by value, each one's place, the
   width of one value and how many; from world_links_start on, its host parts (memory.NATIVE_STATE_HASH) */
const struct world_value world_values[] =
{
	{ offsetof(struct world, waiting_task_stack), 4, 1 },
	{ offsetof(struct world, vblanks_since_start), 2, 1 },
	{ offsetof(struct world, debug_timer_rounds), 1, 1 },
	{ offsetof(struct world, sprite_list_buffers), 2, 1 },
	{ offsetof(struct world, sprite_lists_set_up), 1, 1 },
	{ offsetof(struct world, single_task), 1, 1 },
	{ offsetof(struct world, game_frame_count), 1, 1 },
	{ offsetof(struct world, send_video_registers), 1, 1 },
	{ offsetof(struct world, task_swapping), 1, 1 },
	{ offsetof(struct world, second_task_waiting), 1, 1 },
	{ offsetof(struct world, timer_interrupts_left), 1, 1 },
	{ offsetof(struct world, vblank_counter), 1, 1 },
	{ offsetof(struct world, cleared_on_race_over), 1, 1 },
	{ offsetof(struct world, car_numbers), 1, 8 },
	{ offsetof(struct world, link_wait_frames_start), 2, 1 },
	{ offsetof(struct world, total_time_count), 2, 1 },
	{ offsetof(struct world, player_count), 1, 1 },
	{ offsetof(struct world, link_off), 1, 1 },
	{ offsetof(struct world, link_failed), 1, 1 },
	{ offsetof(struct world, link_wait_frames), 2, 1 },
	{ offsetof(struct world, network_check_blink_counter), 2, 1 },
	{ offsetof(struct world, isdn_players_this_side), 1, 1 },
	{ offsetof(struct world, isdn_players_other_side), 1, 1 },
	{ offsetof(struct world, link_wait_count), 4, 1 },
	{ offsetof(struct world, chute_entry_offset), 1, 1 },
	{ offsetof(struct world, wheel_motor), 1, 2 },
	{ offsetof(struct world, switches), 1, 1 },
	{ offsetof(struct world, previous_switches), 1, 1 },
	{ offsetof(struct world, switches_pressed), 1, 1 },
	{ offsetof(struct world, switches_released), 1, 1 },
	{ offsetof(struct world, second_io_chip_port_f), 1, 1 },
	{ offsetof(struct world, seat_1_player), 1, 1 },
	{ offsetof(struct world, seat_2_player), 1, 1 },
	{ offsetof(struct world, lcd_send_buffer_1), 1, 16 },
	{ offsetof(struct world, lcd_send_buffer_2), 1, 16 },
	{ offsetof(struct world, lcd_restart_frames), 2, 1 },
	{ offsetof(struct world, lcd_send_step), 1, 1 },
	{ offsetof(struct world, lcd_busy), 1, 1 },
	{ offsetof(struct world, lcd_init_step), 1, 1 },
	{ offsetof(struct world, test_mode_on), 1, 1 },
	{ offsetof(struct world, test_mode_flags), 1, 1 },
	{ offsetof(struct world, test_mode_cursor), 1, 1 },
	{ offsetof(struct world, test_mode_page_cursor), 1, 1 },
	{ offsetof(struct world, test_mode_routine), 4, 1 },
	{ offsetof(struct world, test_mode_buttons), 1, 1 },
	{ offsetof(struct world, test_mode_buttons_previous), 1, 1 },
	{ offsetof(struct world, test_mode_buttons_pressed), 1, 1 },
	{ offsetof(struct world, test_mode_buttons_released), 1, 1 },
	{ offsetof(struct world, test_mode_blink_timer), 1, 1 },
	{ offsetof(struct world, sound_test_number_a), 1, 1 },
	{ offsetof(struct world, sound_test_number_b), 1, 1 },
	{ offsetof(struct world, test_mode_sound_queue_write), 1, 1 },
	{ offsetof(struct world, test_mode_sound_queue_read), 1, 1 },
	{ offsetof(struct world, test_mode_sound_queue), 2, 16 },
	{ offsetof(struct world, test_mode_privilege_mode), 1, 1 },
};
const size_t world_values_count = 55;
const size_t world_links_start = (offsetof(struct world, test_mode_privilege_mode) + sizeof ((struct world *)0)->test_mode_privilege_mode + sizeof (void *) - 1) / sizeof (void *) * sizeof (void *);
const size_t world_size = sizeof (struct world);

/* the host's variables and host parts whose bytes in struct game code cleared (memory.HOST_WRITES): each
   one that [low, high) covers whole cleared, one it covers in part the program's stop */
static bool host_covered(uintptr_t low, uintptr_t high, const void *place, size_t bytes)
{
	const uintptr_t start = (uintptr_t)place;

	if (start + bytes <= low || start >= high)
		return false;
	if (start < low || start + bytes > high)
		host_cleared_in_part(place);
	return true;
}

/* host_clear's for a struct car: what of its host part 'host' goes with the record's bytes that [low, high) clears
   (a part of the host's that only some of them are of, the program's stop) */
static void car_host_clear(uintptr_t low, uintptr_t high, const struct car *record, struct car_host *host)
{
	if ((uintptr_t)record + sizeof *record <= low || (uintptr_t)record >= high)
		return;
	if (low <= (uintptr_t)record && (uintptr_t)(record + 1) <= high)
	{
		memset(host, 0, sizeof *host);
		return;
	}
	if (host_covered(low, high, &record->object, sizeof record->object))
		memset(&host->object, 0, sizeof host->object);
	if (host_covered(low, high, &record->window_record, sizeof record->window_record))
		memset(&host->window_record, 0, sizeof host->window_record);
	if (host_covered(low, high, &record->torque_curves, sizeof record->torque_curves))
		memset(&host->torque_curves, 0, sizeof host->torque_curves);
	if (host_covered(low, high, &record->gear_ratios, sizeof record->gear_ratios))
		memset(&host->gear_ratios, 0, sizeof host->gear_ratios);
	if (host_covered(low, high, &record->handling, sizeof record->handling))
		memset(&host->handling, 0, sizeof host->handling);
	if (host_covered(low, high, &record->course_entry, sizeof record->course_entry))
		memset(&host->course_entry, 0, sizeof host->course_entry);
	if (host_covered(low, high, &record->crash_table, sizeof record->crash_table))
		memset(&host->crash_table, 0, sizeof host->crash_table);
	if (host_covered(low, high, &record->surface_entry_1, sizeof record->surface_entry_1))
		memset(&host->surface_entry_1, 0, sizeof host->surface_entry_1);
	if (host_covered(low, high, &record->surface_entry_2, sizeof record->surface_entry_2))
		memset(&host->surface_entry_2, 0, sizeof host->surface_entry_2);
}

/* host_clear's for a struct object_list: what of its host part 'host' goes with the record's bytes that [low, high) clears
   (a part of the host's that only some of them are of, the program's stop) */
static void object_list_host_clear(uintptr_t low, uintptr_t high, const struct object_list *record, struct object_list_host *host)
{
	if ((uintptr_t)record + sizeof *record <= low || (uintptr_t)record >= high)
		return;
	if (low <= (uintptr_t)record && (uintptr_t)(record + 1) <= high)
	{
		memset(host, 0, sizeof *host);
		return;
	}
	for (size_t index = 0; index < 0x7F; index++)
		if (host_covered(low, high, &record->objects[index], sizeof record->objects[index]))
			memset(&host->objects[index], 0, sizeof host->objects[index]);
}

/* host_clear's for a struct object_area: what of its host part 'host' goes with the record's bytes that [low, high) clears
   (a part of the host's that only some of them are of, the program's stop) */
static void object_area_host_clear(uintptr_t low, uintptr_t high, const struct object_area *record, struct object_area_host *host)
{
	if ((uintptr_t)record + sizeof *record <= low || (uintptr_t)record >= high)
		return;
	if (low <= (uintptr_t)record && (uintptr_t)(record + 1) <= high)
	{
		memset(host, 0, sizeof *host);
		return;
	}
	if (host_covered(low, high, &record->frame_list, sizeof record->frame_list))
		memset(&host->frame_list, 0, sizeof host->frame_list);
	if (host_covered(low, high, &record->list_first, sizeof record->list_first))
		memset(&host->list_first, 0, sizeof host->list_first);
	if (host_covered(low, high, &record->next_frame_list, sizeof record->next_frame_list))
		memset(&host->next_frame_list, 0, sizeof host->next_frame_list);
	if (host_covered(low, high, &record->list_end, sizeof record->list_end))
		memset(&host->list_end, 0, sizeof host->list_end);
	for (size_t index = 0; index < 0x2; index++)
		object_list_host_clear(low, high, &record->object_lists[index], &host->object_lists[index]);
}

/* host_clear's for a struct depth_list: what of its host part 'host' goes with the record's bytes that [low, high) clears
   (a part of the host's that only some of them are of, the program's stop) */
static void depth_list_host_clear(uintptr_t low, uintptr_t high, const struct depth_list *record, struct depth_list_host *host)
{
	if ((uintptr_t)record + sizeof *record <= low || (uintptr_t)record >= high)
		return;
	if (low <= (uintptr_t)record && (uintptr_t)(record + 1) <= high)
	{
		memset(host, 0, sizeof *host);
		return;
	}
	if (host_covered(low, high, &record->tail, sizeof record->tail))
		memset(&host->tail, 0, sizeof host->tail);
}

/* host_clear's for a struct car_hit_box: what of its host part 'host' goes with the record's bytes that [low, high) clears
   (a part of the host's that only some of them are of, the program's stop) */
static void car_hit_box_host_clear(uintptr_t low, uintptr_t high, const struct car_hit_box *record, struct car_hit_box_host *host)
{
	if ((uintptr_t)record + sizeof *record <= low || (uintptr_t)record >= high)
		return;
	if (low <= (uintptr_t)record && (uintptr_t)(record + 1) <= high)
	{
		memset(host, 0, sizeof *host);
		return;
	}
	if (host_covered(low, high, &record->racer_record, sizeof record->racer_record))
		memset(&host->racer_record, 0, sizeof host->racer_record);
}

/* host_clear's for a struct screen: what of its host part 'host' goes with the record's bytes that [low, high) clears
   (a part of the host's that only some of them are of, the program's stop) */
static void screen_host_clear(uintptr_t low, uintptr_t high, const struct screen *record, struct screen_host *host)
{
	if ((uintptr_t)record + sizeof *record <= low || (uintptr_t)record >= high)
		return;
	if (low <= (uintptr_t)record && (uintptr_t)(record + 1) <= high)
	{
		memset(host, 0, sizeof *host);
		return;
	}
	if (host_covered(low, high, &record->race_copy, sizeof record->race_copy))
		memset(&host->race_copy, 0, sizeof host->race_copy);
	if (host_covered(low, high, &record->race, sizeof record->race))
		memset(&host->race, 0, sizeof host->race);
	if (host_covered(low, high, &record->leader_record, sizeof record->leader_record))
		memset(&host->leader_record, 0, sizeof host->leader_record);
	if (host_covered(low, high, &record->last_record, sizeof record->last_record))
		memset(&host->last_record, 0, sizeof host->last_record);
	if (host_covered(low, high, &record->ahead_record, sizeof record->ahead_record))
		memset(&host->ahead_record, 0, sizeof host->ahead_record);
	if (host_covered(low, high, &record->behind_record, sizeof record->behind_record))
		memset(&host->behind_record, 0, sizeof host->behind_record);
	if (host_covered(low, high, &record->next_sprite_place, sizeof record->next_sprite_place))
		memset(&host->next_sprite_place, 0, sizeof host->next_sprite_place);
	if (host_covered(low, high, &record->sprite_list_last, sizeof record->sprite_list_last))
		memset(&host->sprite_list_last, 0, sizeof host->sprite_list_last);
	if (host_covered(low, high, &record->sprite_list_limit, sizeof record->sprite_list_limit))
		memset(&host->sprite_list_limit, 0, sizeof host->sprite_list_limit);
	if (host_covered(low, high, &record->shown_view, sizeof record->shown_view))
		memset(&host->shown_view, 0, sizeof host->shown_view);
	if (host_covered(low, high, &record->road_palette_fades, sizeof record->road_palette_fades))
		memset(&host->road_palette_fades, 0, sizeof host->road_palette_fades);
	if (host_covered(low, high, &record->host_record, sizeof record->host_record))
		memset(&host->host_record, 0, sizeof host->host_record);
	if (host_covered(low, high, &record->own_hit_box, sizeof record->own_hit_box))
		memset(&host->own_hit_box, 0, sizeof host->own_hit_box);
	if (host_covered(low, high, &record->unpack_source, sizeof record->unpack_source))
		memset(&host->unpack_source, 0, sizeof host->unpack_source);
	if (host_covered(low, high, &record->dj_mouth_shapes, sizeof record->dj_mouth_shapes))
		memset(&host->dj_mouth_shapes, 0, sizeof host->dj_mouth_shapes);
	if (host_covered(low, high, &record->lcd_scroll_request, sizeof record->lcd_scroll_request))
		memset(&host->lcd_scroll_request, 0, sizeof host->lcd_scroll_request);
	if (host_covered(low, high, &record->lcd_scroll, sizeof record->lcd_scroll))
		memset(&host->lcd_scroll, 0, sizeof host->lcd_scroll);
	if (host_covered(low, high, &record->traffic_racer_list, sizeof record->traffic_racer_list))
		memset(&host->traffic_racer_list, 0, sizeof host->traffic_racer_list);
	for (size_t index = 0; index < 0x201; index++)
		depth_list_host_clear(low, high, &record->depth_layers[index], &host->depth_layers[index]);
	for (size_t index = 0; index < 0x8; index++)
		car_hit_box_host_clear(low, high, &record->car_hit_boxes[index], &host->car_hit_boxes[index]);
	car_hit_box_host_clear(low, high, &record->player_car_hit_box, &host->player_car_hit_box);
}

/* host_clear's for a struct palette_upload: what of its host part 'host' goes with the record's bytes that [low, high) clears
   (a part of the host's that only some of them are of, the program's stop) */
static void palette_upload_host_clear(uintptr_t low, uintptr_t high, const struct palette_upload *record, struct palette_upload_host *host)
{
	if (host_covered(low, high, record, sizeof *record))
		memset(host, 0, sizeof *host);
}

/* host_clear's for a struct unpack_request: what of its host part 'host' goes with the record's bytes that [low, high) clears
   (a part of the host's that only some of them are of, the program's stop) */
static void unpack_request_host_clear(uintptr_t low, uintptr_t high, const struct unpack_request *record, struct unpack_request_host *host)
{
	if (host_covered(low, high, record, sizeof *record))
		memset(host, 0, sizeof *host);
}

/* the host's of [place, place + bytes) of the state's: after a clear of those bytes */
void host_clear(const void *place, size_t bytes)
{
	const uintptr_t low = (uintptr_t)place, high = low + bytes;

	if (host_covered(low, high, &game->object_area_1.spare_object, sizeof game->object_area_1.spare_object))
		memset(&world->object_area_1_spare_object, 0, sizeof world->object_area_1_spare_object);
	for (size_t index = 0; index < 0x7C; index++)
		if (host_covered(low, high, &game->object_area_1.objects[index], sizeof game->object_area_1.objects[index]))
			memset(&world->object_area_1_objects[index], 0, sizeof world->object_area_1_objects[index]);
	if (host_covered(low, high, &game->object_area_2.spare_object, sizeof game->object_area_2.spare_object))
		memset(&world->object_area_2_spare_object, 0, sizeof world->object_area_2_spare_object);
	for (size_t index = 0; index < 0x7C; index++)
		if (host_covered(low, high, &game->object_area_2.objects[index], sizeof game->object_area_2.objects[index]))
			memset(&world->object_area_2_objects[index], 0, sizeof world->object_area_2_objects[index]);
	car_host_clear(low, high, &game->screen_1.car, &world->screen_1_car);
	car_host_clear(low, high, &game->screen_2.car, &world->screen_2_car);
	object_area_host_clear(low, high, &game->object_area_1, &world->object_area_1);
	object_area_host_clear(low, high, &game->object_area_2, &world->object_area_2);
	screen_host_clear(low, high, &game->screen_1, &world->screen_1);
	screen_host_clear(low, high, &game->screen_2, &world->screen_2);
	for (size_t index = 0; index < 0x7F; index++)
		palette_upload_host_clear(low, high, &game->screen_1.palette_uploads[index], &world->screen_1_palette_uploads[index]);
	for (size_t index = 0; index < 0x7F; index++)
		palette_upload_host_clear(low, high, &game->screen_2.palette_uploads[index], &world->screen_2_palette_uploads[index]);
	for (size_t index = 0; index < 0x40; index++)
		unpack_request_host_clear(low, high, &game->screen_1.unpack_queue[index], &world->screen_1_unpack_queue[index]);
	for (size_t index = 0; index < 0x40; index++)
		unpack_request_host_clear(low, high, &game->screen_2.unpack_queue[index], &world->screen_2_unpack_queue[index]);
	if (host_covered(low, high, &game->waiting_task_stack, sizeof game->waiting_task_stack))
		memset(&world->waiting_task_stack, 0, sizeof world->waiting_task_stack);
	if (host_covered(low, high, &game->vblanks_since_start, sizeof game->vblanks_since_start))
		memset(&world->vblanks_since_start, 0, sizeof world->vblanks_since_start);
	if (host_covered(low, high, &game->debug_timer_rounds, sizeof game->debug_timer_rounds))
		memset(&world->debug_timer_rounds, 0, sizeof world->debug_timer_rounds);
	if (host_covered(low, high, &game->sprite_list_buffers, sizeof game->sprite_list_buffers))
		memset(&world->sprite_list_buffers, 0, sizeof world->sprite_list_buffers);
	if (host_covered(low, high, &game->sprite_lists_set_up, sizeof game->sprite_lists_set_up))
		memset(&world->sprite_lists_set_up, 0, sizeof world->sprite_lists_set_up);
	if (host_covered(low, high, &game->single_task, sizeof game->single_task))
		memset(&world->single_task, 0, sizeof world->single_task);
	if (host_covered(low, high, &game->game_frame_count, sizeof game->game_frame_count))
		memset(&world->game_frame_count, 0, sizeof world->game_frame_count);
	if (host_covered(low, high, &game->send_video_registers, sizeof game->send_video_registers))
		memset(&world->send_video_registers, 0, sizeof world->send_video_registers);
	if (host_covered(low, high, &game->task_swapping, sizeof game->task_swapping))
		memset(&world->task_swapping, 0, sizeof world->task_swapping);
	if (host_covered(low, high, &game->second_task_waiting, sizeof game->second_task_waiting))
		memset(&world->second_task_waiting, 0, sizeof world->second_task_waiting);
	if (host_covered(low, high, &game->timer_interrupts_left, sizeof game->timer_interrupts_left))
		memset(&world->timer_interrupts_left, 0, sizeof world->timer_interrupts_left);
	if (host_covered(low, high, &game->vblank_counter, sizeof game->vblank_counter))
		memset(&world->vblank_counter, 0, sizeof world->vblank_counter);
	if (host_covered(low, high, &game->cleared_on_race_over, sizeof game->cleared_on_race_over))
		memset(&world->cleared_on_race_over, 0, sizeof world->cleared_on_race_over);
	if (host_covered(low, high, &game->car_numbers, sizeof game->car_numbers))
		memset(&world->car_numbers, 0, sizeof world->car_numbers);
	if (host_covered(low, high, &game->link_wait_frames_start, sizeof game->link_wait_frames_start))
		memset(&world->link_wait_frames_start, 0, sizeof world->link_wait_frames_start);
	if (host_covered(low, high, &game->total_time_count, sizeof game->total_time_count))
		memset(&world->total_time_count, 0, sizeof world->total_time_count);
	if (host_covered(low, high, &game->player_count, sizeof game->player_count))
		memset(&world->player_count, 0, sizeof world->player_count);
	if (host_covered(low, high, &game->link_off, sizeof game->link_off))
		memset(&world->link_off, 0, sizeof world->link_off);
	if (host_covered(low, high, &game->link_failed, sizeof game->link_failed))
		memset(&world->link_failed, 0, sizeof world->link_failed);
	if (host_covered(low, high, &game->link_wait_frames, sizeof game->link_wait_frames))
		memset(&world->link_wait_frames, 0, sizeof world->link_wait_frames);
	if (host_covered(low, high, &game->network_check_blink_counter, sizeof game->network_check_blink_counter))
		memset(&world->network_check_blink_counter, 0, sizeof world->network_check_blink_counter);
	if (host_covered(low, high, &game->isdn_players_this_side, sizeof game->isdn_players_this_side))
		memset(&world->isdn_players_this_side, 0, sizeof world->isdn_players_this_side);
	if (host_covered(low, high, &game->isdn_players_other_side, sizeof game->isdn_players_other_side))
		memset(&world->isdn_players_other_side, 0, sizeof world->isdn_players_other_side);
	if (host_covered(low, high, &game->link_wait_count, sizeof game->link_wait_count))
		memset(&world->link_wait_count, 0, sizeof world->link_wait_count);
	if (host_covered(low, high, &game->chute_entry_offset, sizeof game->chute_entry_offset))
		memset(&world->chute_entry_offset, 0, sizeof world->chute_entry_offset);
	if (host_covered(low, high, &game->wheel_motor, sizeof game->wheel_motor))
		memset(&world->wheel_motor, 0, sizeof world->wheel_motor);
	if (host_covered(low, high, &game->switches, sizeof game->switches))
		memset(&world->switches, 0, sizeof world->switches);
	if (host_covered(low, high, &game->previous_switches, sizeof game->previous_switches))
		memset(&world->previous_switches, 0, sizeof world->previous_switches);
	if (host_covered(low, high, &game->switches_pressed, sizeof game->switches_pressed))
		memset(&world->switches_pressed, 0, sizeof world->switches_pressed);
	if (host_covered(low, high, &game->switches_released, sizeof game->switches_released))
		memset(&world->switches_released, 0, sizeof world->switches_released);
	if (host_covered(low, high, &game->second_io_chip_port_f, sizeof game->second_io_chip_port_f))
		memset(&world->second_io_chip_port_f, 0, sizeof world->second_io_chip_port_f);
	if (host_covered(low, high, &game->seat_1_player, sizeof game->seat_1_player))
		memset(&world->seat_1_player, 0, sizeof world->seat_1_player);
	if (host_covered(low, high, &game->seat_2_player, sizeof game->seat_2_player))
		memset(&world->seat_2_player, 0, sizeof world->seat_2_player);
	if (host_covered(low, high, &game->lcd_send_buffer_1, sizeof game->lcd_send_buffer_1))
		memset(&world->lcd_send_buffer_1, 0, sizeof world->lcd_send_buffer_1);
	if (host_covered(low, high, &game->lcd_send_buffer_2, sizeof game->lcd_send_buffer_2))
		memset(&world->lcd_send_buffer_2, 0, sizeof world->lcd_send_buffer_2);
	if (host_covered(low, high, &game->lcd_restart_frames, sizeof game->lcd_restart_frames))
		memset(&world->lcd_restart_frames, 0, sizeof world->lcd_restart_frames);
	if (host_covered(low, high, &game->lcd_send_step, sizeof game->lcd_send_step))
		memset(&world->lcd_send_step, 0, sizeof world->lcd_send_step);
	if (host_covered(low, high, &game->lcd_busy, sizeof game->lcd_busy))
		memset(&world->lcd_busy, 0, sizeof world->lcd_busy);
	if (host_covered(low, high, &game->lcd_init_step, sizeof game->lcd_init_step))
		memset(&world->lcd_init_step, 0, sizeof world->lcd_init_step);
	if (host_covered(low, high, &game->test_mode_on, sizeof game->test_mode_on))
		memset(&world->test_mode_on, 0, sizeof world->test_mode_on);
	if (host_covered(low, high, &game->test_mode_flags, sizeof game->test_mode_flags))
		memset(&world->test_mode_flags, 0, sizeof world->test_mode_flags);
	if (host_covered(low, high, &game->test_mode_cursor, sizeof game->test_mode_cursor))
		memset(&world->test_mode_cursor, 0, sizeof world->test_mode_cursor);
	if (host_covered(low, high, &game->test_mode_page_cursor, sizeof game->test_mode_page_cursor))
		memset(&world->test_mode_page_cursor, 0, sizeof world->test_mode_page_cursor);
	if (host_covered(low, high, &game->test_mode_routine, sizeof game->test_mode_routine))
		memset(&world->test_mode_routine, 0, sizeof world->test_mode_routine);
	if (host_covered(low, high, &game->test_mode_buttons, sizeof game->test_mode_buttons))
		memset(&world->test_mode_buttons, 0, sizeof world->test_mode_buttons);
	if (host_covered(low, high, &game->test_mode_buttons_previous, sizeof game->test_mode_buttons_previous))
		memset(&world->test_mode_buttons_previous, 0, sizeof world->test_mode_buttons_previous);
	if (host_covered(low, high, &game->test_mode_buttons_pressed, sizeof game->test_mode_buttons_pressed))
		memset(&world->test_mode_buttons_pressed, 0, sizeof world->test_mode_buttons_pressed);
	if (host_covered(low, high, &game->test_mode_buttons_released, sizeof game->test_mode_buttons_released))
		memset(&world->test_mode_buttons_released, 0, sizeof world->test_mode_buttons_released);
	if (host_covered(low, high, &game->test_mode_blink_timer, sizeof game->test_mode_blink_timer))
		memset(&world->test_mode_blink_timer, 0, sizeof world->test_mode_blink_timer);
	if (host_covered(low, high, &game->sound_test_number_a, sizeof game->sound_test_number_a))
		memset(&world->sound_test_number_a, 0, sizeof world->sound_test_number_a);
	if (host_covered(low, high, &game->sound_test_number_b, sizeof game->sound_test_number_b))
		memset(&world->sound_test_number_b, 0, sizeof world->sound_test_number_b);
	if (host_covered(low, high, &game->test_mode_sound_queue_write, sizeof game->test_mode_sound_queue_write))
		memset(&world->test_mode_sound_queue_write, 0, sizeof world->test_mode_sound_queue_write);
	if (host_covered(low, high, &game->test_mode_sound_queue_read, sizeof game->test_mode_sound_queue_read))
		memset(&world->test_mode_sound_queue_read, 0, sizeof world->test_mode_sound_queue_read);
	if (host_covered(low, high, &game->test_mode_sound_queue, sizeof game->test_mode_sound_queue))
		memset(&world->test_mode_sound_queue, 0, sizeof world->test_mode_sound_queue);
	if (host_covered(low, high, &game->test_mode_privilege_mode, sizeof game->test_mode_privilege_mode))
		memset(&world->test_mode_privilege_mode, 0, sizeof world->test_mode_privilege_mode);
	if (host_covered(low, high, &game->test_mode_prompt_text, sizeof game->test_mode_prompt_text))
		memset(&world->test_mode_prompt_text, 0, sizeof world->test_mode_prompt_text);
	if (host_covered(low, high, &game->test_mode_prompt_text, sizeof game->test_mode_prompt_text))
		memset(&world->test_mode_blink_address, 0, sizeof world->test_mode_blink_address);
}

/* the same from 'place' to 'end' */
void host_clear_to(const void *place, const void *end)
{
	host_clear(place, (size_t)((const uint8_t *)end - (const uint8_t *)place));
}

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
