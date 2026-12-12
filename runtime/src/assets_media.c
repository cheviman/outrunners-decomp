/**
 *    Name:        assets_media.c
 *    Description: loads the media of the game's assets: the tilesets, the sprite sheets and the sounds
 *                 samples with their headers (game/assets.h)
 *    Version:     0.1.0
 *    Created:     27-10-2026
 *    Modified:    27-10-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The files are the extractor's (extract_assets.py):
 *    - assets/tilesets: tilesets.txt (a tileset a line: its name, then the tile numbers it holds as hex
 *      ranges FIRST-LAST, in the order its PNG lays them out, 32 a row), and NAME.png, 8-bit indexes whose
 *      low 4 bits are the pens (tools/tilesets.py);
 *    - assets/sprites: sheets.txt (the sheets, a line each), NAME.png and NAME.json (its 'bits', 4 or 8, and
 *      its 'frames': where each piece is in the PNG, x, y, width, height, and the place of its graphics in
 *      the sprite chips, 'word': bank << 20 | offset, in 32-bit words). A piece is rows of words, each word
 *      8 pens of 4 bits or 4 of 8, the first pen in its top bits; a 4-bit sheet's index holds the pen in its
 *      low 4 bits (the rest are the sheet's palette slots);
 *    - assets/sound/samples: sounds.txt (the 512 sounds the notes play, tools/pcm_samples.py: their fields by
 *      name and the sample each one plays), groups.txt (the samples of each group, in their order) and the
 *      samples they name, NAME.wav (mono, 8 bits unsigned or 16).
 *    The graphics are kept by the places the game's numbers give them (a tile number, a place of the sprite
 *    chips): what no asset holds reads as the board's empty chips do, all ones.
 */
#include "game/assets.h"

#include "assets_internal.h"
#include "json.h"
#include "png.h"
#include "sound/sampler.h"

#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TILE_COUNT     0x8000u
#define TILESET_ROW    32u           /* tiles a row of a tileset's PNG */
#define SOUNDS         0x200u
#define SAMPLE_GROUPS  8u            /* a screen's sound set picks one */
#define GROUP_SIZE     0x80000u      /* samples */
#define BOTH_GROUPS    2u            /* the first groups: the sounds of both screens are in them, whatever the set */

/* ---- lines of a text ---- */

/* The words of the line at 'line' (up to a '#' or its end) into 'words': how many */
static int line_words(char *line, char **words, int room)
{
	int count = 0;
	char *hash = strchr(line, '#');

	if (hash)
		*hash = 0;
	for (char *at = strtok(line, " \t\r"); at && count < room; at = strtok(NULL, " \t\r"))
		words[count++] = at;
	return count;
}

/* The lines of 'text' one after the other: each call hands the next one (cut in place), NULL at the end */
static char *next_text_line(char **at)
{
	char *line = *at;
	char *end;

	if (!line || !*line)
		return NULL;
	end = strchr(line, '\n');
	if (end)
	{
		*end = 0;
		*at = end + 1;
	}
	else
		*at = line + strlen(line);
	return line;
}

/* ---- the tilesets ---- */

static const uint8_t *tile_pens[TILE_COUNT];

