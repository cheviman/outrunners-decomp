/**
 *    Name:        sound_program.c
 *    Description: the decompiled sound program's state and its data, as the port that opens it gives it
 *    Version:     0.2.0
 *    Created:     12-12-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 */
#include "sound.h"
#include "sound/output.h"
#include "sound/schedule.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct sound state;
struct sound *sound = &state;

const struct sound_source *sound_source;

void copy_from_data(void *place, const uint8_t *source, uint16_t count)
{
	memcpy(place, source, count);
}

const uint8_t *sound_data_link(const void *place, uint8_t part)
{
	return sound_source->link(place, part);
}

void sound_run(uint64_t time)
{
	for (size_t screen = 0; screen < 2; screen++)
		if (sound_screens[screen].music_fade)
		{
			sound->sequence_players[screen * 8].fade_speed = sound_screens[screen].music_fade;    /* (its music's) */
			sound_screens[screen].music_fade = 0;
		}
	sound_schedule_run(time);
}

void sound_stop(bool stopped)
{
	sound_schedule_hold(stopped);
}

void sound_open(const struct sound_source *source)
{
	sound_source = source;
	for (size_t index = 0; index < sound_table_count; index++)
	{
		const sound_table *table = &sound_tables[index];
		const void **links;

		if (!(*table->data = source->table(table->name)))
		{
			fprintf(stderr, "The sound's data has no %s\n", table->name);
			exit(3);
		}
		if (!table->links)
			continue;
		if (!(links = malloc(table->links * sizeof(*links))))
		{
			fprintf(stderr, "No memory for the sound's %s\n", table->name);
			exit(3);
		}
		for (size_t link = 0; link < table->links; link++)
			links[link] = source->link((const uint8_t *)*table->data + link * 2, 0);
		*table->data = links;
	}
}
