/**
 *    Name:        race/race_cars.c
 *    Description: the cars of the race drawn as the screen's view sees them: the body, the spray, the pieces
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    14-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the game's V70 program decompiled into C by
 *    tools/decompile.py, with the names of symbols.txt.
 */
#include "game.h"

/* Starts the race's cars: for each player of the race, a race_car with its race record and the tables of
   its model (body, driver_places, passenger_places, sprays, tag), the two race_car_occupant objects and
   two rider_gesture objects that follow it; then ends. */
void race_cars_start(void)
{
	uint8_t rider = 0;
	uint32_t car_number = 0, cars_left = 0, driver_occupant = 0, model = 0, player = 0;
	const struct car_part_place *rider_places = NULL;
	struct object *car = NULL, *object = NULL, *occupant = NULL;
	struct race *record = NULL;
	uint8_t *race = NULL;

	race = &host_of(screen)->host_record->racer_count;
	cars_left = race[0];
	race++;
	do
	{
		object = start_object();
		player = race[0];
		object->handler = FUNCTION_race_car_draw;
		object->race_car.player = player;
		record = &game->race_copies[player];
		host_of(object)->race_car.record = record;
		model = (uint8_t)(record->state.car_choice_and_model >> 8u);
		object->race_car.model = model;
		object->race_car.first_body_piece = race_car_first_body_pieces[model];
		object->race_car.first_body_animation = race_car_first_body_animations[model];
		object->race_car.riders[0].animation = race_car_driver_animations[model];
		object->race_car.riders[0].palette = race_car_driver_palettes[model];
		object->race_car.riders[0].frames = race_car_driver_frame_counts[model];
		object->race_car.riders[0].gesture_mask = race_car_driver_gesture_masks[model];
		object->race_car.riders[1].animation = race_car_passenger_animations[model];
		object->race_car.riders[1].palette = race_car_passenger_palettes[model];
		object->race_car.riders[1].frames = race_car_passenger_frame_counts[model];
		object->race_car.riders[1].gesture_mask = race_car_passenger_gesture_masks[model];
		rider_places = race_car_rider_places[model];
		host_of(object)->race_car.riders[0].seat_places = rider_places;
		host_of(object)->race_car.riders[1].seat_places = rider_places + 1;
		host_of(object)->race_car.sprays[0].kind_animations = race_car_spray_2_animations;
		host_of(object)->race_car.sprays[0].wheel_places = rider_places + 2;
		host_of(object)->race_car.sprays[0].effect = &record->state.wheel_effect_2;
		object->race_car.sprays[0].side = 2u;
		host_of(object)->race_car.sprays[1].kind_animations = race_car_spray_1_animations;
		host_of(object)->race_car.sprays[1].wheel_places = rider_places + 3;
		host_of(object)->race_car.sprays[1].effect = &record->state.wheel_effect_1;
		object->race_car.sprays[1].side = 1u;
		car_number = record->car_number;
		object->race_car.tag_animation = race_car_tag_animations[car_number];
		object->race_car.tag_palette = race_car_tag_palettes[model];
		object->race_car.blink_counter = race_car_blink_starts[car_number];
		object->race_car.rival = car_number - host_of(screen)->race_copy->car_number;
		car = object;
		driver_occupant = model;
		race++;
		occupant = start_object();
		occupant->handler = race_car_driver_handlers[driver_occupant];
		host_of(occupant)->race_car_occupant.car = car;
		occupant->race_car_occupant.occupant = driver_occupant;
		occupant->race_car_occupant.body_back = 0xFFu;
		occupant = start_object();
		occupant->handler = race_car_passenger_handlers[driver_occupant];
		host_of(occupant)->race_car_occupant.car = car;
		occupant->race_car_occupant.occupant = driver_occupant + 8u;
		occupant->race_car_occupant.body_back = 0u;
		rider = (uint8_t)model;
		object = start_object();
		object->handler = FUNCTION_rider_gesture_update;
		host_of(object)->rider_gesture.car = car;
		object->rider_gesture.rider = rider;
		object->rider_gesture.model = model;
		object->rider_gesture.player = car->race_car.player;
		object = start_object();
		object->handler = FUNCTION_rider_gesture_update;
		host_of(object)->rider_gesture.car = car;
		object->rider_gesture.rider = rider + 8u;
		object->rider_gesture.model = model;
		object->rider_gesture.player = car->race_car.player;
		cars_left--;
	} while (cars_left != 0u);
	current_object->flags = 0u;
	current_object->flags_high = 0u;
}