int assets_read_tilesets(const char *folder)
{
	char *text = assets_read_file(assets_path(folder, "tilesets/tilesets.txt"));
	char *cursor = text;
	char *line;
	uint32_t filled = 0;

	if (!text)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s cannot be read", assets_path(folder, "tilesets/tilesets.txt"));
		return 0;
	}
	while ((line = next_text_line(&cursor)) != NULL)
	{
		char *words[256];
		const int count = line_words(line, words, 256);
		uint32_t tiles = 0, index = 0;
		char png_path[512];
		png_image image;
		const char *wrong;
		uint8_t *pens;

		if (count < 2)
			continue;
		for (int word = 1; word < count; word++)
		{
			const unsigned long first = strtoul(words[word], NULL, 16);
			const char *dash = strchr(words[word], '-');
			const unsigned long last = dash ? strtoul(dash + 1, NULL, 16) : first;

			if (last < first || last >= TILE_COUNT)
			{
				snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "the tileset %s has tiles the board has not", words[0]);
				free(text);
				return 0;
			}
			tiles += (uint32_t)(last - first + 1);
		}
		snprintf(png_path, sizeof(png_path), "tilesets/%s.png", words[0]);
		if ((wrong = png_read(assets_path(folder, png_path), &image)) != NULL)
		{
			snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s %s", assets_path(folder, png_path), wrong);
			free(text);
			return 0;
		}
		if (image.width != TILESET_ROW * 16 || image.height < (tiles + TILESET_ROW - 1) / TILESET_ROW * 16
			|| !(pens = malloc((size_t)tiles * 256)))
		{
			snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s is not as large as its tiles", assets_path(folder, png_path));
			png_free(&image);
			free(text);
			return 0;
		}
		for (int word = 1; word < count; word++)
		{
			const uint32_t first = (uint32_t)strtoul(words[word], NULL, 16);
			const char *dash = strchr(words[word], '-');
			const uint32_t last = dash ? (uint32_t)strtoul(dash + 1, NULL, 16) : first;

			for (uint32_t tile = first; tile <= last; tile++, index++)
			{
				uint8_t *tile_out = &pens[(size_t)index * 256];
				const uint32_t left = index % TILESET_ROW * 16, top = index / TILESET_ROW * 16;

				for (int y = 0; y < 16; y++)
					for (int x = 0; x < 16; x++)
						tile_out[y * 16 + x] = image.pixels[(size_t)(top + y) * image.width + left + x] & 0x0f;
				if (tile_pens[tile])
				{
					snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "tile %04X is in two tilesets", tile);
					png_free(&image);
					free(text);
					return 0;
				}
				tile_pens[tile] = tile_out;
				filled++;
			}
		}
		png_free(&image);
	}
	free(text);
	if (filled != TILE_COUNT)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "the tilesets hold %u of the board's %u tiles", filled, TILE_COUNT);
		return 0;
	}
	return 1;
}

/* ---- the sprite sheets ---- */

typedef struct
{
	uint32_t first;
	uint32_t count;
	uint32_t *words;
} sprite_block;

typedef struct
{
	int sheet;
	int bits;
	uint32_t x, y, width, height;
	uint32_t word, words;
} sprite_piece;

static sprite_block *sprite_blocks;
static size_t sprite_block_count;
static size_t last_block;

static int by_word(const void *first, const void *second)
{
	const uint32_t one = ((const sprite_piece *)first)->word, other = ((const sprite_piece *)second)->word;

	return one < other ? -1 : one > other;
}

/* The block holding 'place', or sprite_block_count when none does */
static size_t block_of(uint32_t place)
{
	size_t low = 0, high = sprite_block_count;

	if (last_block < sprite_block_count && place - sprite_blocks[last_block].first < sprite_blocks[last_block].count)
		return last_block;
	while (low < high)
	{
		const size_t middle = (low + high) / 2;

		if (sprite_blocks[middle].first <= place)
			low = middle + 1;
		else
			high = middle;
	}
	if (low == 0 || place - sprite_blocks[low - 1].first >= sprite_blocks[low - 1].count)
		return sprite_block_count;
	return last_block = low - 1;
}

static uint32_t sprite_word(uint32_t place)
{
	const size_t block = block_of(place);

	/* (no chip holds graphics where no block is) */
	return block < sprite_block_count ? sprite_blocks[block].words[place - sprite_blocks[block].first] : 0xffffffffu;
}

