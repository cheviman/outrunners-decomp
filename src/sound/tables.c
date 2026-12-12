/**
 *    Name:        tables.c
 *    Description: the tables the sound program reads by name, which runtime/src/sound_data.c sets
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the sound program decompiled into C by
 *    tools/decompile_sound.py, with the names of sound_symbols.txt.
 */
#include "sound.h"

const void *layer_voices_data;
const void *synth_pitch_tables_data;
const void *part_templates_data;
const void *instruments_data;
const void *note_codes_data;
const void *velocity_levels_data;
const void *sample_pitch_tables_data;
const void *bend_range_tables_data;
const void *drum_kits_data;
const void *engine_levels_data;
const void *engine_pitches_data;
const void *engine_sweep_revs_data;
const void *tyre_noises_data;
const void *songs_data;
const void *sound_commands_data;

/* the tables the game loads from its assets: their names, addresses and pointers */
const sound_table sound_tables[] =
{
	{ "layer_voices", 0x02E4u, &layer_voices_data },
	{ "synth_pitch_tables", 0x1565u, &synth_pitch_tables_data },
	{ "part_templates", 0x1847u, &part_templates_data },
	{ "instruments", 0x1BC2u, &instruments_data },
	{ "note_codes", 0x1F62u, &note_codes_data },
	{ "velocity_levels", 0x2016u, &velocity_levels_data },
	{ "sample_pitch_tables", 0x20AEu, &sample_pitch_tables_data },
	{ "bend_range_tables", 0x2546u, &bend_range_tables_data },
	{ "drum_kits", 0x2DA5u, &drum_kits_data },
	{ "engine_levels", 0x37F3u, &engine_levels_data },
	{ "engine_pitches", 0x38F3u, &engine_pitches_data },
	{ "engine_sweep_revs", 0x3B5Du, &engine_sweep_revs_data },
	{ "tyre_noises", 0x3DC6u, &tyre_noises_data },
	{ "songs", 0x439Bu, &songs_data },
	{ "sound_commands", 0x44DBu, &sound_commands_data },
};

const size_t sound_table_count = 15;

/* those of them that hold links into the program's data, which the loader makes arrays of
   pointers of (memory.ROM_LINK_TABLES) */
const void **const sound_link_tables[] =
{
	&synth_pitch_tables_data,
	&part_templates_data,
	&instruments_data,
	&sample_pitch_tables_data,
	&bend_range_tables_data,
	&drum_kits_data,
	&songs_data,
	&sound_commands_data,
};

const size_t sound_link_table_count = 8;

/* how many links each of them holds (sound_symbols.txt: NAME[COUNT]), or as many entries as the code's
   index reaches past them (SOUND_LINK_REACH) */
const size_t sound_link_table_counts[] =
{
	12,    /* synth_pitch_tables */
	15,    /* part_templates */
	128,    /* instruments */
	12,    /* sample_pitch_tables */
	12,    /* bend_range_tables */
	16,    /* drum_kits */
	160,    /* songs */
	256,    /* sound_commands */
};
