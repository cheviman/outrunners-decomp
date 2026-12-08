/**
 *    Name:        engine/objects.c
 *    Description: the objects: the object loop, starting and freeing objects and their lists, the random numbers
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    08-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the game's V70 program decompiled into C by
 *    tools/decompile.py, with the names of symbols.txt.
 */
#include "game.h"

/* Ends all of the screen's objects at once: every slot free (screen - 7FF0), both object lists empty
   (this frame's at - 7E00, the next one's at - 7D00, with run_objects' pointers to them at - 8000, -
   7FFC, - 7FF4 and - 7FF8), and the queue of palette uploads (palette_upload_count) emptied. At boot and
   as each game mode starts. */
void clear_objects(void)
{
	uint32_t halfword_count = 0;

	memset(object_area_of(screen)->slots, 0, sizeof object_area_of(screen)->slots);
	object_area_of(screen)->spare_object.flags = 0u;
	object_area_of(screen)->spare_object.flags_high = 0u;
	object_area_of(screen)->spare_object.flags_upper = 0u;
	object_area_of(screen)->spare_object.handler = 0u;
	host_of(object_area_of(screen))->frame_list = &object_area_of(screen)->object_lists[0];
	object_area_of(screen)->list_first = address_of(&object_area_of(screen)->object_lists[0].objects[0]);
	object_area_of(screen)->list_end = address_of(&object_area_of(screen)->object_lists[0].objects[0]);
	host_of(object_area_of(screen))->next_frame_list = &object_area_of(screen)->object_lists[1];
	halfword_count = (uint8_t)object_area_of(screen)->object_lists[0].count;
	halfword_count = (uint16_t)(halfword_count + 1u);
	set_halfwords(address_of(&object_area_of(screen)->object_lists[0]), halfword_count, 0u);
	halfword_count = (uint8_t)object_area_of(screen)->object_lists[1].count;
	halfword_count = (uint16_t)(halfword_count + 1u);
	set_halfwords(address_of(&object_area_of(screen)->object_lists[1]), halfword_count, 0u);
	screen->palette_upload_count &= 0xFFFF0000u;
}

/* The object loop, once a frame for the screen: each live object (flags bit 0) of this frame's list
   (screen - 8000) has its handler run and goes on the next frame's list (screen - 7FF8); a dead one
   frees its slot (its byte at screen - 7FF0, by its slot number at 8). Then this frame's list is cleared
   and the two lists swap. */
void run_objects(void)
{
	uint32_t blocks_left = 0, count = 0, zero_high = 0, zero_low = 0;
	uint16_t *list_entry = NULL;
	struct object_list_block *list_block = NULL;
	struct object_list *next_frame_list = NULL;

	current_object = pointer_to(address_of(screen));
	list_entry = &host_of(object_area_of(screen))->frame_list->objects[0];
	host_of(object_area_of(screen))->next_frame_list->count = 0u;
	for (;;)
	{
		current_object = pointer_to(LINKED(address_of(current_object), list_entry[0]));
		list_entry++;
		if ((uint16_t)address_of(current_object) == 0u)
			break;
		if ((current_object->flags & 1u) != 0u)
		{
			call_function(current_object->handler);
			next_frame_list = host_of(object_area_of(screen))->next_frame_list;
			next_frame_list->count++;
			host_of(object_area_of(screen))->next_frame_list->objects[(int32_t)(host_of(object_area_of(screen))->next_frame_list->count - 1u)] = address_of(current_object);
			continue;
		}
		object_area_of(screen)->slots[current_object->slot] = 0u;
	}
	list_block = pointer_to(address_of(host_of(object_area_of(screen))->frame_list));
	blocks_left = list_block->count;
	blocks_left = (uint16_t)(blocks_left + 4u);
	blocks_left = blocks_left >> 2;
	zero_low = 0u;
	zero_high = 0u;
	do
	{
		list_block->low = zero_low;
		list_block->high = zero_high;
		blocks_left--;
		list_block++;
	} while (blocks_left != 0u);
	host_of(object_area_of(screen))->frame_list = &object_area_of(screen)->object_lists[(host_of(object_area_of(screen))->frame_list - object_area_of(screen)->object_lists) ^ 1];
	host_of(object_area_of(screen))->next_frame_list = &object_area_of(screen)->object_lists[(host_of(object_area_of(screen))->next_frame_list - object_area_of(screen)->object_lists) ^ 1];
	count = host_of(object_area_of(screen))->frame_list->count;
	object_area_of(screen)->list_first = address_of(host_of(object_area_of(screen))->frame_list) + 2u;
	object_area_of(screen)->list_end = object_area_of(screen)->list_first + count * 2u;
}