/* Draws a car of the race, the screen's own or a rival, from its race record (record), as the screen's
   view sees it: its world position less the view's through the view's matrix and scaled by its depth
   (off the screen, too near or too far: not drawn); its body (animation, frame, palette from the record,
   plus the screen's brake lights and wheel_turn), its driver and passenger (driver_places,
   passenger_places), the sprays at its wheels (race_car_draw_spray), five frames of animation 44 on its
   hard acceleration (record hard_acceleration, car hard_acceleration); over the screen's own car the
   CRASH (or Ouch!) text after a hit, over a rival its number tag, blinking. A rival behind the window of
   the road, or off the screen, is race_car_draw_behind's. Its sprites go into the list of their depth
   layer (race_car_draw_link). A body animation without wheels (race_car_body_wheel_kinds) sets
   special_body for the occupants. Once the race is over (screen flags bit 4) it becomes
   race_car_start_ending. */
void race_car_draw(void)
{
	uint8_t hard_acceleration_frame = 0, wheel_effect_sides = 0;
	uint16_t crash_text_y = 0, element = 0, far_segment = 0, segment = 0, sprite_x = 0, sprite_y = 0, window_segment = 0, x_offset = 0, y_offset = 0;
	uint32_t animation = 0, blink_counter = 0, body_animation = 0, body_attributes = 0, car_animation = 0, crash_text_animation = 0, crash_text_frame = 0, depth = 0, depth_layer = 0, first_rider_frame = 0, frame = 0, ignored = 0, last_piece = 0, palette = 0, relative_x = 0, relative_y = 0, relative_z = 0, rider_animation = 0, rider_frame = 0, scale = 0, screen_x = 0, screen_y = 0, second_rider_frame = 0, smoke_animation = 0, tag_animation = 0, view = 0, view_offset = 0, x_term = 0, y_term = 0;
	struct car *car = NULL;
	const struct car_part_place *rider_places = NULL;
	struct race *race = NULL;
	struct race_car_rider *first_rider = NULL, *second_rider = NULL;
	struct race_car_spray *other_spray = NULL, *spray = NULL;
	struct sprite_entry *sprite_entry = NULL;
	const uint16_t *palette_words = NULL;
	const struct sprite_piece *body_piece = NULL, *crash_text_piece = NULL, *piece = NULL, *piece_2 = NULL, *smoke_piece = NULL;
	struct race_car_rider *swapped_rider = NULL;
	struct race_car_spray *swapped_spray = NULL;

	current_object->race_car.blink_counter++;
	sprite_entry = host_of(screen)->sprite_list_last + 1;
	if (host_of(screen)->sprite_list_limit <= sprite_entry)
		return;
	window_segment = player_car->window_segment;
	far_segment = (uint16_t)(window_segment + (screen->draw_distance >> 7));
	race = host_of(current_object)->race_car.record;
	segment = race->state.segment;
	if (current_object->race_car.rival == 0u)
	{
		if ((screen->flags & 0x10u) != 0u)
			current_object->handler = race_car_ending_handlers[current_object->race_car.model];
		else if (far_segment <= segment)
			return;
	}
	else
	{
		if (segment <= window_segment)
		{
			race_car_draw_behind(sprite_entry, race);
			return;
		}
		if (far_segment <= segment)
			return;
	}
	car = player_car;
	relative_x = (uint32_t)race->state.world_x - player_car->view_x;
	relative_y = (uint32_t)race->state.world_y - player_car->view_y;
	relative_z = (uint32_t)race->state.world_z - player_car->view_z;
	x_term = relative_x * car->view_matrix_xx;
	y_term = relative_y * car->view_matrix_xy;
	screen_x = (int32_t)(x_term + relative_z * car->view_matrix_xz + y_term) >> 14;
	x_term = relative_x * car->view_matrix_yx;
	y_term = relative_y * car->view_matrix_yy;
	screen_y = (int32_t)(x_term + relative_z * car->view_matrix_yz + y_term) >> 14;
	depth = (int32_t)(relative_x * car->view_matrix_zx + relative_z * car->view_matrix_zz + relative_y * car->view_matrix_zy) >> 14;
	if (depth <= 0x40u || depth >= 0x3000u)
	{
		if (current_object->race_car.rival != 0u)
		{
			race_car_draw_behind(sprite_entry, race);
			return;
		}
		depth_layer = 0x1C0u;
		scale = 0x100u;
		screen_x = 0u;
		screen_y = 0u;
	}
	else
	{
		depth_layer = depth_layers_by_depth[depth];
		scale = perspective_scales[depth];
		screen_x = (int32_t)(screen_x * scale) >> 12;
		screen_y = 0u - ((int32_t)(screen_y * scale) >> 12);
		if ((int32_t)screen_x > FROM_MIDDLE(PAST_RIGHT(0x80)) || (int32_t)screen_x < FROM_MIDDLE(PAST_LEFT(0x80)) || (int32_t)screen_y > 0xF0)
		{
			if (current_object->race_car.rival != 0u)
			{
				race_car_draw_behind(sprite_entry, race);
				return;
			}
			depth_layer = 0x1C0u;
			scale = 0x100u;
			screen_x = 0u;
			screen_y = 0u;
		}
		else
			scale = (uint16_t)((int16_t)scale >> 4);
	}
	current_object->race_car.wheel_turn += race->state.speed;
	palette = (uint8_t)(current_object->race_car.wheel_turn >> 16u);
	palette = palette & 1u;
	if ((uint8_t)(current_object->race_car.wheel_turn >> 24u) != palette)
	{
		current_object->race_car.wheel_turn = (current_object->race_car.wheel_turn & 0xFFFFFFu) | ((palette & 0xFFu) << 24u);
		current_object->race_car.wheel_turn &= 0xFFFF0000u;
	}
	palette = (uint16_t)(palette + player_car->brake_lights);
	palette = (uint16_t)(palette + race->state.palette);
	car_animation = race->state.animation;
	frame = race->state.frame;
	sprite_x = (uint16_t)screen_x;
	sprite_y = (uint16_t)screen_y;
	current_object->x = screen_x;
	current_object->y = screen_y;
	current_object->width_scale = scale;
	current_object->depth_layer = depth_layer;
	race_car_put_frame(scale, sprite_entry, car_animation, palette, frame, sprite_x, sprite_y, &body_attributes, &sprite_entry, &body_piece, &palette_words);
	current_object->race_car.body_attributes = body_attributes;
	if (current_object->race_car.special_body == 0u)
	{
		animation = race->state.animation;
		body_animation = (uint16_t)(animation - current_object->race_car.first_body_animation);
		if (race_car_body_wheel_kinds[body_animation] != 0u)
		{
			player_car->crash_body_shown = 0u;
			first_rider = &current_object->race_car.riders[0];
			second_rider = &current_object->race_car.riders[1];
			if ((current_object->race_car.model != 6u || race_car_body_wheel_kinds[body_animation] == 2u) && (body_attributes & 0x40u) == 0u)
			{
				swapped_rider = second_rider;
				second_rider = first_rider;
				first_rider = swapped_rider;
			}
			if (race->state.speed == 0u)
			{
				first_rider_frame = 0u;
				second_rider_frame = 0u;
			}
			else
			{
				first_rider_frame = first_rider->frame;
				second_rider_frame = second_rider->frame;
				if (first_rider->frames <= first_rider_frame)
					first_rider_frame = 1u;
				else
					first_rider_frame = (uint8_t)(first_rider_frame + 1u);
				if (second_rider->frames <= second_rider_frame)
					second_rider_frame = 1u;
				else
					second_rider_frame = (uint8_t)(second_rider_frame + 1u);
			}
			first_rider->frame = first_rider_frame;
			second_rider->frame = second_rider_frame;
			piece_2 = sprite_animations[animation]->frames[race->state.frame]->pieces;
			view = piece_2->attributes;
			view = view & 0x40u;
			view = view >> 6;
			view = (uint16_t)(view * 0x34u);
			view = (uint16_t)(view + (uint16_t)(piece_2->sprite - current_object->race_car.first_body_piece) / 3u);
			current_object->race_car.view = view;
			view_offset = (uint16_t)(view << 4);
			y_offset = (uint16_t)piece_2->y_offset;
			x_offset = (uint16_t)piece_2->x_offset;
			if ((current_object->race_car.gesture_shown & first_rider->gesture_mask) == 0u)
			{
				rider_places = host_of(first_rider)->seat_places;
				palette = first_rider->palette;
				rider_animation = first_rider->animation + view;
				sprite_entry = race_car_draw_part(view_offset, x_offset, y_offset, scale, sprite_entry, rider_places, rider_animation, palette, first_rider_frame, (uint16_t)screen_x, (uint16_t)screen_y);
			}
			if ((current_object->race_car.gesture_shown & second_rider->gesture_mask) == 0u)
			{
				rider_frame = second_rider_frame;
				rider_places = host_of(second_rider)->seat_places;
				palette = second_rider->palette;
				rider_animation = second_rider->animation + view;
				sprite_entry = race_car_draw_part(view_offset, x_offset, y_offset, scale, sprite_entry, rider_places, rider_animation, palette, rider_frame, (uint16_t)screen_x, (uint16_t)screen_y);
			}
			spray = &current_object->race_car.sprays[0];
			other_spray = &current_object->race_car.sprays[1];
			if ((current_object->race_car.body_attributes & 0x40u) == 0u)
			{
				swapped_spray = other_spray;
				other_spray = spray;
				spray = swapped_spray;
			}
			wheel_effect_sides = race->state.wheel_effect_sides;
			sprite_entry = race_car_draw_spray(view_offset, x_offset, y_offset, wheel_effect_sides, scale, sprite_entry, (uint16_t)screen_x, (uint16_t)screen_y, spray);
			spray = other_spray;
			sprite_entry = race_car_draw_spray(view_offset, x_offset, y_offset, wheel_effect_sides, scale, sprite_entry, (uint16_t)screen_x, (uint16_t)screen_y, spray);
			hard_acceleration_frame = current_object->race_car.hard_acceleration_frame;
			if (hard_acceleration_frame != 0u || race->state.hard_acceleration != 0u)
			{
				frame = hard_acceleration_frame;
				hard_acceleration_frame++;
				if (hard_acceleration_frame >= 5u)
					hard_acceleration_frame = 0u;
				current_object->race_car.hard_acceleration_frame = hard_acceleration_frame;
				smoke_animation = ACCELERATION_SMOKE;
				palette = 0x58u;
				sprite_x = (uint16_t)screen_x;
				sprite_y = (uint16_t)screen_y;
				race_car_put_frame(scale, sprite_entry, smoke_animation, palette, frame, sprite_x, sprite_y, &ignored, &sprite_entry, &smoke_piece, &palette_words);
				race_car_put_sprite(scale, sprite_entry, smoke_piece, palette_words, sprite_x, sprite_y, &ignored, &sprite_entry, &piece, &palette_words);
			}
		}
		else
		{
			current_object->race_car.special_body = 0xFFu;
			if (current_object->race_car.rival == 0u)
				player_car->crash_body_shown = 0xFFu;
		}
	}
	if (screen->race_started == 0u && host_of(player_car)->object->player_car.timer >= 0x3Cu)
	{
		if (current_object->race_car.rival != 0u)
		{
			if (current_object->race_car.crash_text_frames == 0u)
			{
				if (player_car->crash_text == 0u)
				{
					race_car_draw_link(depth_layer, sprite_entry);
					return;
				}
				player_car->crash_text = 0u;
				current_object->race_car.crash_text_rise = 0u;
				current_object->race_car.crash_text_frames = 0x1Eu;
				current_object->race_car.crash_text_y = screen_y;
				current_object->race_car.crash_text_animation = CRASH_TEXT;
				current_object->race_car.crash_text_palette = 0x4Bu;
				if (player_car->crash_sound == 0u)
				{
					current_object->race_car.crash_text_animation = 0x30u;
					current_object->race_car.crash_text_palette = 0x4Cu;
				}
			}
			current_object->race_car.crash_text_frames--;
			crash_text_animation = current_object->race_car.crash_text_animation;
			palette = current_object->race_car.crash_text_palette;
			crash_text_frame = current_object->race_car.crash_text_rise;
			crash_text_frame = crash_text_frame >> 1;
			sprite_x = (uint16_t)screen_x;
			crash_text_y = (uint16_t)current_object->race_car.crash_text_y;
			scale = 0x100u;
			race_car_put_frame(scale, sprite_entry, crash_text_animation, palette, crash_text_frame, sprite_x, crash_text_y, &ignored, &sprite_entry, &crash_text_piece, &palette_words);
			current_object->race_car.crash_text_rise++;
			current_object->race_car.crash_text_rise &= 7u;
			race_car_draw_link(depth_layer, sprite_entry);
			return;
		}
		element = sprite_palettes[current_object->race_car.tag_palette][0];
		last_piece = 0x1Bu;
		sprite_x = (uint16_t)(screen_x - 3u);
		sprite_y = (uint16_t)((uint16_t)screen_y - ((0x30u * scale) >> 8));
		sprite_entry = race_car_put_flat_sprite(sprite_entry, last_piece, element, sprite_x, sprite_y);
		tag_animation = current_object->race_car.tag_animation;
		sprite_x += 0x15u;
		sprite_y -= 0x16u;
		sprite_entry = race_car_put_flat_sprite(sprite_entry, tag_animation, element, sprite_x, sprite_y);
		race_car_draw_link(depth_layer, sprite_entry);
		return;
	}
	if (current_object->race_car.rival == 0u)
	{
		if (current_object->race_car.crash_text_frames == 0u)
		{
			if (player_car->crash_text == 0u)
			{
				race_car_draw_link(depth_layer, sprite_entry);
				return;
			}
			player_car->crash_text = 0u;
			current_object->race_car.crash_text_rise = 0u;
			current_object->race_car.crash_text_frames = 0x1Eu;
			current_object->race_car.crash_text_y = screen_y;
			current_object->race_car.crash_text_animation = CRASH_TEXT;
			current_object->race_car.crash_text_palette = 0x4Bu;
			if (player_car->crash_sound == 0u)
			{
				current_object->race_car.crash_text_animation = 0x30u;
				current_object->race_car.crash_text_palette = 0x4Cu;
			}
		}
		current_object->race_car.crash_text_frames--;
		crash_text_animation = current_object->race_car.crash_text_animation;
		palette = current_object->race_car.crash_text_palette;
		crash_text_frame = current_object->race_car.crash_text_rise;
		crash_text_frame = crash_text_frame >> 1;
		sprite_x = (uint16_t)screen_x;
		crash_text_y = (uint16_t)current_object->race_car.crash_text_y;
		scale = 0x100u;
		race_car_put_frame(scale, sprite_entry, crash_text_animation, palette, crash_text_frame, sprite_x, crash_text_y, &ignored, &sprite_entry, &crash_text_piece, &palette_words);
		current_object->race_car.crash_text_rise++;
		current_object->race_car.crash_text_rise &= 7u;
		race_car_draw_link(depth_layer, sprite_entry);
		return;
	}
	blink_counter = current_object->race_car.blink_counter;
	if (race_car_tag_blink[blink_counter & 0x1Fu] == 0u)
	{
		race_car_draw_link(depth_layer, sprite_entry);
		return;
	}
	element = sprite_palettes[current_object->race_car.tag_palette][0];
	last_piece = 0x1Bu;
	sprite_x = (uint16_t)(screen_x - 3u);
	sprite_y = (uint16_t)((uint16_t)screen_y - ((0x30u * scale) >> 8));
	sprite_entry = race_car_put_flat_sprite(sprite_entry, last_piece, element, sprite_x, sprite_y);
	tag_animation = current_object->race_car.tag_animation;
	sprite_x += 0x15u;
	sprite_y -= 0x16u;
	sprite_entry = race_car_put_flat_sprite(sprite_entry, tag_animation, element, sprite_x, sprite_y);
	race_car_draw_link(depth_layer, sprite_entry);
}

