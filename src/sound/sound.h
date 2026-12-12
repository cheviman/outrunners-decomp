/**
 *    Name:        sound.h
 *    Description: the sound program's variables, tables, structures and functions
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the sound program decompiled into C by
 *    tools/decompile_sound.py, with the names of sound_symbols.txt.
 */
#ifndef ORUNNERS_SOUND_H
#define ORUNNERS_SOUND_H

#include "sound/support.h"
#include "sound/layer.h"

/* the program's data */
extern const void *note_codes_data;
#define note_codes ((const uint8_t *)note_codes_data)
extern const void *engine_levels_data;
#define engine_levels ((const uint8_t *)engine_levels_data)

/* the sound program's structures */
#pragma pack(push, 1)
struct midi_part
{
	uint8_t flags;
	uint8_t midi_channel;
	uint8_t volume;
	uint8_t program;
	uint8_t transpose;
	uint8_t pad_05[0x1];
	uint8_t lfo_frequency;
	uint8_t pad_07[0x1];
	uint8_t effective_volume;
	uint8_t bend_range;
};

struct voice
{
	uint8_t flags;
	uint8_t layer_voice;
	uint8_t note;
	uint8_t midi_channel;
	uint8_t drum_timeout;
	uint8_t level;
	uint8_t allocation_order;
	uint8_t tune;
	uint8_t octave_shift;
};

struct sequence_player
{
	uint8_t flags;
	uint8_t pad_01[0x1];
	uint16_t position;
	uint8_t pad_04[0x2];
	uint8_t delta_time_high;
	uint8_t delta_time_low;
	uint8_t pad_08[0x2];
	uint8_t meta_51_value;
	uint8_t pad_0B[0x9];
	uint8_t running_status;
	uint8_t fade_volume;
	uint8_t pad_16[0x2];
	uint8_t fade_speed;
	uint8_t fade_wait;
	uint8_t fade_channel_volume;
	uint8_t data_page;
	uint8_t pad_1C[0x4];
	uint16_t playlist;
	uint8_t pad_22[0xDE];
};

struct screen_page
{
	uint8_t command;
	uint8_t pad_01[0x8];
	uint8_t playlist_choice_1;
	uint8_t playlist_choice_2;
	uint8_t player_end_flag;
	uint8_t pad_0C[0x4];
	uint8_t engine_revs;
	uint8_t engine_state;
	uint8_t engine_requests;
	uint8_t engine_sample;
	uint8_t engine_loudness;
	uint8_t pad_15[0x3];
	uint8_t tyre_noise;
	uint8_t tyre_noise_sample;
	uint8_t pad_1A[0x2];
	uint8_t tyre_noise_time;
	uint8_t tyre_noise_off;
	uint8_t pad_1E[0x22];
	uint8_t tick_countdown;
	uint8_t pad_41[0x17];
	uint8_t midi_write;
	uint8_t midi_count;
	uint8_t pad_5A[0xA6];
};

struct tyre_noise
{
	uint8_t sample;
	uint8_t pitch;
	uint8_t level;
	uint8_t duration;
};

struct midi_queue
{
	uint8_t bytes[0x100];
};

#pragma pack(pop)

_Static_assert(sizeof(struct midi_part) == 0xA, "struct midi_part has the size of the game's blocks");
_Static_assert(sizeof(struct voice) == 0x9, "struct voice has the size of the game's blocks");
_Static_assert(sizeof(struct sequence_player) == 0x100, "struct sequence_player has the size of the game's blocks");
_Static_assert(sizeof(struct screen_page) == 0x100, "struct screen_page has the size of the game's blocks");
_Static_assert(sizeof(struct tyre_noise) == 0x4, "struct tyre_noise has the size of the program's data's records");
_Static_assert(sizeof(struct midi_queue) == 0x100, "struct midi_queue has the size of the game's blocks");