/* The pieces of the sheet 'name' (its JSON) added to 'pieces' */
static int sheet_pieces(const char *folder, const char *name, int sheet, sprite_piece **pieces, size_t *count,
	size_t *room)
{
	char json_path[512];
	char *text;
	json_value *document;
	const json_value *frames, *bits;
	char error[128];

	snprintf(json_path, sizeof(json_path), "sprites/%s.json", name);
	if (!(text = assets_read_file(assets_path(folder, json_path))))
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s cannot be read", assets_path(folder, json_path));
		return 0;
	}
	document = json_parse(text, error, sizeof(error));
	free(text);
	frames = json_member(document, "frames");
	bits = json_member(document, "bits");
	if (!frames || frames->kind != JSON_ARRAY || !bits || (bits->number != 4 && bits->number != 8))
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s cannot be read%s%s", json_path, document ? "" : ": ", document ? "" : error);
		json_free(document);
		return 0;
	}
	for (size_t index = 0; index < frames->count; index++)
	{
		const json_value *frame = &frames->items[index];
		const json_value *x = json_member(frame, "x"), *y = json_member(frame, "y");
		const json_value *width = json_member(frame, "width"), *height = json_member(frame, "height");
		const char *word = json_text(frame, "word");
		sprite_piece *piece;

		if (!x || !y || !width || !height || !word)
		{
			snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s has a piece without its place", json_path);
			json_free(document);
			return 0;
		}
		if (*count == *room)
		{
			sprite_piece *grown;

			*room = *room ? *room * 2 : 4096;
			if (!(grown = realloc(*pieces, *room * sizeof(**pieces))))
			{
				json_free(document);
				return 0;
			}
			*pieces = grown;
		}
		piece = &(*pieces)[(*count)++];
		piece->sheet = sheet;
		piece->bits = (int)bits->number;
		piece->x = (uint32_t)x->number;
		piece->y = (uint32_t)y->number;
		piece->width = (uint32_t)width->number;
		piece->height = (uint32_t)height->number;
		piece->word = (uint32_t)strtoul(word, NULL, 16);
		piece->words = piece->width / (32u / (uint32_t)piece->bits) * piece->height;
	}
	json_free(document);
	return 1;
}

int assets_read_sprites(const char *folder)
{
	char *list = assets_read_file(assets_path(folder, "sprites/sheets.txt"));
	char *cursor = list;
	char *line;
	char **names = NULL;
	int sheet_count = 0, sheet_room = 0;
	sprite_piece *pieces = NULL;
	size_t piece_count = 0, piece_room = 0;
	int read = 1;

	if (!list)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s cannot be read", assets_path(folder, "sprites/sheets.txt"));
		return 0;
	}
	while (read && (line = next_text_line(&cursor)) != NULL)
	{
		char *words[2];

		if (line_words(line, words, 2) < 1)
			continue;
		if (sheet_count == sheet_room)
		{
			char **grown;

			sheet_room = sheet_room ? sheet_room * 2 : 256;
			if (!(grown = realloc(names, (size_t)sheet_room * sizeof(char *))))
				break;
			names = grown;
		}
		names[sheet_count] = words[0];
		read = sheet_pieces(folder, words[0], sheet_count, &pieces, &piece_count, &piece_room);
		sheet_count++;
	}
	/* the blocks: the places the pieces cover, one block a run of them that touch or overlap */
	if (read)
	{
		qsort(pieces, piece_count, sizeof(*pieces), by_word);
		sprite_blocks = calloc(piece_count ? piece_count : 1, sizeof(*sprite_blocks));
		read = sprite_blocks != NULL;
		for (size_t index = 0; read && index < piece_count; index++)
		{
			sprite_block *last = sprite_block_count ? &sprite_blocks[sprite_block_count - 1] : NULL;
			const uint32_t end = pieces[index].word + pieces[index].words;

			if (pieces[index].words == 0)
				continue;
			if (last && pieces[index].word <= last->first + last->count)
			{
				if (end > last->first + last->count)
					last->count = end - last->first;
				continue;
			}
			sprite_blocks[sprite_block_count].first = pieces[index].word;
			sprite_blocks[sprite_block_count].count = pieces[index].words;
			sprite_block_count++;
		}
		for (size_t block = 0; read && block < sprite_block_count; block++)
			read = (sprite_blocks[block].words = malloc((size_t)sprite_blocks[block].count * 4)) != NULL;
		if (!read)
			snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "no memory for the sprites");
	}
	/* each sheet's pieces into their blocks: their pens as the chip's words */
	for (int sheet = 0; read && sheet < sheet_count; sheet++)
	{
		char png_path[512];
		png_image image;
		const char *wrong;

		snprintf(png_path, sizeof(png_path), "sprites/%s.png", names[sheet]);
		if ((wrong = png_read(assets_path(folder, png_path), &image)) != NULL)
		{
			snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s %s", assets_path(folder, png_path), wrong);
			read = 0;
			break;
		}
		for (size_t index = 0; read && index < piece_count; index++)
		{
			const sprite_piece *piece = &pieces[index];
			const uint32_t per_word = 32u / (uint32_t)piece->bits;
			const uint32_t row_words = piece->width / per_word;
			const uint8_t mask = piece->bits == 4 ? 0x0f : 0xff;

			if (piece->sheet != sheet || piece->words == 0)
				continue;
			if (piece->x + piece->width > image.width || piece->y + piece->height > image.height)
			{
				snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s is smaller than its pieces", assets_path(folder, png_path));
				read = 0;
				break;
			}
			for (uint32_t row = 0; row < piece->height; row++)
				for (uint32_t column = 0; column < row_words; column++)
				{
					const uint8_t *pens = &image.pixels[(size_t)(piece->y + row) * image.width + piece->x + column * per_word];
					const uint32_t place = piece->word + row * row_words + column;
					uint32_t value = 0;

					for (uint32_t pen = 0; pen < per_word; pen++)
						value |= (uint32_t)(pens[pen] & mask) << (32 - (uint32_t)piece->bits * (pen + 1));
					sprite_blocks[block_of(place)].words[place - sprite_blocks[block_of(place)].first] = value;
				}
		}
		png_free(&image);
	}
	free(pieces);
	free(names);
	free(list);
	return read;
}