/* A rival behind the screen's car, or off the screen (race_car_draw goes on to it): within 256 segments
   behind, small at the bottom of the screen, larger as it closes in (depth layer 191), across as it is
   on the road (the difference of road_x, at most 58 either way) and up by its bounce; its car and its
   number tag (tag_animation, tag_palette), into the list of that depth layer (race_car_draw_link), with
   special_body and gesture_shown cleared. */
void race_car_draw_behind(struct sprite_entry *sprite_entry, struct race *race)
{
	uint16_t sprite_x = 0, sprite_y = 0;
	uint32_t animation = 0, depth_layer = 0, distance_behind = 0, frame = 0, ignored = 0, palette = 0, scale = 0, tag_animation = 0;
	struct race *own_race = NULL;
	const uint16_t *palette_words = NULL;
	const struct sprite_piece *behind_piece = NULL, *tag_piece = NULL;
	uint16_t past_limit = 0;

	current_object->race_car.special_body = 0u;
	current_object->race_car.gesture_shown = 0u;
	own_race = host_of(screen)->race_copy;
	distance_behind = own_race->state.segment;
	distance_behind = (uint16_t)(distance_behind - race->state.segment);
	past_limit = distance_behind - 0x100u;
	distance_behind = past_limit;
	if ((int16_t)past_limit >= 0)
		return;
	distance_behind = (uint16_t)(0u - distance_behind);
	depth_layer = 0x191u;
	sprite_x = (uint16_t)((int16_t)((race->state.road_x - own_race->state.road_x) * 3u) >> 2);
	if ((int16_t)sprite_x <= 0x58)
	{
		if ((int16_t)sprite_x < -0x58)
			sprite_x = 0xFFA8u;
	}
	else
		sprite_x = 0x58u;
	sprite_y = (uint16_t)((int16_t)(0u - race->state.bounce_height) >> 2);
	scale = distance_behind * 3u;
	scale = (scale & ~0xFFFFu) | ((uint16_t)scale >> 3);
	animation = race->state.animation;
	palette = race->state.palette;
	frame = race->state.frame;
	race_car_put_frame(scale, sprite_entry, animation, palette, frame, sprite_x, sprite_y, &ignored, &sprite_entry, &behind_piece, &palette_words);
	sprite_y = (uint16_t)((int16_t)(distance_behind * 0xFFECu) >> 8);
	scale = distance_behind;
	tag_animation = current_object->race_car.tag_animation;
	palette = current_object->race_car.tag_palette;
	frame = 0u;
	race_car_put_frame(scale, sprite_entry, tag_animation, palette, frame, sprite_x, sprite_y, &ignored, &sprite_entry, &tag_piece, &palette_words);
	race_car_draw_link(depth_layer, sprite_entry);
}