/* the program's data's tables of records, by name: name[i].field */
extern const void *layer_voices_data;
#define layer_voices ((const uint8_t *)(layer_voices_data))
extern const void *synth_pitch_tables_data;
#define synth_pitch_tables ((const uint16_t *const *)synth_pitch_tables_data)
extern const void *part_templates_data;
#define part_templates ((const uint8_t *const *)part_templates_data)
extern const void *instruments_data;
#define instruments ((const uint8_t *const *)instruments_data)
extern const void *velocity_levels_data;
#define velocity_levels ((const uint8_t *)(velocity_levels_data))
extern const void *sample_pitch_tables_data;
#define sample_pitch_tables ((const uint16_t *const *)sample_pitch_tables_data)
extern const void *bend_range_tables_data;
#define bend_range_tables ((const uint8_t *const *)bend_range_tables_data)
extern const void *drum_kits_data;
#define drum_kits ((const uint8_t *const *)drum_kits_data)
extern const void *engine_pitches_data;
#define engine_pitches ((const uint16_t *)(engine_pitches_data))
extern const void *engine_sweep_revs_data;
#define engine_sweep_revs ((const uint8_t *)(engine_sweep_revs_data))
extern const void *tyre_noises_data;
#define tyre_noises ((const struct tyre_noise *)(tyre_noises_data))
extern const void *songs_data;
#define songs ((const uint8_t *const *)songs_data)
extern const void *sound_commands_data;
#define sound_commands ((const uint8_t *const *)sound_commands_data)

/* The sound program's state: the RAM it shares with the game (8 KB), laid out as the original had it, its
   variables and its arrays of structures at their places. The code reaches it through sound:
   sound->voices[n].note (runtime/src/sound_data.c) */
#pragma pack(push, 1)
struct sound
{
	uint8_t shared_ram_start;
	uint8_t pad_E001[0x1];
	uint8_t screen_1_midi_read;
	uint8_t pad_E003[0x5];
	uint8_t screen_1_midi_status;
	uint8_t pad_E009[0x4];
	uint8_t sample_or_patch;
	uint8_t pad_E00E[0x2];
	uint8_t drum_timeout_wait;
	uint8_t drum_timeout_spare;
	uint8_t note_code;
	uint8_t note_level;
	int16_t pitch_bend;
	uint8_t pad_E016[0x1];
	uint8_t drum_timeout_pass;
	uint16_t drum_timeout_cursor;
	uint8_t drum_timeout_voices_left;
	uint8_t voice_modulation;
	uint8_t screen_1_music_volume;
	uint8_t drum_pitch;
	uint8_t synth_voice;
	uint8_t sampled_voices_used;
	uint8_t pad_E020[0x8];
	uint16_t next_voice;
	uint8_t sets_by_screen;
	uint8_t split_tune;
	uint8_t split_octave;
	uint8_t note_number;
	uint8_t pad_E02E[0x12];
	uint16_t screen_1_pitch_bends[0x10];
	uint8_t screen_1_channel_controls[0x10];
	uint8_t pad_E070[0x12];
	uint8_t screen_2_midi_read;
	uint8_t pad_E083[0x5];
	uint8_t screen_2_midi_status;
	uint8_t pad_E089[0x13];
	uint8_t screen_2_music_volume;
	uint8_t pad_E09D[0x23];
	uint16_t screen_2_pitch_bends[0x10];
	uint8_t screen_2_channel_controls[0x10];
	uint8_t pad_E0F0[0x10];
	struct midi_queue midi_queues[2];
	struct midi_part midi_parts[26];
	uint8_t pad_E404[0xC];
	union
	{
		struct voice voices[30];
		struct
		{
			uint8_t pad_to_voice_0_layer_voice[0x1];
			uint8_t voice_0_layer_voice;
			uint8_t voice_0_note;
			uint8_t voice_0_midi_channel;
			uint8_t voice_0_drum_timeout;
			uint8_t pad_to_voice_0_allocation_order[0x1];
			uint8_t voice_0_allocation_order;
		};
	};
	uint8_t pad_E51E[0x1E2];
	union
	{
		struct screen_page screen_pages[2];
		struct
		{
			uint8_t screen_1_command;
			uint8_t pad_to_screen_1_engine_revs[0xF];
			uint8_t screen_1_engine_revs;
			uint8_t screen_1_engine_state;
			uint8_t screen_1_engine_requests;
			uint8_t screen_1_engine_sample;
			uint8_t screen_1_engine_loudness;
			uint8_t pad_to_screen_1_tyre_noise[0x3];
			uint8_t screen_1_tyre_noise;
			uint8_t screen_1_tyre_noise_sample;
			uint8_t pad_to_screen_1_tyre_noise_time[0x2];
			uint8_t screen_1_tyre_noise_time;
			uint8_t screen_1_tyre_noise_off;
			uint8_t pad_to_screen_1_tick_countdown[0x22];
			uint8_t screen_1_tick_countdown;
			uint8_t pad_to_screen_1_midi_write[0x17];
			uint8_t screen_1_midi_write;
			uint8_t screen_1_midi_count;
			uint8_t pad_to_engine_sweep_on[0x26];
			uint8_t engine_sweep_on;
			uint8_t engine_sweep_wait;
			uint8_t pad_to_engine_sweep_position[0x2];
			uint16_t engine_sweep_position;
			uint8_t engine_sweep_down;
			uint8_t pad_to_screen_2_command[0x79];
			uint8_t screen_2_command;
			uint8_t pad_to_screen_2_engine_revs[0xF];
			uint8_t screen_2_engine_revs;
			uint8_t screen_2_engine_state;
			uint8_t screen_2_engine_requests;
			uint8_t screen_2_engine_sample;
			uint8_t screen_2_engine_loudness;
			uint8_t pad_to_screen_2_tyre_noise[0x3];
			uint8_t screen_2_tyre_noise;
			uint8_t screen_2_tyre_noise_sample;
			uint8_t pad_to_screen_2_tyre_noise_time[0x2];
			uint8_t screen_2_tyre_noise_time;
			uint8_t screen_2_tyre_noise_off;
			uint8_t pad_to_screen_2_midi_write[0x3A];
			uint8_t screen_2_midi_write;
			uint8_t screen_2_midi_count;
		};
	};
	union
	{
		struct sequence_player sequence_players[16];
		struct
		{
			uint8_t screen_1_music_flags;
			uint8_t pad_to_screen_2_music_flags[0x7FF];
			uint8_t screen_2_music_flags;
		};
	};
	uint8_t pad_F900[0x6FF];
	uint8_t sound_hold;
};
#pragma pack(pop)
_Static_assert(sizeof(struct sound) == 0x2000, "struct sound is the RAM it shares");
_Static_assert(offsetof(struct sound, midi_queues) == 0x100, "midi_queues at its place in the RAM it shares");
_Static_assert(offsetof(struct sound, midi_parts) == 0x300, "midi_parts at its place in the RAM it shares");
_Static_assert(offsetof(struct sound, voices) == 0x410, "voices at its place in the RAM it shares");
_Static_assert(offsetof(struct sound, screen_pages) == 0x700, "screen_pages at its place in the RAM it shares");
_Static_assert(offsetof(struct sound, sequence_players) == 0x900, "sequence_players at its place in the RAM it shares");
extern struct sound *sound;

