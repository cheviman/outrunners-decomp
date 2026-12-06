/**
 *    Name:        host.c
 *    Description: the links into the state the C keeps as pointers, and their addresses in the state's bytes
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    06-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the Z80 sound program decompiled into C by
 *    tools/decompile_sound.py, with the names of sound_symbols.txt.
 */
#include "sound.h"

/* the host part, the runtime's one */
static struct sound_host first_sound_host;
struct sound_host *sound_host = &first_sound_host;

/* the address the state's bytes hold for a link: 'bias' bytes into the record 'pointer' points at; for none, what
   the bytes hold ('held') */
static uint16_t link_address(const void *pointer, uint16_t bias, uint16_t held)
{
	return pointer != NULL ? address_of(pointer) + bias : held;
}

/* the place of the program's memory 'address' stands for: the RAM it shares, its data, or the window of the
   bank 'bank'; none for 0 or a place that holds none */
static const void *link_place(uint16_t address, uint8_t bank)
{
	return sound_place(address, bank);
}

/* the record of the array at 'first' ('count' records of 'size' bytes) whose start is 'bias' bytes before
   'address'; none for any other address (the array, or a table of the program's data) */
static void *link_record(uint16_t address, uint16_t bias, const void *first, size_t size, size_t count)
{
	const void *place = link_place((uint16_t)(address - bias), 0u);
	const uintptr_t offset = (uintptr_t)place - (uintptr_t)first;

	if (place != NULL && offset % size == 0 && offset / size < count)
		return (uint8_t *)first + offset;
	return NULL;
}

/* Puts each link's pointer's address into the state's bytes, where the board and the V70 read it (none: the
   bytes stay as they are) */
void sound_project(void)
{
	sound->drum_timeout_cursor = link_address(sound_host->drum_timeout_cursor, 4u, sound->drum_timeout_cursor);
	sound->engine_sweep_position = link_address(sound_host->engine_sweep_position, 0u, sound->engine_sweep_position);
	sound->next_voice = link_address(sound_host->next_voice, 0u, sound->next_voice);
	for (size_t n = 0; n < sizeof sound->sequence_players / sizeof sound->sequence_players[0]; n++)
	{
		sound->sequence_players[n].position = link_address(sound_host->sequence_players[n].position, 0u, sound->sequence_players[n].position);
		sound->sequence_players[n].playlist = link_address(sound_host->sequence_players[n].playlist, 0u, sound->sequence_players[n].playlist);
	}
}

/* Takes each link's pointer back from the state's bytes: the record whose address they hold, or none */
void sound_unproject(void)
{
	sound_host->drum_timeout_cursor = link_record(sound->drum_timeout_cursor, 4u, sound->voices,
		sizeof sound->voices[0], sizeof sound->voices / sizeof sound->voices[0]);
	sound_host->engine_sweep_position = link_record(sound->engine_sweep_position, 0u, engine_sweep_revs,
		sizeof engine_sweep_revs[0], 0x269u);
	sound_host->next_voice = link_record(sound->next_voice, 0u, sound->voices,
		sizeof sound->voices[0], sizeof sound->voices / sizeof sound->voices[0]);
	for (size_t n = 0; n < sizeof sound->sequence_players / sizeof sound->sequence_players[0]; n++)
	{
		sound_host->sequence_players[n].position = link_place(sound->sequence_players[n].position, sound->sequence_players[n].bank);
		sound_host->sequence_players[n].playlist = link_place(sound->sequence_players[n].playlist, sound->sequence_players[n].bank);
	}
}