/* Puts the sprites a car has just written (from the screen's sprite_list_last on, up to sprite_entry) at
   the head of the list of its depth layer (screen + 5000 + 4 * depth_layer; its tail too when the list
   was empty), and moves sprite_list_last on to sprite_entry. */
void race_car_draw_link(uint32_t depth_layer, struct sprite_entry *sprite_entry)
{
	uint32_t older_group = 0;
	struct depth_list *depth_list = NULL;
	struct sprite_entry *group = NULL;

	depth_list = &screen->depth_layers[depth_layer];
	if (depth_list->head == 0u)
		host_of(depth_list)->tail = sprite_entry;
	group = host_of(screen)->sprite_list_last + 1;
	older_group = depth_list->head;
	video_sprite_jump(sprite_entry, older_group);
	video_sprite_copy_jump(&sprite_entry[SPRITE_HALFWAY], older_group);
	depth_list->head = video_sprite_link(group);
	host_of(screen)->sprite_list_last = sprite_entry;
}

/* Draws the spray at one side's wheels (dust, smoke, water...: the record's kind, from the race record's
   wheel effects), cycling its frames. */
struct sprite_entry *race_car_draw_spray(uint32_t view_offset, uint16_t x_offset, uint16_t y_offset, uint8_t wheel_effect_sides, uint32_t scale, struct sprite_entry *sprite_entry, uint16_t screen_x, uint16_t screen_y, struct race_car_spray *spray)
{
	uint32_t effect = 0, element = 0, frame = 0, kind = 0, palette = 0, part_frame = 0;
	const struct car_part_place *places = NULL;