/* the links into the program's data of a sequence_player the C keeps as pointers (memory.STATE_HOST_FIELD_LINKS) */
struct sequence_player_host
{
	const uint8_t *position;    /* 02 */
	const uint8_t *playlist;    /* 20 */
};

/* the links into the state the C keeps as pointers where the original holds an address
   (memory.STATE_HOST_LINKS): sound_project puts their addresses into the state's bytes, where the
   game reads them, and sound_unproject takes them back (runtime/src/sound_schedule.c, around each run
   of the program) */
struct sound_host
{
	struct voice *drum_timeout_cursor;    /* E018: 4 bytes into it */
	struct voice *next_voice;    /* E028 */
	const uint8_t *engine_sweep_position;    /* E784: into engine_sweep_revs */
	struct sequence_player_host sequence_players[0x10u];    /* by the sequence_players' order */
};

extern struct sound_host *sound_host;

/* the host record of the sequence_player 'record' points at */
static inline struct sequence_player_host *sequence_player_host(const struct sequence_player *record)
{
	return &sound_host->sequence_players[record - sound->sequence_players];
}

void sound_project(void);
void sound_unproject(void);

/* engine.c: the engine and tyre noise of each screen's car */
void update_engine_screen_1(void);
void update_engine_screen_2(void);
void start_engine(uint8_t screen);
void set_engine_pitch(uint16_t revs_and_loudness, uint8_t screen);
void set_engine_sample(uint8_t screen, uint8_t sample);
void engine_sweep_tick(void);
void update_tyre_noise_screen_1(void);
void update_tyre_noise_screen_2(void);
void start_tyre_noise(uint8_t screen, struct screen_page *page, const struct tyre_noise *noise);