/* ---- the samples ---- */

/* A WAV, read once */
typedef struct
{
	char name[128];
	int8_t *values;
	uint32_t length;
} wav_sample;

static wav_sample *wavs;
static size_t wav_count;

/* Where a sample is: group * GROUP_SIZE + its place in the group. By place */
typedef struct
{
	uint32_t place;
	size_t wav;
} group_sample;

static group_sample *group_samples;
static size_t group_sample_count;

/* A sound as sounds.txt has it (its data, for each group, is made when it first plays: assets_sample) */
static struct
{
	sampler_sample fields;
	uint32_t place;      /* a sound of both screens': group * GROUP_SIZE + its place there; else its place in any */
	bool both;
} sounds[SOUNDS];

/* A WAV's samples as signed bytes (the WAV's unsigned 8 bits, or the top of its 16): NULL when it is no mono
   PCM WAV */
static int8_t *read_wav(const char *path, uint32_t *length)
{
	FILE *input = fopen(path, "rb");
	uint8_t head[12], chunk[8];
	int bits = 0, mono = 0;
	int8_t *samples = NULL;

	if (!input)
		return NULL;
	if (fread(head, 1, 12, input) != 12 || memcmp(head, "RIFF", 4) != 0 || memcmp(head + 8, "WAVE", 4) != 0)
	{
		fclose(input);
		return NULL;
	}
	while (fread(chunk, 1, 8, input) == 8)
	{
		const uint32_t size = (uint32_t)chunk[4] | (uint32_t)chunk[5] << 8 | (uint32_t)chunk[6] << 16 | (uint32_t)chunk[7] << 24;

		if (memcmp(chunk, "fmt ", 4) == 0 && size >= 16)
		{
			uint8_t format[16];

			if (fread(format, 1, 16, input) != 16)
				break;
			mono = format[0] == 1 && format[1] == 0 && format[2] == 1 && format[3] == 0;
			bits = format[14];
			if (fseek(input, (long)(size - 16 + (size & 1)), SEEK_CUR) != 0)
				break;
		}
		else if (memcmp(chunk, "data", 4) == 0 && mono && (bits == 8 || bits == 16))
		{
			uint8_t *raw = malloc(size ? size : 1);

			if (!raw || fread(raw, 1, size, input) != size)
			{
				free(raw);
				break;
			}
			*length = bits == 8 ? size : size / 2;
			for (uint32_t at = 0; at < *length; at++)
				raw[at] = (uint8_t)((bits == 8 ? raw[at] : raw[at * 2 + 1] + 0x80) ^ 0x80);
			samples = (int8_t *)raw;
			break;
		}
		else if (fseek(input, (long)(size + (size & 1)), SEEK_CUR) != 0)
			break;
	}
	fclose(input);
	return samples;
}