	frame = spray->frame;
	if (frame == 0u && (wheel_effect_sides & spray->side) == 0u)
	{
		spray->frame = 0u;
		spray->kind = 0u;
		return sprite_entry;
	}
	kind = spray->kind;
	effect = host_of(spray)->effect[0];
	if (effect != 0u && effect != kind)
	{
		kind = effect;
		spray->kind = effect;
		frame = 0u;
	}
	part_frame = frame;
	frame = (uint8_t)(frame + 1u);
	if (race_car_spray_frame_counts[kind] <= frame)
		frame = 0u;
	spray->frame = frame;
	places = host_of(spray)->wheel_places;
	element = host_of(spray)->kind_animations[(int32_t)kind];
	palette = race_car_spray_palettes[kind];
	return race_car_draw_part(view_offset, x_offset, y_offset, scale, sprite_entry, places, element, palette, part_frame, screen_x, screen_y);
}

/* Draws a part of the car (a wheel, a spray) at its offset from the car's place, scaled with the car. */
struct sprite_entry *race_car_draw_part(uint32_t view_offset, uint16_t x_offset, uint16_t y_offset, uint32_t scale, struct sprite_entry *sprite_entry, const struct car_part_place *places, uint32_t animation, uint32_t palette, uint32_t frame, uint16_t screen_x, uint16_t screen_y)
{
	uint32_t carry = 0;
	uint16_t sprite_x = 0, sprite_y = 0;
	uint32_t ignored = 0;
	const uint16_t *palette_words = NULL;
	const struct sprite_piece *last_piece = NULL;