/* Takes the first free object slot of the screen (FF into its byte at screen - 7FF0), clears its 100
   bytes, makes it live (flags bit 0) with its slot number at 8, puts it on this frame's list and returns
   it; with no slot free, it returns the spare object at screen - 7F00 without any of that. */
struct object *start_object(void)
{
	uint32_t zero = 0;
	uint32_t free_index = 0;
	struct object *object = NULL;
	uint8_t *free_flag = NULL;
	uint32_t *object_bytes = NULL;
	struct object_list *frame_list = NULL;

	free_index = 0u;
	while (free_index < 0x7Cu && object_area_of(screen)->slots[free_index] != 0u)
		free_index++;
	free_flag = &object_area_of(screen)->slots[free_index];
	zero = free_index == 0x7Cu;
	if (zero)
	{
		object = &object_area_of(screen)->spare_object;
		return object;
	}
	free_flag[0] = 0xFFu;
	object = &object_area_of(screen)->objects[free_index];
	object_bytes = pointer_to(address_of(object));
	for (uint32_t repeat = 0; repeat < 31u; repeat++)
	{
		object_bytes[0] = 0u;
		object_bytes[1] = 0u;
		object_bytes += 2;
	}
	object_bytes[0] = 0u;
	object_bytes[1] = 0u;
	object->flags |= 1u;
	object->slot = free_index;
	object_sync(object);
	frame_list = host_of(object_area_of(screen))->frame_list;
	frame_list->count++;
	host_of(object_area_of(screen))->frame_list->objects[(int32_t)(host_of(object_area_of(screen))->frame_list->count - 1u)] = address_of(object);
	return object;
}

/* Unused: takes the first free object slot as start_object does (FF into its byte of the 7C at screen -
   7FF0) and clears 100 bytes for it, but at the slot byte's address with its low half shifted 8 left
   (201000 + 100 * slot for screen 1), not where start_object puts slot n (screen - 7C00 + 100 * n), and
   without making it live, its slot number or the frame's list; with no slot free, the spare object at
   screen - 7F00. Returns the object. */
uint32_t reserve_object_slot(void)
{
	uint32_t zero = 0;
	uint32_t free_index = 0, object = 0;
	uint8_t *free_flag = NULL;

	free_index = 0u;
	while (free_index < 0x7Cu && object_area_of(screen)->slots[free_index] != 0u)
		free_index++;
	free_flag = &object_area_of(screen)->slots[free_index];
	zero = free_index == 0x7Cu;
	if (zero)
	{
		object = address_of(&object_area_of(screen)->spare_object);
		return object;
	}
	free_flag[0] = 0xFFu;
	object = LINKED(address_of(free_flag), (uint16_t)(address_of(free_flag) << 8));
	set_halfwords(object, 0x80u, 0u);
	host_sync_at(object);
	return object;
}

/* Unused: frees the slot of the object R21: clears the slot byte (screen - 7FF0) numbered by bits 8-15
   of the object's address, which is not the object's own slot: for start_object's slot n it clears slot
   n + 4, for reserve_object_slot's slot n slot n + 10. */
void free_object_slot(uint16_t object)
{
	object_area_of(screen)->slots[(uint16_t)object >> 8] = 0u;
}

/* Starts an object for each handler of the list R10 (a 32-bit count, then the handlers: the
   object_handlers_* tables), each with its place in the list at 9, and returns the last one. Used by the
   game modes (game_mode_car_presentation, game_mode_ranking, game_mode_play, initialise_board...),
   name_entry and ranking. */
struct object *start_object_list(const uint32_t *handler_list)
{
	uint8_t list_index = 0;
	uint32_t objects_left = 0;
	struct object *object = NULL;

	objects_left = handler_list[0];
	list_index = 0u;
	handler_list++;
	do
	{
		object = start_object();
		object->handler = handler_list[0];
		object->number = list_index;
		list_index++;
		objects_left--;
		handler_list++;
	} while (objects_left != 0u);
	return object;
}

/* Returns the next pseudo-random number of the screen's sequence (kept in random_state). */
uint32_t random_number(void)
{
	uint32_t number = 0, state = 0;

	state = screen->random_state;
	if ((uint16_t)state == 0u)
		state ^= 0x2A6D365Bu;
	number = state;
	state = (state * 2u * 2u + number) * 2u * 2u * 2u + number;
	number = (number & ~0xFFFFu) | (uint16_t)state;
	state = (state << 16) | (state >> 16);
	number = (number & ~0xFFFFu) | (uint16_t)(number + state);
	state = (state & ~0xFFFFu) | (uint16_t)number;
	screen->random_state = (state << 16) | (state >> 16);
	return number;
}