/* The sample 'name' of the folder's WAVs: -1 when it cannot be read */
static int64_t wav_named(const char *folder, const char *name)
{
	char path[192];
	wav_sample *grown, *wav;

	for (size_t index = 0; index < wav_count; index++)
		if (strcmp(wavs[index].name, name) == 0)
			return (int64_t)index;
	if (strlen(name) >= sizeof(wav->name) || !(grown = realloc(wavs, (wav_count + 1) * sizeof(*wavs))))
		return -1;
	wavs = grown;
	wav = &wavs[wav_count];
	strcpy(wav->name, name);
	snprintf(path, sizeof(path), "sound/samples/%s.wav", name);
	if (!(wav->values = read_wav(assets_path(folder, path), &wav->length)))
		return -1;
	return (int64_t)wav_count++;
}

static int by_place(const void *left, const void *right)
{
	const uint32_t one = ((const group_sample *)left)->place, other = ((const group_sample *)right)->place;

	return one < other ? -1 : one > other;
}

/* A line of groups.txt: GROUP PLACE NAME */
static int group_line(const char *folder, char *line)
{
	char *words[4];
	const int count = line_words(line, words, 4);
	group_sample *grown;
	unsigned long group, place;
	int64_t wav;

	if (count == 0)
		return 1;
	group = strtoul(words[0], NULL, 10);
	place = count == 3 ? strtoul(words[1], NULL, 16) : GROUP_SIZE;
	if (group >= SAMPLE_GROUPS || place >= GROUP_SIZE)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "groups.txt has a line that is no sample's");
		return 0;
	}
	if ((wav = wav_named(folder, words[2])) < 0)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "groups.txt has the sample %.128s, which cannot be read", words[2]);
		return 0;
	}
	if (!(grown = realloc(group_samples, (group_sample_count + 1) * sizeof(*group_samples))))
		return 0;
	group_samples = grown;
	group_samples[group_sample_count].place = (uint32_t)(group * GROUP_SIZE + place);
	group_samples[group_sample_count++].wav = (size_t)wav;
	return 1;
}

/* The place of a sound's sample, NAME or NAME+X (from X samples into it on), in 'group', or in any of the first
   BOTH_GROUPS when that is SAMPLE_GROUPS: -1 when it is not there */
static int64_t sample_place(char *reference, unsigned long group)
{
	char *plus = strchr(reference, '+');

	if (plus)
		*plus = 0;
	for (size_t index = 0; index < group_sample_count; index++)
	{
		const uint32_t of = group_samples[index].place / GROUP_SIZE;

		if ((group == SAMPLE_GROUPS ? of < BOTH_GROUPS : of == group)
			&& strcmp(wavs[group_samples[index].wav].name, reference) == 0)
			return (int64_t)group_samples[index].place + (plus ? strtol(plus + 1, NULL, 16) : 0);
	}
	return -1;
}

static uint8_t hex_field(const char *value, uint8_t most)
{
	return (uint8_t)(strtoul(value, NULL, 16) & most);
}