	sprite_x = (uint16_t)x_offset;
	sprite_y = (uint16_t)y_offset;
	places += view_offset / 4u;
	if ((places->x | places->y) == 0u)
		return sprite_entry;
	sprite_x = (uint16_t)((sprite_x + places->x) * scale);
	sprite_y = (uint16_t)((sprite_y + places->y) * scale);
	carry = (sprite_x >> 7) & 1u;
	sprite_x = (uint16_t)(((int16_t)sprite_x >> 8) + carry);
	carry = (sprite_y >> 7) & 1u;
	sprite_x += screen_x;
	sprite_y = (uint16_t)(((int16_t)sprite_y >> 8) + carry + screen_y);
	race_car_put_frame(scale, sprite_entry, animation, palette, frame, sprite_x, sprite_y, &ignored, &sprite_entry, &last_piece, &palette_words);
	return sprite_entry;
}

/* Puts the first piece of frame R14 of animation R12 with palette R13 into the sprite list, scaled by R8
   at R17, R18 (race_car_put_sprite). */
void race_car_put_frame(uint32_t scale, struct sprite_entry *sprite_entry, uint32_t animation, uint32_t palette, uint32_t frame, uint16_t sprite_x, uint16_t sprite_y, uint32_t *p_attributes, struct sprite_entry **p_sprite_entry, const struct sprite_piece **p_last_piece, const uint16_t **p_palette_words)
{
	uint32_t piece_attributes = 0;

	*p_last_piece = sprite_animations[(int32_t)animation]->frames[(int32_t)frame]->pieces;
	*p_palette_words = sprite_palettes[palette];
	race_car_put_sprite(scale, sprite_entry, *p_last_piece, *p_palette_words, sprite_x, sprite_y, &piece_attributes, &sprite_entry, p_last_piece, p_palette_words);
	*p_attributes = (*p_attributes & 0xFFFF0000u) | (piece_attributes & 0xFFFFu);
	*p_sprite_entry = sprite_entry;
}

