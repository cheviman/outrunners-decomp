/**
 *    Name:        sound.h
 *    Description: the sound program's variables, tables, structures and functions
 *    Version:     0.1.0
 *    Created:     13-10-2026
 *    Modified:    14-12-2026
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
	const uint8_t *position;
	uint8_t delta_time_high;
	uint8_t delta_time_low;
	uint8_t meta_51_value;
	uint8_t running_status;
	uint8_t fade_volume;
	uint8_t fade_speed;
	uint8_t fade_wait;
	uint8_t fade_channel_volume;
	const uint8_t *playlist;
};

struct tyre_noise
{
	uint8_t sample;
	uint8_t pitch;
	uint8_t level;
	uint8_t duration;
};

struct key_split
{
	uint8_t top;
	uint8_t sample;
	uint8_t tune;
	uint8_t octave;
};

struct instrument
{
	uint8_t flags;
	struct key_split splits[];
};

struct drum_note
{
	uint8_t pitch;
	uint8_t timeout;
	uint8_t sample;
};

struct midi_queue
{
	uint8_t bytes[0x100];
};

/* the program's data's tables of records, by name: name[i].field */
extern const void *layer_voices_data;
#define layer_voices ((const uint8_t *)(layer_voices_data))
extern const void *synth_pitch_tables_data;
#define synth_pitch_tables ((const uint16_t *const *)synth_pitch_tables_data)
extern const void *part_templates_data;
#define part_templates ((const uint8_t *const *)part_templates_data)
extern const void *instruments_data;
#define instruments ((const struct instrument *const *)instruments_data)
extern const void *velocity_levels_data;
#define velocity_levels ((const uint8_t *)(velocity_levels_data))
extern const void *sample_pitch_tables_data;
#define sample_pitch_tables ((const uint16_t *const *)sample_pitch_tables_data)
extern const void *bend_range_tables_data;
#define bend_range_tables ((const uint8_t *const *)bend_range_tables_data)
extern const void *drum_kits_data;
#define drum_kits ((const struct drum_note *const *)drum_kits_data)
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

struct midi_screen
{
	uint8_t midi_read;
	uint8_t midi_status;
	uint8_t music_volume;
	uint16_t pitch_bends[0x10];
	uint8_t channel_controls[0x10];
};

struct sound
{
	struct midi_screen midi_screens[2];
	uint8_t sample_or_patch;
	uint8_t drum_timeout_wait;
	uint8_t drum_timeout_spare;
	uint8_t note_code;
	uint8_t note_level;
	int16_t pitch_bend;
	uint8_t drum_timeout_pass;
	struct voice *drum_timeout_cursor;
	uint8_t drum_timeout_voices_left;
	uint8_t voice_modulation;
	uint8_t drum_pitch;
	uint8_t synth_voice;
	uint8_t sampled_voices_used;
	struct voice *next_voice;
	uint8_t sets_by_screen;
	uint8_t split_tune;
	uint8_t split_octave;
	uint8_t note_number;
	struct midi_queue midi_queues[2];
	struct midi_part midi_parts[26];
	struct voice voices[30];
	uint8_t engine_sweep_on;
	uint8_t engine_sweep_wait;
	const uint8_t *engine_sweep_position;
	uint8_t engine_sweep_down;
	struct sequence_player sequence_players[16];
};

extern struct sound *sound;

/* engine.c: the engine and tyre noise of each screen's car */
void update_engine(uint8_t screen);
void start_engine(uint8_t screen);
void set_engine_pitch(uint8_t revs, uint8_t loudness, uint8_t screen);
void set_engine_sample(uint8_t screen, uint8_t sample);
void engine_sweep_tick(void);
void update_tyre_noise(uint8_t screen);
void start_tyre_noise(uint8_t screen, struct sound_screen *page, const struct tyre_noise *noise);

/* main.c: the sound program's frame: the reset, the tick, the pass and sound_init */
void sound_reset(void);
void sound_tick(void);
void sound_pass(void);
void drum_timeout_tick(void);
void sound_init(void);
void init_voice_channels(void);
void init_parts(void);

/* midi.c: the MIDI messages of each screen's queue for its parts: note on and off, pitch bend, controllers, programs; the voices they take */
void handle_midi_message(uint8_t screen);
void skip_midi_data(uint8_t screen, uint8_t first_byte);
void play_midi_message(uint8_t screen, uint8_t message_byte, struct midi_part *part);
void cut_open_hi_hat(uint8_t screen, uint8_t velocity_then_timeout, struct midi_part *part);
void take_voice(uint8_t screen, uint8_t velocity_then_timeout, struct midi_part *part);
void release_note(uint8_t screen, struct midi_part *part);
void retune_voice(struct voice *voice);
void set_voice_modulation(uint8_t screen, struct voice *voice, struct midi_part *part, uint8_t count_left);
uint8_t read_midi_byte(uint8_t screen);
void stop_flagged_voices(void);
uint16_t multiply_bytes(uint8_t factor, uint8_t value);
struct voice *reset_next_voice(void);

/* sequences.c: the sequence players and the playlist: their tick, their events into the MIDI queues, the sound commands, the music's fade */
void sequence_tick(void);
void playlist_command(const uint8_t *playlist, struct sequence_player *player, struct sound_screen *page, struct midi_queue *queue, const uint8_t **p_next_playlist, uint8_t *p_playlist_byte);
uint8_t step_player(struct sequence_player *player_address, struct sound_screen *page, uint8_t write_index, struct midi_queue *queue);
uint8_t chain_next_event(struct sequence_player *player, uint8_t data_byte);
void clear_player_end_flag(struct sound_screen *page);
void poll_sound_commands(void);
void take_sound_command(struct sequence_player *player_address, struct sound_screen *page, uint8_t command);
void start_sound(struct sequence_player *player, uint8_t command);
void start_song(struct sequence_player *player, uint8_t song);
void start_sequence(const uint8_t *header, struct sequence_player *player);
struct sequence_player *select_channel_player(const uint8_t *header, struct sequence_player *player);
struct sequence_player *clear_player(struct sequence_player *player);
uint8_t fade_music_volume(struct sequence_player *player, struct sound_screen *page, uint8_t write_index, struct midi_queue *queue);
uint8_t fade_player_volume(struct sequence_player *player, struct sound_screen *page, uint8_t write_index, struct midi_queue *queue);

/* voices.c: the synthesizer's voices: starting a note, retuning, stopping, their volume and patches */
void start_synth_note(uint8_t note, uint16_t midi_channel, uint16_t *pitch_bends);
void retune_synth_voice(struct voice *voice, uint8_t layer_voice);
void stop_synth_voice(struct voice *voice);
void apply_synth_music_volume(uint8_t layer_voice, struct voice *voice_field, struct midi_part *part);
void apply_synth_channel_volume(uint8_t layer_voice, struct voice *voice_field, struct midi_part *part);

#endif
