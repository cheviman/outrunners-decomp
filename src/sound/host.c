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

/* the record of the array at 'first' ('count' records of 'size' bytes) whose start is 'bias' bytes before
   'address'; none for any other address (the array, or a table of the program's data) */
static void *link_record(uint16_t address, uint16_t bias, const void *first, size_t size, size_t count)
{
	const uint16_t offset = (uint16_t)(address - bias - address_of(first));

	if (offset % size == 0 && offset / size < count)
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
}