/* Writes one sprite of a frame's piece into the screen's sprite list (and its copy at + 3000), its size
   and offsets scaled by R8, at R17, R18. */
void race_car_put_sprite(uint32_t scale, struct sprite_entry *sprite_entry, const struct sprite_piece *piece, const uint16_t *palette_words, uint16_t sprite_x, uint16_t sprite_y, uint32_t *p_attributes, struct sprite_entry **p_sprite_entry, const struct sprite_piece **p_piece, const uint16_t **p_palette_words)
{
	uint16_t palette_word = 0, piece_attributes = 0, piece_x = 0, piece_y = 0, sprite_height = 0, sprite_width = 0;
	const struct sprite_size_step *size_step = NULL, *sprite_image = NULL;
	uint16_t height = 0, width = 0, element = 0;

	piece_attributes = piece->attributes;
	size_step = &sprite_size_steps[piece->sprite / 3u];
	sprite_image = size_step;
	height = size_step->height;
	sprite_height = ((height * scale) >> 8) & 0x3FFu;
	width = size_step->width;
	sprite_width = ((width * scale) >> 8) & 0x3FFu;
	piece_y = (uint16_t)(((int32_t)(piece->y_offset * scale) >> 8) + sprite_y);
	piece_x = (uint16_t)(((int32_t)(piece->x_offset * scale) >> 8) + sprite_x);
	element = palette_words[0];
	palette_words++;
	palette_word = element;
	video_sprite(&sprite_entry[SPRITE_HALFWAY], piece_attributes, sprite_height, sprite_width, piece_y, piece_x, sprite_image, palette_word, screen->sprite_screen_bit);
	video_sprite(sprite_entry, piece_attributes, sprite_height, sprite_width, piece_y, piece_x, sprite_image, palette_word, screen->sprite_screen_bit);
	sprite_entry++;
	screen->sprite_groups++;
	piece++;
	*p_attributes = (*p_attributes & 0xFFFF0000u) | piece_attributes;
	*p_sprite_entry = sprite_entry;
	*p_piece = piece;
	*p_palette_words = palette_words;
}

/* Writes the first piece of animation R12 into the sprite list at R17, R18 at its own size (the number
   tags). */
struct sprite_entry *race_car_put_flat_sprite(struct sprite_entry *sprite_entry, uint32_t last_piece, uint16_t palette_word, uint16_t sprite_x, uint16_t sprite_y)
{
	uint16_t attributes = 0, sprite_height = 0, sprite_width = 0;
	const struct sprite_piece *piece = NULL;
	const struct sprite_size_step *size_step = NULL, *sprite_image = NULL;

	piece = sprite_animations[last_piece]->frames[0]->pieces;
	attributes = piece->attributes;
	size_step = &sprite_size_steps[piece->sprite / 3u];
	sprite_image = size_step;
	sprite_height = size_step->height;
	sprite_width = size_step->width;
	video_sprite(&sprite_entry[SPRITE_HALFWAY], attributes, sprite_height, sprite_width, sprite_y, sprite_x, sprite_image, palette_word, screen->sprite_screen_bit);
	video_sprite(sprite_entry, attributes, sprite_height, sprite_width, sprite_y, sprite_x, sprite_image, palette_word, screen->sprite_screen_bit);
	screen->sprite_groups++;
	sprite_entry++;
	return sprite_entry;
}