/* main.c: the sound program's frame: the reset, the tick, the pass and sound_init */
void sound_reset(void);
void sound_tick(void);
void sound_pass(void);
void drum_timeout_tick(void);
void sound_init(void);
void init_voice_channels(void);
void init_parts(void);

/* midi.c: the MIDI messages of each screen's queue for its parts: note on and off, pitch bend, controllers, programs; the voices they take */
void handle_midi_message_screen_1(void);
void skip_midi_data_screen_1(uint8_t first_byte);
void play_midi_message_screen_1(uint8_t message_byte, struct midi_part *part);
void cut_open_hi_hat_screen_1(uint8_t velocity_then_timeout, struct midi_part *part);
void take_voice_screen_1(uint8_t velocity_then_timeout, struct midi_part *part);
void release_note_screen_1(struct midi_part *part);
void retune_voice_screen_1(struct voice *voice);
void set_voice_modulation_screen_1(struct voice *voice, struct midi_part *part, uint16_t *p_voices_left, struct voice **p_voice);
void read_midi_byte_screen_1(uint16_t *p_midi_byte_copy, uint8_t *p_midi_byte);
void stop_flagged_voices(void);
uint16_t multiply_bytes(uint16_t factor, uint16_t value);
struct voice *reset_next_voice(void);
void handle_midi_message_screen_2(void);
void skip_midi_data_screen_2(uint8_t first_byte);
void play_midi_message_screen_2(uint8_t message_byte, struct midi_part *part);
void cut_open_hi_hat_screen_2(uint8_t velocity_then_timeout, struct midi_part *part);
void take_voice_screen_2(uint8_t velocity_then_timeout, struct midi_part *part);
void release_note_screen_2(struct midi_part *part);
void retune_voice_screen_2(struct voice *voice);
void set_voice_modulation_screen_2(struct voice *voice, struct midi_part *part, uint16_t *p_voices_left, struct voice **p_voice);
void read_midi_byte_screen_2(uint16_t *p_midi_byte_copy, uint8_t *p_midi_byte);

/* sequences.c: the sequence players and the playlist: their tick, their events into the MIDI queues, the sound commands, the music's fade */
void sequence_tick(void);
void playlist_command(const uint8_t *playlist, struct sequence_player *player, struct screen_page *page, struct midi_queue *queue, const uint8_t **p_next_playlist, uint8_t *p_playlist_byte);
uint8_t step_player(struct sequence_player *player_address, struct screen_page *page, uint8_t write_index, struct midi_queue *queue);
uint8_t chain_next_event(struct sequence_player *player, uint8_t data_byte);
void clear_player_end_flag(struct screen_page *page);
void poll_sound_commands(void);
void take_sound_command(struct sequence_player *player_address, struct screen_page *page, uint8_t command);
void start_sound(struct sequence_player *player, uint8_t command);
void start_song(struct sequence_player *player, uint8_t song);
void start_sequence(const uint8_t *header, struct sequence_player *player);
void select_channel_player(const uint8_t *header, struct sequence_player *player, const uint8_t **p_effect_header, struct sequence_player **p_player);
struct sequence_player *clear_player(struct sequence_player *player);
uint8_t fade_music_volume(struct sequence_player *player, struct screen_page *page, uint8_t write_index, struct midi_queue *queue);
uint8_t fade_player_volume(struct sequence_player *player, struct screen_page *page, uint8_t write_index, struct midi_queue *queue);
const uint8_t *next_sequence_byte(const uint8_t *position, struct sequence_player *player);

/* voices.c: the synthesizer's voices: starting a note, retuning, stopping, their volume and patches */
void start_synth_note(uint8_t note, uint16_t midi_channel, uint16_t *pitch_bends);
void retune_synth_voice(struct voice *voice, uint8_t layer_voice);
void stop_synth_voice(struct voice *voice);
void apply_synth_music_volume(uint8_t layer_voice, struct voice *voice_field, struct midi_part *part);
void apply_synth_channel_volume(uint8_t layer_voice, struct voice *voice_field, struct midi_part *part);

#endif
