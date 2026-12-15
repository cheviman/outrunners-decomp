/**
 *    Name:        tables.c
 *    Description: the tables the sound program reads by name, which runtime/src/sound_program.c sets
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

/* the tables the program reads from its data: their names, their pointers, and how many links those of
   links hold (0: values) */
const sound_table sound_tables[] =
{
	{ "layer_voices", &layer_voices_data, 0 },
	{ "synth_pitch_tables", &synth_pitch_tables_data, 12 },
	{ "part_templates", &part_templates_data, 15 },
	{ "instruments", &instruments_data, 128 },
	{ "note_codes", &note_codes_data, 0 },
	{ "velocity_levels", &velocity_levels_data, 0 },
	{ "sample_pitch_tables", &sample_pitch_tables_data, 12 },
	{ "bend_range_tables", &bend_range_tables_data, 12 },
	{ "drum_kits", &drum_kits_data, 16 },
	{ "engine_levels", &engine_levels_data, 0 },
	{ "engine_pitches", &engine_pitches_data, 0 },
	{ "engine_sweep_revs", &engine_sweep_revs_data, 0 },
	{ "tyre_noises", &tyre_noises_data, 0 },
	{ "songs", &songs_data, 160 },
	{ "sound_commands", &sound_commands_data, 256 },
};

const size_t sound_table_count = 15;