/* A line of sounds.txt: the sound's number and whose notes it is, then its fields, KEY=VALUE */
static int sound_line(char *line)
{
	char *words[32];
	const int count = line_words(line, words, 32);
	const unsigned long number = count ? strtoul(words[0], NULL, 16) : 0;
	sampler_sample sound = { 0 };
	int64_t place = -1;
	bool both;

	if (count == 0)
		return 1;
	if (count < 3 || number >= SOUNDS)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "sounds.txt has a line that is no sound");
		return 0;
	}
	both = strcmp(words[1], "both") == 0;
	for (int word = 2; word < count; word++)
	{
		const char *key = words[word];
		char *value = strchr(words[word], '=');

		if (!value)
			continue;
		*value++ = 0;
		if (strcmp(key, "loop") == 0)
			sound.loop = (uint32_t)strtoul(value, NULL, 16);
		else if (strcmp(key, "length") == 0)
			sound.length = (uint32_t)strtoul(value, NULL, 16);
		else if (strcmp(key, "vibrato") == 0)
			sound.vibrato = hex_field(value, 0xFF);
		else if (strcmp(key, "attack") == 0)
			sound.attack = hex_field(value, 0xF);
		else if (strcmp(key, "decay") == 0)
			sound.decay = hex_field(value, 0xF);
		else if (strcmp(key, "sustain") == 0)
			sound.sustain = hex_field(value, 0xF);
		else if (strcmp(key, "fade") == 0)
			sound.fade = hex_field(value, 0xF);
		else if (strcmp(key, "key_scaling") == 0)
			sound.key_scaling = hex_field(value, 0xF);
		else if (strcmp(key, "release") == 0)
			sound.release = hex_field(value, 0xF);
		else if (strcmp(key, "tremolo") == 0)
			sound.tremolo = hex_field(value, 0xF);
		else
		{
			int64_t found;

			if (strcmp(key, "sample") == 0)
				found = sample_place(value, SAMPLE_GROUPS);
			else if (strcmp(key, "group") == 0 || strcmp(key, "unplayed_group") == 0)
			{
				char *name;
				const unsigned long group = strtoul(value, &name, 10);

				found = group < SAMPLE_GROUPS && *name == ':' ? sample_place(name + 1, group) : -1;
				if (found >= 0)
					found %= GROUP_SIZE;
			}
			else if (strcmp(key, "at") == 0)
				found = (int64_t)strtoul(value, NULL, 16);
			else
				continue;
			if (found < 0 || (place >= 0 && place != found))
			{
				snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "sounds.txt: sound %03lX plays a sample that is not there", number);
				return 0;
			}
			place = found;
		}
	}
	if (place < 0 || sound.length == 0 || sound.length > 0x10000 || sound.loop >= sound.length)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "sounds.txt: sound %03lX has no sample, or no length", number);
		return 0;
	}
	sounds[number].fields = sound;
	sounds[number].place = (uint32_t)place;
	sounds[number].both = both;
	return 1;
}

/* The text of the samples' file 'name', NULL when it cannot be read */
static char *samples_list(const char *folder, const char *name)
{
	char path[64];
	char *list;

	snprintf(path, sizeof(path), "sound/samples/%s", name);
	if (!(list = assets_read_file(assets_path(folder, path))))
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s cannot be read", assets_path(folder, path));
	return list;
}

int assets_read_samples(const char *folder)
{
	char *list = samples_list(folder, "groups.txt");
	char *cursor = list;
	char *line;
	int read = list != NULL;

	while (read && (line = next_text_line(&cursor)) != NULL)
		read = group_line(folder, line);
	free(list);
	if (!read)
		return 0;
	qsort(group_samples, group_sample_count, sizeof(*group_samples), by_place);
	cursor = list = samples_list(folder, "sounds.txt");
	read = list != NULL;
	while (read && (line = next_text_line(&cursor)) != NULL)
		read = sound_line(line);
	free(list);
	return read;
}

/* 'count' values from 'place' on: the samples that lie there, silence between them */
static void copy_group_samples(int8_t *values, uint32_t place, uint32_t count)
{
	memset(values, -1, count);
	for (size_t index = 0; index < group_sample_count; index++)
	{
		const wav_sample *wav = &wavs[group_samples[index].wav];
		const uint32_t first = group_samples[index].place, end = first + wav->length;
		const uint32_t from = first > place ? first : place;
		const uint32_t to = end < place + count ? end : place + count;

		if (from < to)
			memcpy(values + (from - place), wav->values + (from - first), to - from);
	}
}

const sampler_sample *assets_sample(unsigned number, unsigned group)
{
	static sampler_sample *made[SOUNDS][SAMPLE_GROUPS];
	sampler_sample **const found = &made[number % SOUNDS][group % SAMPLE_GROUPS];
	const uint32_t length = sounds[number % SOUNDS].fields.length;
	int8_t *values;

	if (*found || length == 0)
		return *found;
	if (!(values = malloc(length)) || !(*found = malloc(sizeof(**found))))
	{
		free(values);
		return NULL;
	}
	copy_group_samples(values, sounds[number % SOUNDS].place
		+ (sounds[number % SOUNDS].both ? 0 : group % SAMPLE_GROUPS * GROUP_SIZE), length);
	**found = sounds[number % SOUNDS].fields;
	(*found)->data = values;
	return *found;
}

/* ---- the graphics for the video ---- */

const s32_graphics *assets_graphics(void)
{
	static s32_graphics graphics;

	graphics.tile_pens = tile_pens;
	graphics.tile_count = TILE_COUNT;
	graphics.sprite_word = sprite_word;
	graphics.sprite_banks = 4;
	return &graphics;
}
