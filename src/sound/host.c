/**
 *    Name:        host.c
 *    Description: the links into the state the C keeps as pointers, and their addresses in the state's bytes
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    05-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the Z80 sound program decompiled into C by
 *    tools/decompile_sound.py, with the names of sound_symbols.txt.
 */
#include "sound.h"

/* the host part, the runtime's one */
static struct sound_host first_sound_host;
struct sound_host *sound_host = &first_sound_host;

/* the record of the array at 'first' ('count' records of 'size' bytes) whose start is 'address'; none for
   any other address */
static void *record_at(uint16_t address, void *first, size_t size, size_t count)
{
	const uint16_t offset = (uint16_t)(address - address_of(first));

	if (offset % size == 0 && offset / size < count)
		return (uint8_t *)first + offset;
	return NULL;
}

/* Puts each link's pointer's address into the state's bytes, where the board and the V70 read it (none: the
   bytes stay as they are) */
void sound_project(void)
{
	if (sound_host->next_voice != NULL)
		sound->next_voice = address_of(sound_host->next_voice);
}

/* Takes each link's pointer back from the state's bytes: the record whose address they hold, or none */
void sound_unproject(void)
{
	sound_host->next_voice = record_at(sound->next_voice, sound->voices, sizeof sound->voices[0],
		sizeof sound->voices / sizeof sound->voices[0]);
}
