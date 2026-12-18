/**
 *    Name:        assets.c
 *    Description: loads the game's assets from their files and finds the data an address of the game
 *                 reaches (game/assets.h)
 *    Version:     0.1.0
 *    Created:     27-10-2026
 *    Modified:    18-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The program's data is assets/data: layout.json lists its pieces in the order of their addresses (name,
 *    address, size, format, and the file and section that hold it, or a fill), names.txt the address of
 *    every name a piece may give for an address. The formats are the extractor's (tools/core/data_formats.py
 *    and tools/core/formats/typed.py): 'words' (16-bit hex), 'bytes' (hex), 'fill' ('bytes' and 'fill XX N'
 *    lines) and 'typed TYPE' (a layout line, then values or records in columns; an address may be a name,
 *    or name+0xNN, and a link what the game keeps: a function name(), a record kind:name, a value of an
 *    array array[0xNN]). The code ('kept' pieces) is no asset: the C replaces it. The tables of links and the
 *    records with links the C reads as pointers (game_link_tables, game_record_kinds) are made once from the
 *    pieces, in the host's memory (read_links, rom_view); the pieces keep the chips' bytes.
 */
#include "game/assets.h"

#include "game/support.h"
#include "assets_internal.h"
#include "json.h"
#include "png.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* A link a piece holds as what it is (tools/core/formats/links.py): a function's number (enum game_function); the
   record of a kind at an address of the program's data, or the data there (ROM_RECORD_NONE); a value of an array (enum
   asset_array) by its index */
typedef enum
{
	LINK_FUNCTION,
	LINK_RECORD,
	LINK_ARRAY
} link_what;

typedef struct
{
	uint32_t at;        /* where it lies in the piece */
	link_what what;
	unsigned of;        /* the record's kind, the array */
	uint32_t value;     /* the function's number, the record's address, the index */
} piece_link;

/* A piece of the program's data: its values in the host's order at the width the asset gives each (a 24-bit
   value and the byte after it one 32-bit word, as the C reads them), and where each one lies (units: for each
   byte its value's width and its place in it as the V70 holds it, low byte first, UNIT(); 0 for a byte; NULL
   when the piece is bytes only) */
typedef struct
{
	uint32_t address;
	uint32_t size;
	uint8_t *data;
	uint8_t *units;
	piece_link *links;    /* those its values hold, in the order of their places */
	size_t link_count;
} piece;

#define UNIT(width, place) ((uint8_t)((width) << 4 | (place)))
#define UNIT_WIDTH(unit) ((unit) >> 4)
#define UNIT_PLACE(unit) ((unit) & 0xf)

typedef struct
{
	char *name;
	uint32_t address;
} named_address;

/* a text file of sections, read once: its sections' names and where their lines are */
typedef struct
{
	char *path;
	char *text;
	size_t count;
	char **names;
	char **bodies;    /* each section's lines, ended with a 0 where the next header starts */
} section_file;

/* the pieces of a program's data and the names its files may give for addresses: the V70's (assets/data)
   and the sound program's (assets/sound/data, by their offsets in its chip) */
typedef struct
{
	const char *folder;
	piece *pieces;
	size_t count;
	size_t last;
	size_t bytes;
	named_address *names;
	size_t name_count;
} data_region;

static data_region program = { .folder = "data" }, sound = { .folder = "sound/data" };
static data_region *reading = &program;    /* the region whose files are being read (address_of_name) */
static named_address *functions;    /* the functions' names and numbers (functions.txt) */
static size_t function_count;
static section_file *files;
static size_t file_count;
char assets_problem[ASSETS_PROBLEM_SIZE];

/* ---- files ---- */

char *assets_read_file(const char *path)
{
	FILE *input = fopen(path, "rb");
	long size;
	char *text;

	if (!input)
		return NULL;
	if (fseek(input, 0, SEEK_END) != 0 || (size = ftell(input)) < 0 || fseek(input, 0, SEEK_SET) != 0
		|| !(text = malloc((size_t)size + 1)))
	{
		fclose(input);
		return NULL;
	}
	if (fread(text, 1, (size_t)size, input) != (size_t)size)
	{
		free(text);
		fclose(input);
		return NULL;
	}
	fclose(input);
	text[size] = 0;
	return text;
}

const char *assets_path(const char *folder, const char *path)
{
	static char buffer[1024];

	snprintf(buffer, sizeof(buffer), "%s/%s", folder, path);
	return buffer;
}

/* A file of sections, from the cache or read now: "======== NAME (ADDRESS, format) ========" starts each */
static section_file *sections_of(const char *folder, const char *path)
{
	section_file *file;
	char *line;
	size_t room = 0;

	for (size_t index = 0; index < file_count; index++)
		if (strcmp(files[index].path, path) == 0)
			return &files[index];
	file = realloc(files, (file_count + 1) * sizeof(*files));
	if (!file)
		return NULL;
	files = file;
	file = &files[file_count];
	memset(file, 0, sizeof(*file));
	if (!(file->text = assets_read_file(assets_path(folder, path))) || !(file->path = malloc(strlen(path) + 1)))
		return NULL;
	strcpy(file->path, path);
	file_count++;
	for (line = file->text; *line;)
	{
		char *end = strchr(line, '\n');
		char *next = end ? end + 1 : line + strlen(line);

		if (strncmp(line, "======== ", 9) == 0)
		{
			char *name = line + 9;
			char *name_end = name;

			while (*name_end && !isspace((unsigned char)*name_end))
				name_end++;
			if (file->count == room)
			{
				char **grown_names, **grown_bodies;

				room = room ? room * 2 : 32;
				grown_names = realloc(file->names, room * sizeof(char *));
				if (grown_names)
					file->names = grown_names;
				grown_bodies = realloc(file->bodies, room * sizeof(char *));
				if (grown_bodies)
					file->bodies = grown_bodies;
				if (!grown_names || !grown_bodies)
					return NULL;
			}
			*name_end = 0;
			file->names[file->count] = name;
			file->bodies[file->count] = next;
			file->count++;
			*line = 0;    /* (the section before ends here) */
		}
		line = next;
	}
	return file;
}

static const char *section_body(section_file *file, const char *name)
{
	for (size_t index = 0; index < file->count; index++)
		if (strcmp(file->names[index], name) == 0)
			return file->bodies[index];
	return NULL;
}

/* ---- names ---- */

static int by_name(const void *first, const void *second)
{
	return strcmp(((const named_address *)first)->name, ((const named_address *)second)->name);
}

/* A region's file of names, NAME NUMBER lines (hex), into 'names', sorted */
static int read_names(const char *folder, const data_region *region, const char *file, named_address **names,
                      size_t *count)
{
	char path[256];
	char *text;
	char *line;
	size_t room = 0;

	snprintf(path, sizeof(path), "%s/%s", region->folder, file);
	if (!(text = assets_read_file(assets_path(folder, path))))
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s cannot be read", assets_path(folder, path));
		return 0;
	}
	for (line = text; *line;)
	{
		char *end = strchr(line, '\n');
		char name[256];
		unsigned long address;

		if (end)
			*end = 0;
		if (line[0] != '#' && sscanf(line, "%255s %lx", name, &address) == 2)
		{
			if (*count == room)
			{
				named_address *grown;

				room = room ? room * 2 : 1024;
				if (!(grown = realloc(*names, room * sizeof(*grown))))
					return 0;
				*names = grown;
			}
			if (!((*names)[*count].name = malloc(strlen(name) + 1)))
				return 0;
			strcpy((*names)[*count].name, name);
			(*names)[*count].address = (uint32_t)address;
			(*count)++;
		}
		line = end ? end + 1 : line + strlen(line);
	}
	free(text);
	qsort(*names, *count, sizeof(**names), by_name);
	return 1;
}

/* The address 'token' stands for (name, name+0xNN) in the names of the region being read, or -1 */
static int64_t address_of_name(const char *token)
{
	char name[256];
	const char *plus = strchr(token, '+');
	size_t length = plus ? (size_t)(plus - token) : strlen(token);
	named_address key;
	const named_address *found;

	if (length >= sizeof(name))
		return -1;
	memcpy(name, token, length);
	name[length] = 0;
	key.name = name;
	found = bsearch(&key, reading->names, reading->name_count, sizeof(*reading->names), by_name);
	if (!found)
		return -1;
	return (int64_t)found->address + (plus ? strtoll(plus + 1, NULL, 16) : 0);
}

/* The functions' numbers (functions.txt), which have to be this game's */
static int read_functions(const char *folder, const data_region *region)
{
	if (!read_names(folder, region, "functions.txt", &functions, &function_count))
		return 0;
	if (function_count + 1 != game_function_count)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "the assets are of another version of the game (%u functions, not %u)",
		         (unsigned)function_count, (unsigned)game_function_count - 1u);
		return 0;
	}
	return 1;
}

/* ---- the formats ---- */

/* The next token of the line at *at (up to a comment or the line's end) into 'token': false at the end. A
   quoted string is one token, with its quotes, whatever it holds */
static int next_token(const char **at, char *token, size_t size)
{
	const char *start = *at;
	size_t length;

	while (*start == ' ' || *start == '\t' || *start == '\r')
		start++;
	/* ('#' starts the comment, unless a hex digit follows it: a colour, #RRGGBB) */
	if (*start == 0 || *start == '\n' || (*start == '#' && !isxdigit((unsigned char)start[1])))
	{
		*at = start;
		return 0;
	}
	if (*start == '"')
	{
		for (length = 1; start[length] && start[length] != '\n' && start[length] != '"'; length++)
			if (start[length] == '\\' && start[length + 1] && start[length + 1] != '\n')
				length++;
		if (start[length] == '"')
			length++;
	}
	else
		for (length = 0; start[length] && !isspace((unsigned char)start[length]); length++)
			;
	if (length >= size)
		length = size - 1;
	memcpy(token, start, length);
	token[length] = 0;
	*at = start + length;
	while (**at && !isspace((unsigned char)**at))
		(*at)++;
	return 1;
}

static const char *next_line(const char *at)
{
	const char *end = strchr(at, '\n');

	return end ? end + 1 : at + strlen(at);
}

typedef struct
{
	uint8_t *out;
	uint32_t size;
	uint32_t at;
	const char *piece;
	uint8_t *units;    /* the piece's (piece's units), made at its first value wider than a byte */
	piece_link *links;    /* the piece's */
	size_t link_count, link_room;
} writer;

/* A value of 'bytes' as the V70 holds it, the low byte first (the piece goes to the host's order once it is
   whole: host_order) */
static int put(writer *into, uint64_t value, int bytes)
{
	if (into->at + (uint32_t)bytes > into->size)
	{
		snprintf(assets_problem, sizeof(assets_problem), "the asset %s holds more than its %u bytes", into->piece, into->size);
		return 0;
	}
	if (bytes > 1 && !into->units && !(into->units = calloc((size_t)into->size + 1u, 1)))
	{
		snprintf(assets_problem, sizeof(assets_problem), "no memory for the asset %s", into->piece);
		return 0;
	}
	for (int index = 0; index < bytes; index++)
	{
		if (bytes > 1)
			into->units[into->at] = UNIT(bytes, index);
		into->out[into->at++] = (uint8_t)(value >> (8 * index));
	}
	return 1;
}

/* A piece once its values are in: a 24-bit value and the byte after it are one 32-bit word, as the C reads
   them (dj_messages, radio_songs: an address and a byte); on a big-endian processor each value's bytes go the
   other way round, as the C reads them there */
static void host_order(piece *into)
{
	if (!into->units)
		return;
	for (uint32_t at = 0; at + 3 < into->size; at++)
		if (into->units[at] == UNIT(3, 0) && into->units[at + 3] == 0)
			for (int index = 0; index < 4; index++)
				into->units[at + index] = UNIT(4, index);
#if S32_HOST_BIG_ENDIAN
	for (uint32_t at = 0; at < into->size; at++)
	{
		const int width = UNIT_WIDTH(into->units[at]);
		if (width < 2 || UNIT_PLACE(into->units[at]) != 0 || at + (uint32_t)width > into->size)
			continue;
		for (int low = 0, high = width - 1; low < high; low++, high--)
		{
			const uint8_t byte = into->data[at + low];
			into->data[at + low] = into->data[at + high];
			into->data[at + high] = byte;
		}
	}
#endif
}

static int hex_values(writer *into, const char *body, int bytes, int keyword)
{
	char token[64];

	for (const char *line = body; *line; line = next_line(line))
	{
		const char *at = line;

		if (keyword)
		{
			if (!next_token(&at, token, sizeof(token)))
				continue;
			if (strcmp(token, "fill") == 0)
			{
				char value[8], count[16];

				if (!next_token(&at, value, sizeof(value)) || !next_token(&at, count, sizeof(count)))
					return 0;
				for (long index = strtol(count, NULL, 10); index > 0; index--)
					if (!put(into, strtoul(value, NULL, 16), 1))
						return 0;
				continue;
			}
			if (strcmp(token, "bytes") != 0)
			{
				snprintf(assets_problem, sizeof(assets_problem), "the asset %s has a line this format does not take", into->piece);
				return 0;
			}
		}
		while (next_token(&at, token, sizeof(token)))
			if (!put(into, strtoul(token, NULL, 16), bytes))
				return 0;
	}
	return 1;
}

/* A quoted string (typed.py string_text: \" \\ and \xNN escapes) and the 0 that closes it */
static int text_value(writer *into, const char *token)
{
	const size_t length = strlen(token);

	if (length < 2 || token[0] != '"' || token[length - 1] != '"')
	{
		snprintf(assets_problem, sizeof(assets_problem), "the asset %s has a text without its quotes: %s", into->piece, token);
		return 0;
	}
	for (size_t at = 1; at < length - 1;)
	{
		unsigned long byte = (unsigned char)token[at];

		if (token[at] == '\\' && token[at + 1] == 'x')
		{
			char digits[3] = { token[at + 2], token[at + 3], 0 };

			byte = strtoul(digits, NULL, 16);
			at += 4;
		}
		else if (token[at] == '\\')
		{
			byte = (unsigned char)token[at + 1];
			at += 2;
		}
		else
			at++;
		if (!put(into, byte, 1))
			return 0;
	}
	return put(into, 0, 1);
}

/* A 16-bit colour from #RRGGBB (a '+' after it: bit 15), five bits a component (typed.py color_value): as
   the palette RAM holds it, or in the palette window's alternate format (the low bit of blue, green and red
   in bits 14-12, the rest 4:4:4) */
static int color_value(writer *into, const char *token, int alternate)
{
	unsigned red, green, blue, value;
	char parts[3][3] = { { token[1], token[2], 0 }, { token[3], token[4], 0 }, { token[5], token[6], 0 } };

	if (token[0] != '#' || strlen(token) < 7 || (strlen(token) > 7 && strcmp(token + 7, "+") != 0))
	{
		snprintf(assets_problem, sizeof(assets_problem), "the asset %s has %s where a colour goes", into->piece, token);
		return 0;
	}
	red = (unsigned)strtoul(parts[0], NULL, 16) >> 3;
	green = (unsigned)strtoul(parts[1], NULL, 16) >> 3;
	blue = (unsigned)strtoul(parts[2], NULL, 16) >> 3;
	if (alternate)
		value = (red & 1u) << 12 | (green & 1u) << 13 | (blue & 1u) << 14 | (red >> 1) | (green >> 1) << 4 | (blue >> 1) << 8;
	else
		value = red | green << 5 | blue << 10;
	if (token[7] == '+')
		value |= 0x8000u;
	return put(into, value, 2);
}

/* What the text of a link says (name(), kind:name, array[0xNN], jump:array[0xNN]: tools/core/formats/links.py), its
   place apart; 0 where the token is no link, or one of something this game has not */
static int link_of(const char *token, piece_link *link)
{
	char name[256];
	const char *jump = strncmp(token, "jump:", 5) == 0 ? token + 5 : token;
	const size_t length = strcspn(jump, "([:");
	const char *rest = jump + length;

	if (length >= sizeof(name))
		return 0;
	memcpy(name, jump, length);
	name[length] = 0;
	if (strcmp(rest, "()") == 0)
	{
		const named_address key = { name, 0u };
		const named_address *found = bsearch(&key, functions, function_count, sizeof(*functions), by_name);

		link->what = LINK_FUNCTION;
		link->of = 0u;
		link->value = found ? found->address : 0u;
		return found != NULL && found->address < game_function_count;
	}
	if (rest[0] == '[')
	{
		/* (a jump of a list is to the record of that index: the pointer to it) */
		link->what = LINK_ARRAY;
		link->value = (uint32_t)strtoul(rest + 1, NULL, 0);
		for (link->of = 1u; link->of < asset_array_count && strcmp(asset_array_names[link->of], name) != 0; link->of++)
			;
		return link->of < asset_array_count && asset_array_value(link->of, link->value) != NULL;
	}
	if (rest[0] == ':')
	{
		const int64_t address = isdigit((unsigned char)rest[1]) ? strtoll(rest + 1, NULL, 0) : address_of_name(rest + 1);

		link->what = LINK_RECORD;
		link->value = (uint32_t)address;
		link->of = ROM_RECORD_NONE;
		if (strcmp(name, "data") == 0)
			return address >= 0;
		for (link->of = 0u; link->of < game_record_kind_count && strcmp(game_record_kinds[link->of].name, name) != 0; link->of++)
			;
		return link->of < game_record_kind_count && address >= 0;
	}
	return 0;
}

/* Notes the link where the piece's next value goes */
static int put_link(writer *into, piece_link link)
{
	if (into->link_count == into->link_room)
	{
		piece_link *grown = realloc(into->links, (into->link_room ? into->link_room * 2 : 16) * sizeof(*grown));

		if (!grown)
		{
			snprintf(assets_problem, sizeof(assets_problem), "no memory for the asset %s", into->piece);
			return 0;
		}
		into->links = grown;
		into->link_room = into->link_room ? into->link_room * 2 : 16;
	}
	link.at = into->at;
	into->links[into->link_count++] = link;
	return 1;
}

/* A value of a typed piece as the bytes of its type: a number (0x.. or decimal, with a sign), a name, a
   quoted string (text), a colour, or a link: its number, index or address, and what it is beside it (put_link) */
static int typed_value(writer *into, const char *token, const char *type)
{
	const int bytes = strstr(type, "32") ? 4 : strstr(type, "24") ? 3 : strstr(type, "16") ? 2 : 1;
	const int is_signed = type[0] == 's';
	piece_link link;
	int64_t value;

	if (strcmp(type, "text") == 0)
		return text_value(into, token);
	if (strncmp(type, "rgb555", 6) == 0)
		return color_value(into, token, strcmp(type, "rgb555alt") == 0);
	if (isdigit((unsigned char)token[0]) || token[0] == '-' || token[0] == '+')
		value = strtoll(token, NULL, 0);
	else if (reading == &program && link_of(token, &link))
	{
		if (!put_link(into, link))
			return 0;
		value = link.value;
	}
	else if ((value = address_of_name(token)) < 0)
	{
		snprintf(assets_problem, sizeof(assets_problem), "the asset %s names %s, which the game does not know", into->piece, token);
		return 0;
	}
	if (is_signed ? (value < -((int64_t)1 << (bytes * 8 - 1)) || value >= ((int64_t)1 << (bytes * 8 - 1)))
		: (value < -((int64_t)1 << (bytes * 8 - 1)) || value >= ((int64_t)1 << (bytes * 8))))
	{
		snprintf(assets_problem, sizeof(assets_problem), "the asset %s has a value too large for its type: %s", into->piece, token);
		return 0;
	}
	if (type[0] == 'b')
	{
		/* (b16: a value in a stream the code reads a byte at a time: each byte a value of its own, the low
		   one first on any processor) */
		for (int index = 0; index < bytes; index++)
			if (!put(into, (uint64_t)value >> (8 * index) & 0xffu, 1))
				return 0;
		return 1;
	}
	return put(into, (uint64_t)value, bytes);
}

#define MAX_COLUMNS 256
#define MAX_KINDS 64
#define FIXED_BYTES 4

/* A column of a layout or record line (typed.py Column): its type, the bit it is split at (HIGH:LOW), and
   the fixed value the record always holds there, which the rows do not write */
typedef struct
{
	char type[16];
	int split;           /* -1: not split */
	int fixed;           /* whether it is fixed */
	uint8_t value[FIXED_BYTES];
} typed_column;

typedef struct
{
	char keyword[64];    /* a record kind's ("" for the layout's records) */
	uint32_t size;       /* 0: as long as its columns */
	int count;           /* -1: values of one type, columns[0] */
	typed_column columns[MAX_COLUMNS];
} typed_shape;

static int type_bytes(const char *type)
{
	if (strncmp(type, "rgb555", 6) == 0)
		return 2;
	return strstr(type, "32") ? 4 : strstr(type, "24") ? 3 : strstr(type, "16") ? 2 : 1;
}

/* A column's text (name:type, name:type:N, either with =VALUE) into 'column' */
static int read_column(writer *into, char *text, typed_column *column)
{
	char *equals = strchr(text, '=');
	char *colon = strchr(text, ':');
	char *second;

	column->split = -1;
	column->fixed = 0;
	if (equals)
		*equals = 0;
	if (!colon)
		return 0;
	second = strchr(colon + 1, ':');
	if (second)
	{
		*second = 0;
		column->split = atoi(second + 1);
	}
	if (strlen(colon + 1) >= sizeof(column->type))
		return 0;
	strcpy(column->type, colon + 1);
	if (equals)
	{
		/* (the fixed value: the bytes typed_value writes, kept aside) */
		writer aside = { column->value, FIXED_BYTES, 0u, into->piece, NULL, NULL, 0u, 0u };
		int read;

		read = strcmp(column->type, "text") != 0 && typed_value(&aside, equals + 1, column->type);
		free(aside.units);    /* (where its bytes lie is the record's, when they go into it) */
		read = read && !aside.links;    /* (no record has a link it does not write) */
		free(aside.links);
		if (!read)
			return 0;
		column->fixed = 1;
	}
	return 1;
}

static int read_shape(writer *into, const char **at, typed_shape *shape)
{
	char token[256];

	if (!next_token(at, token, sizeof(token)))
		return 0;
	shape->size = (uint32_t)strtoul(token, NULL, 0);
	for (shape->count = 0; shape->count < MAX_COLUMNS && next_token(at, token, sizeof(token)); shape->count++)
		if (!read_column(into, token, &shape->columns[shape->count]))
			return 0;
	return shape->count > 0;
}

/* A column's value from its token: HIGH:LOW when it is split */
static int column_value(writer *into, const char *token, const typed_column *column)
{
	if (column->split >= 0)
	{
		char number[32];
		const char *colon = strchr(token, ':');

		if (!colon)
		{
			snprintf(assets_problem, sizeof(assets_problem), "the asset %s has %s where HIGH:LOW goes", into->piece, token);
			return 0;
		}
		snprintf(number, sizeof(number), "%llu", (unsigned long long)((strtoull(token, NULL, 16) << column->split)
			| strtoull(colon + 1, NULL, 16)));
		return typed_value(into, number, column->type);
	}
	return typed_value(into, token, column->type);
}

/* A record of 'shape' from the rest of the line at 'at' (its values, the fixed columns left out) */
static int typed_record(writer *into, const char **at, const typed_shape *shape, const char *first)
{
	char token[4096];
	const uint32_t start = into->at;
	int column = 0;
	int have = first != NULL;

	if (have)
		strcpy(token, first);
	for (; column < shape->count; column++)
	{
		const typed_column *current = &shape->columns[column];

		if (current->fixed)
		{
			/* (its bytes as typed_value wrote them, the low one first: one value of the column's width) */
			const int width = type_bytes(current->type);
			uint64_t value = 0;

			if (current->type[0] == 'b')
			{
				/* (b16: each byte a value of its own) */
				for (int index = 0; index < width; index++)
					if (!put(into, current->value[index], 1))
						return 0;
				continue;
			}
			for (int index = 0; index < width; index++)
				value |= (uint64_t)current->value[index] << (8 * index);
			if (!put(into, value, width))
				return 0;
			continue;
		}
		if (!have && !next_token(at, token, sizeof(token)))
			break;
		have = 0;
		if (!column_value(into, token, current))
			return 0;
	}
	if (column != shape->count || next_token(at, token, sizeof(token)) || (shape->size && into->at - start != shape->size))
	{
		snprintf(assets_problem, sizeof(assets_problem), "the asset %s has a record that is not as its layout says", into->piece);
		return 0;
	}
	return 1;
}

static int typed_values(writer *into, const char *body)
{
	static typed_shape current, kinds[MAX_KINDS];
	char token[4096];
	int kind_count = 0;
	int have_layout = 0;

	for (const char *line = body; *line; line = next_line(line))
	{
		const char *at = line;
		int kind;

		if (!next_token(&at, token, sizeof(token)))
			continue;
		if (strcmp(token, "layout") == 0 || strcmp(token, "record") == 0)
		{
			const int record = token[0] == 'r';
			char name[64];
			const char *after;

			if (!next_token(&at, name, sizeof(name)))
				return 0;
			after = at;
			if (!record && !next_token(&after, token, sizeof(token)))
			{
				/* values of one type */
				current.count = -1;
				current.columns[0].split = -1;
				current.columns[0].fixed = 0;
				if (strlen(name) >= sizeof(current.columns[0].type))
					return 0;
				strcpy(current.columns[0].type, name);
				have_layout = 1;
				continue;
			}
			if (record && kind_count == MAX_KINDS)
				return 0;
			if (!read_shape(into, &at, record ? &kinds[kind_count] : &current))
			{
				if (!assets_problem[0])
					snprintf(assets_problem, sizeof(assets_problem), "the asset %s has a layout this game does not read", into->piece);
				return 0;
			}
			if (record)
				strcpy(kinds[kind_count++].keyword, name);
			else
				have_layout = 1;
			continue;
		}
		if (strcmp(token, "bytes") == 0)
		{
			while (next_token(&at, token, sizeof(token)))
				if (!put(into, strtoul(token, NULL, 16), 1))
					return 0;
			continue;
		}
		for (kind = 0; kind < kind_count && strcmp(kinds[kind].keyword, token) != 0; kind++)
			;
		if (kind < kind_count)
		{
			if (!typed_record(into, &at, &kinds[kind], NULL))
				return 0;
			continue;
		}
		if (!have_layout)
		{
			snprintf(assets_problem, sizeof(assets_problem), "the asset %s has values before its layout", into->piece);
			return 0;
		}
		if (token[0] == '[' && !next_token(&at, token, sizeof(token)))
			continue;    /* (the number of the line's first element) */
		if (current.count < 0)
		{
			do
				if (!typed_value(into, token, current.columns[0].type))
					return 0;
			while (next_token(&at, token, sizeof(token)));
			continue;
		}
		if (!typed_record(into, &at, &current, token))
			return 0;
	}
	return 1;
}

/* ---- the pieces ---- */

/* Whether a piece of this format is code (the C replaces it: the extractor keeps it for the ROM set's
   sake, and the game has no use for it) */
static int is_code(const char *format)
{
	const size_t length = strlen(format);

	return strcmp(format, "kept") == 0 || (length > 5 && strcmp(format + length - 5, "_code") == 0);
}

/* A font in a PNG (tools/formats/program_fonts.py): 8x8 characters, 16 a row, a pixel's index its pen;
   'bits' 4 (a character 32 bytes, 4 a row, the left pixel in the high nibble: the video RAM's halfwords, two
   bytes each) or 1 (8 bytes, a bit a pixel, the left one in bit 7) */
static int read_font(const char *path, int bits, piece *into)
{
	png_image image;
	const uint32_t bytes_per_character = bits == 4 ? 32u : 8u;
	const uint32_t characters = into->size / bytes_per_character;
	const char *wrong = png_read(path, &image);

	if (wrong)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s %s", path, wrong);
		return 0;
	}
	if (image.width != 128 || image.height != (characters + 15) / 16 * 8 || characters * bytes_per_character != into->size)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s is not as large as its font", path);
		png_free(&image);
		return 0;
	}
	memset(into->data, 0, into->size);
	for (uint32_t character = 0; character < characters; character++)
		for (uint32_t y = 0; y < 8; y++)
			for (uint32_t x = 0; x < 8; x++)
			{
				const uint8_t pen = image.pixels[(character / 16 * 8 + y) * image.width + character % 16 * 8 + x];

				if (bits == 4)
					into->data[character * 32 + y * 4 + x / 2] |= (uint8_t)((pen & 0x0f) << ((x & 1) ? 0 : 4));
				else
					into->data[character * 8 + y] |= (uint8_t)((pen & 1) << (7 - x));
			}
	png_free(&image);
	if (bits == 4)
	{
		if (!(into->units = malloc((size_t)into->size + 1u)))
		{
			snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "no memory for the units of %s", path);
			return 0;
		}
		for (uint32_t at = 0; at <= into->size; at++)
			into->units[at] = at < into->size ? UNIT(2, at & 1) : 0;
		host_order(into);
	}
	return 1;
}

/* A piece in a file of its own: a sequence of the sound program as a MIDI file (assets_midi.c), an
   effect's with its header's flags byte first; a font as a PNG */
static int read_binary(const char *folder, const data_region *region, const char *file, const char *format,
	const char *name, piece *into)
{
	char path[512];
	FILE *input;
	long size;
	uint8_t *blob;
	size_t length = 0;
	int flags, read;
	const int effect = strcmp(format, "sound_effect") == 0;

	if (strcmp(format, "program_text_font") == 0 || strcmp(format, "program_one_bit_font") == 0)
	{
		snprintf(path, sizeof(path), "%s/%s", region->folder, file);
		return read_font(assets_path(folder, path), format[8] == 't' ? 4 : 1, into);
	}
	if (strcmp(format, "sound_sequence") != 0 && !effect)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "the asset %s is in a format the game does not read (%s)", name, format);
		return 0;
	}
	snprintf(path, sizeof(path), "%s/%s", region->folder, file);
	if (!(input = fopen(assets_path(folder, path), "rb")) || fseek(input, 0, SEEK_END) != 0 || (size = ftell(input)) < 0
		|| fseek(input, 0, SEEK_SET) != 0 || !(blob = malloc((size_t)size + 1)) || fread(blob, 1, (size_t)size, input) != (size_t)size)
	{
		if (input)
			fclose(input);
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s cannot be read", assets_path(folder, path));
		return 0;
	}
	fclose(input);
	read = assets_midi_sequence(blob, (size_t)size, into->data + effect, into->size - (uint32_t)effect, &length, &flags);
	free(blob);
	if (!read || (effect && flags < 0))
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s is no sequence the sound program plays", path);
		return 0;
	}
	if (effect)
		into->data[0] = (uint8_t)flags;
	if (length + (size_t)effect != into->size)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "the sequence %s is %u bytes, not %u", name,
			(unsigned)(length + (size_t)effect), into->size);
		return 0;
	}
	return 1;
}

static int read_piece(const char *folder, const data_region *region, const json_value *entry, piece *into)
{
	const char *name = json_text(entry, "name");
	const char *format = json_text(entry, "format");
	const char *file = json_text(entry, "file");
	const char *fill = json_text(entry, "fill");
	const char *section = json_text(entry, "section");
	const json_value *size = json_member(entry, "size");
	section_file *sections;
	const char *body;
	char path[512];
	writer output;
	int read;

	into->address = (uint32_t)strtoul(json_text(entry, "address"), NULL, 16);
	into->size = size ? (uint32_t)size->number : 0u;
	/* a byte more than the piece holds: a pointer just past its end (a list walked to its end) is still this
	   piece's, which program_data_address takes back to the address after it */
	if (!(into->data = malloc((size_t)into->size + 1u)))
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "no memory for the asset %s", name);
		return 0;
	}
	if (fill)
	{
		memset(into->data, (int)strtoul(fill, NULL, 16), into->size);
		return 1;
	}
	if (!file || !format)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "the layout of the assets has no file for %s", name);
		return 0;
	}
	if (!section)
		return read_binary(folder, region, file, format, name, into);
	snprintf(path, sizeof(path), "%s/%s", region->folder, file);
	if (!(sections = sections_of(folder, path)))
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s cannot be read", assets_path(folder, path));
		return 0;
	}
	if (!(body = section_body(sections, section)))
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s has no section %s", file, section);
		return 0;
	}
	output = (writer){ into->data, into->size, 0u, name, NULL, NULL, 0u, 0u };
	if (strcmp(format, "words") == 0)
		read = hex_values(&output, body, 2, 0);
	else if (strcmp(format, "bytes") == 0)
		read = hex_values(&output, body, 1, 0);
	else if (strcmp(format, "fill") == 0)
		read = hex_values(&output, body, 1, 1);
	else
		read = typed_values(&output, body);    /* (every other text format is the typed one) */
	into->units = output.units;
	into->links = output.links;
	into->link_count = output.link_count;
	if (read)
		host_order(into);
	if (!read)
	{
		if (!assets_problem[0])
			snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "the asset %s cannot be read", name);
		return 0;
	}
	if (output.at != into->size)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "the asset %s holds %u bytes, not %u", name, output.at, into->size);
		return 0;
	}
	return 1;
}

/* A region's pieces from its layout.json, every one but the code */
static int read_region(const char *folder, data_region *region)
{
	char path[256];
	char *text;
	json_value *layout;
	const json_value *list;
	char error[128];

	reading = region;
	if (!read_names(folder, region, "names.txt", &region->names, &region->name_count)
	    || (region == &program && !read_functions(folder, region)))
	{
		if (!assets_problem[0])
			snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "no memory for the assets");
		return 0;
	}
	snprintf(path, sizeof(path), "%s/layout.json", region->folder);
	if (!(text = assets_read_file(assets_path(folder, path))))
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s cannot be read", assets_path(folder, path));
		return 0;
	}
	layout = json_parse(text, error, sizeof(error));
	free(text);
	list = json_member(layout, "pieces");
	if (!list || list->kind != JSON_ARRAY)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "%s cannot be read: %s", path, layout ? "no pieces" : error);
		json_free(layout);
		return 0;
	}
	if (!(region->pieces = calloc(list->count ? list->count : 1, sizeof(*region->pieces))))
	{
		json_free(layout);
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "no memory for the assets");
		return 0;
	}
	for (size_t index = 0; index < list->count; index++)
	{
		const char *format = json_text(&list->items[index], "format");

		if (format && is_code(format))
			continue;
		if (!read_piece(folder, region, &list->items[index], &region->pieces[region->count]))
		{
			json_free(layout);
			return 0;
		}
		region->bytes += region->pieces[region->count].size;
		region->count++;
	}
	json_free(layout);
	return 1;
}

static void forget_files(void)
{
	for (size_t index = 0; index < file_count; index++)
	{
		free(files[index].path);
		free(files[index].text);
		free(files[index].names);
		free(files[index].bodies);
	}
	free(files);
	files = NULL;
	file_count = 0;
}

/* The piece of 'region' holding 'address', or NULL */
static const uint8_t *find(data_region *region, uint32_t address)
{
	size_t low = 0, high = region->count;
	const piece *pieces = region->pieces;

	if (region->last < region->count && address - pieces[region->last].address < pieces[region->last].size)
		return pieces[region->last].data + (address - pieces[region->last].address);
	while (low < high)
	{
		const size_t middle = (low + high) / 2;

		if (pieces[middle].address <= address)
			low = middle + 1;
		else
			high = middle;
	}
	if (low == 0 || address - pieces[low - 1].address >= pieces[low - 1].size)
		return NULL;
	region->last = low - 1;
	return pieces[low - 1].data + (address - pieces[low - 1].address);
}

/* An address of the program's chips as the pieces are named: the code's chips repeat four times below
   0x100000 (the first 256 KB), and the first MB shows again from 0xF00000 */
static uint32_t folded(uint32_t address)
{
	address &= 0xffffff;
	if ((address & 0xf00000) == 0xf00000)
		address &= 0xfffff;
	if (address < 0x100000)
		address &= 0x3ffff;
	return address;
}

const uint8_t *data_at(uint32_t address)
{
	const uint32_t place = address & 0xffffff;
	const uint8_t *found;

	if (place >= 0x200000 && (place & 0xf00000) != 0xf00000)
	{
		if ((place & 0xf00000) == 0x200000)
			return ram(address);
		data_outside(address);
	}
	if (!(found = find(&program, folded(place))))
		data_outside(address);
	return found;
}

/* Where the piece has the byte the chips hold at 'place' (bytes from its start): on a big-endian processor a
   value's bytes lie the other way round */
static uint32_t chip_place(const piece *holder, uint32_t place)
{
#if S32_HOST_BIG_ENDIAN
	const uint8_t unit = holder->units ? holder->units[place] : 0;

	if (UNIT_WIDTH(unit) > 1)
		return place - UNIT_PLACE(unit) + (UNIT_WIDTH(unit) - 1u - UNIT_PLACE(unit));
#else
	(void)holder;
#endif
	return place;
}

/* The byte a region's chips hold where 'found' (what find() gave, which leaves the region's last at the piece
   it found) points */
static const uint8_t *chip_byte(const data_region *region, const uint8_t *found)
{
	const piece *holder = region->last < region->count ? &region->pieces[region->last] : NULL;

	if (!found || !holder || (uintptr_t)found - (uintptr_t)holder->data >= holder->size)
		return found;    /* (the work RAM, or no data) */
	return holder->data + chip_place(holder, (uint32_t)(found - holder->data));
}

const uint8_t *data_byte_at(uint32_t address)
{
	return chip_byte(&program, data_at(address));
}

#ifdef S32_BYTE_ORDER_CHECK
int assets_places(const void *at, int8_t *places, size_t size)
{
	for (size_t index = 0; index < program.count; index++)
	{
		const piece *holder = &program.pieces[index];
		const uintptr_t place = (uintptr_t)at - (uintptr_t)holder->data;

		if (place >= holder->size || size > holder->size - place)
			continue;
		for (size_t byte = 0; byte < size; byte++)
			places[byte] = (int8_t)(chip_place(holder, (uint32_t)(place + byte)) - (uint32_t)(place + byte));
		return 1;
	}
	return 0;
}
#endif

/* the pieces of the program's data by where their bytes are, for program_data_address (made once the
   pieces are loaded) */
static const piece **by_place;
static size_t by_place_count;

static int compare_places(const void *a, const void *b)
{
	const uintptr_t left = (uintptr_t)(*(const piece *const *)a)->data;
	const uintptr_t right = (uintptr_t)(*(const piece *const *)b)->data;
	return left < right ? -1 : left > right;
}

static int view_address(const void *pointer, uint32_t *address);

int program_data_address(const void *pointer, uint32_t *address)
{
	size_t low = 0, high = program.count;

	if (by_place_count != program.count)
	{
		const piece **made = program.count ? malloc(program.count * sizeof *made) : NULL;
		if (!made)
			return 0;
		for (size_t index = 0; index < program.count; index++)
			made[index] = &program.pieces[index];
		qsort(made, program.count, sizeof *made, compare_places);
		free((void *)by_place);
		by_place = made;
		by_place_count = program.count;
	}
	while (low < high)
	{
		const size_t middle = (low + high) / 2;

		if ((uintptr_t)by_place[middle]->data <= (uintptr_t)pointer)
			low = middle + 1;
		else
			high = middle;
	}
	if (low == 0 || (uintptr_t)pointer - (uintptr_t)by_place[low - 1]->data > by_place[low - 1]->size)
		return view_address(pointer, address);    /* (just past a piece's end is its: each piece has a byte more than its data, no other's) */
	*address = by_place[low - 1]->address + (uint32_t)((uintptr_t)pointer - (uintptr_t)by_place[low - 1]->data);
	return 1;
}

const uint8_t *data_if_any(uint32_t address)
{
	const uint32_t place = address & 0xffffff;

	if (place >= 0x200000 && (place & 0xf00000) != 0xf00000)
		return NULL;
	return find(&program, folded(place));
}

/* The place of the sound's data a pointer into one of its pieces, or just past its end, stands for: 0 for none */
static int sound_place_of(const void *pointer, uint32_t *place)
{
	/* (the pieces are few: each one in turn) */
	for (size_t index = 0; index < sound.count; index++)
	{
		const uintptr_t into = (uintptr_t)pointer - (uintptr_t)sound.pieces[index].data;
		if (into <= sound.pieces[index].size)
		{
			*place = sound.pieces[index].address + (uint32_t)into;
			return 1;
		}
	}
	return 0;
}

const void *assets_sound_table(const char *name)
{
	const named_address key = { .name = (char *)name };
	const named_address *found = bsearch(&key, sound.names, sound.name_count, sizeof(*sound.names), by_name);

	return found ? find(&sound, found->address) : NULL;
}

const uint8_t *assets_sound_link(const void *place, uint8_t part)
{
	enum { FIXED = 0xA000, PARTS_END = 0xC000, PART = 0x2000 };    /* (how the data's files write a link: below FIXED a
	                                                                  place of the data, then one in a part of it) */
	const uint8_t *low, *high;
	uint32_t at, link;

	if (!sound_place_of(place, &at) || !(low = chip_byte(&sound, find(&sound, at)))
		|| !(high = chip_byte(&sound, find(&sound, at + 1))))
		return NULL;
	link = *low | (uint32_t)*high << 8;
	if (link == 0 || link >= PARTS_END)
		return NULL;
	if (link < FIXED)
		return find(&sound, link);
	link = (uint32_t)part * PART + link % PART;
	return link < FIXED ? NULL : find(&sound, link);
}

/* A run of native records of one kind (game_record_kinds, rom_view): the records of the kind laid one after another
   in a piece from the address 'first' on, as many as lie there as the descriptor says, each filled once from the
   piece. A link into any record of the run gets that record, so one address is one record. The runs are made as the
   links and the tables ask for them */
typedef struct
{
	unsigned kind;
	const piece *holder;
	uint32_t first;
	uint32_t count;
	size_t tail;         /* the members the last record has (the kind's member_count, or fewer: a partial record) */
	uint8_t *records;    /* count records of the kind's host_size */
} view_run;

static view_run *runs;
static size_t run_count, run_room;
static int views_failed;    /* no memory for a run (rom_view gives NULL; assets_load reports it) */

/* How many of the kind's members, from the first, the piece holds at 'place' (bytes from its start) laid out as the
   descriptor says: each member's values at their widths in the piece's units (a byte where the piece is bytes only;
   a 24-bit link and the byte on top of it, their 32-bit value), a 32-bit value right after the record where links or
   words follow it, and the records that follow it anywhere
   up to the piece's end. The kind's member_count for a whole record, 0 for none; between the two, a partial record
   (a list's closing marker shorter than a record), which only closes a run */
static size_t record_members_at(const rom_record_kind *kind, const piece *holder, uint32_t place)
{
	for (size_t index = 0; index < kind->member_count; index++)
	{
		const rom_record_member *member = &kind->members[index];
		uint32_t at = place + member->offset;

		if (member->what == ROM_MEMBER_NEXT)
			continue;    /* (the record after it, which the loader makes: no bytes of its own) */
		if (member->what == ROM_MEMBER_RECORDS_AFTER)
		{
			if (at > holder->size)
				return index;
			continue;
		}
		if (member->what == ROM_MEMBER_LINKS_AFTER || member->what == ROM_MEMBER_WORDS_AFTER
		    || member->what == ROM_MEMBER_LINKS_CLOSED)
		{
			if (at + 4 > holder->size || !holder->units || holder->units[at] != UNIT(4, 0))
				return index;
			continue;
		}
		for (uint32_t element = 0; element < member->count; element++, at += member->width)
		{
			if (at + member->width > holder->size)
				return index;
			if (member->width == 1 ? holder->units && holder->units[at] != 0
			                       : !holder->units || holder->units[at] != UNIT(member->width, 0))
				return index;
		}
	}
	return kind->member_count;
}

/* The link the value at 'at' of the piece is, when it is one of that sort; or NULL */
static const piece_link *link_at(const piece *holder, uint32_t at, link_what what)
{
	size_t low = 0, high = holder->link_count;

	while (low < high)
	{
		const size_t middle = (low + high) / 2;

		if (holder->links[middle].at < at)
			low = middle + 1;
		else
			high = middle;
	}
	return low < holder->link_count && holder->links[low].at == at && holder->links[low].what == what
		? &holder->links[low] : NULL;
}

/* The number of the function at 'at' of the piece: 0, none (NO_FUNCTION), where it holds none the game calls */
static uint32_t function_at(const piece *holder, uint32_t at)
{
	const piece_link *link = link_at(holder, at, LINK_FUNCTION);

	return link ? link->value : 0u;
}

static const void *link_target(uint32_t address, unsigned kind);

/* The link an object starts with, at 'at' of the piece: a native record, or the data in place; NULL where the objects
   that run its function keep none there */
static const void *object_link_at(const piece *holder, uint32_t at)
{
	const piece_link *link = link_at(holder, at, LINK_RECORD);

	return link ? link_target(link->value, link->of) : NULL;
}

/* The 32-bit value of the piece at 'at' (in the host's order already) */
static uint32_t word_at(const piece *holder, uint32_t at)
{
	uint32_t value;

	memcpy(&value, holder->data + at, sizeof(value));
	return value;
}

/* The records of a kind of several sizes (rom_record_variants) that follow each other in a piece, from one a link
   leads to: up to one nothing follows there, or one that is in another stream already. Each is filled once, and
   links into any of them get that record, so one address is one record here too */
typedef struct
{
	unsigned kind;
	const piece *holder;
	uint32_t count;
	uint32_t *places;    /* where each one is, from the piece's start: always further on */
	size_t *cases;       /* the case each one is of (the kind's case_count for a number no case has) */
	uint8_t *records;    /* count records of the kind's host_size */
} record_stream;

static record_stream *streams;
static size_t stream_count, stream_room;

/* The number in the 'width' bytes the chips hold at 'place' of the piece, low byte first, at whatever widths the
   asset has them (the courses are bytes there, their links at any address) */
static uint32_t chip_number(const piece *holder, uint32_t place, uint32_t width)
{
	uint32_t number = 0;

	for (uint32_t index = 0; index < width; index++)
		number |= (uint32_t)holder->data[chip_place(holder, place + index)] << (8 * index);
	return number;
}

/* The case of the record of the kind at 'place' of the piece, by its number (what every record has lies whole
   there): case_count for a number no case has, and for a record that does not end in the piece */
static size_t record_case(const rom_record_kind *kind, const piece *holder, uint32_t place)
{
	const rom_record_variants *variants = kind->variants;
	const uint32_t number = chip_number(holder, place + variants->offset, variants->width);
	const uint32_t sign = variants->is_signed ? 1u << (8 * variants->width - 1) : 0;
	const int32_t value = (int32_t)((number ^ sign) - sign);

	for (size_t index = 0; index < variants->case_count; index++)
		if (value >= variants->cases[index].first && value <= variants->cases[index].last)
			return place + variants->cases[index].size <= holder->size ? index : variants->case_count;
	return variants->case_count;
}

/* From the record of case 'number' at 'place' to the one that follows it in the piece (1), or 0 where none does
   there: its case has none, or goes on by a link, its number is no case's, or the piece ends */
static int record_follows(const rom_record_kind *kind, const piece *holder, uint32_t *place, size_t *number)
{
	const rom_record_case *found = *number < kind->variants->case_count ? &kind->variants->cases[*number] : NULL;
	uint32_t after;

	if (!found || found->next == ROM_NEXT_NONE || found->next == ROM_NEXT_LINK)
		return 0;
	after = *place + found->size;
	if (after + (found->next == ROM_NEXT_CASE ? kind->variants->cases[found->detail].size : kind->size) > holder->size)
		return 0;
	*place = after;
	*number = found->next == ROM_NEXT_CASE ? found->detail : record_case(kind, holder, after);
	return 1;
}

/* The record of the kind at 'place' of the piece, where a stream has it already; or NULL */
static uint8_t *stream_record(unsigned kind, const piece *holder, uint32_t place)
{
	for (size_t index = 0; index < stream_count; index++)
	{
		const record_stream *stream = &streams[index];
		uint32_t low = 0, high = stream->count;

		if (stream->kind != kind || stream->holder != holder)
			continue;
		while (low < high)
		{
			const uint32_t middle = (low + high) / 2;

			if (stream->places[middle] < place)
				low = middle + 1;
			else
				high = middle;
		}
		if (low < stream->count && stream->places[low] == place)
			return stream->records + low * game_record_kinds[kind].host_size;
	}
	return NULL;
}

/* Fills the members of a record of several sizes at 'place' of the piece: the kind's own ones, or its case's */
static void fill_members(const rom_record_member *members, size_t count, const piece *holder, uint32_t place, uint8_t *record)
{
	for (size_t index = 0; index < count; index++)
	{
		const rom_record_member *member = &members[index];
		uint32_t at = place + member->offset;
		uint8_t *into = record + member->place;

		for (uint32_t element = 0; element < member->count; element++, at += member->width)
		{
			const uint32_t number = chip_number(holder, at, member->width);
			const uint32_t function = member->what == ROM_MEMBER_FUNCTION ? function_at(holder, at) : number;
			const uint16_t halfword = (uint16_t)number;
			const void *pointer;

			if (member->what == ROM_MEMBER_LINK || member->what == ROM_MEMBER_OBJECT_LINK)
			{
				pointer = member->what == ROM_MEMBER_LINK ? link_target(number, member->kind) : object_link_at(holder, at);
				memcpy(into + element * sizeof(pointer), &pointer, sizeof(pointer));
			}
			else if (member->width == 4)
				memcpy(into + element * 4, &function, 4);
			else if (member->width == 2)
				memcpy(into + element * 2, &halfword, 2);
			else
				into[element] = (uint8_t)number;
		}
	}
}

/* The native record of a kind of several sizes at 'place' of the piece, made with the ones that follow it there */
static const void *stream_view(unsigned kind, const piece *holder, uint32_t place)
{
	const rom_record_kind *descriptor = &game_record_kinds[kind];
	const rom_record_variants *variants = descriptor->variants;
	uint32_t count = 1, at = place;
	uint32_t *places;
	size_t number, *cases;
	uint8_t *records = stream_record(kind, holder, place);

	if (records)
		return records;
	if (place + descriptor->size > holder->size)
		return NULL;
	number = record_case(descriptor, holder, place);
	while (record_follows(descriptor, holder, &at, &number) && !stream_record(kind, holder, at))
		count++;
	if (stream_count == stream_room)
	{
		record_stream *grown = realloc(streams, (stream_room ? stream_room * 2 : 16) * sizeof(*streams));

		if (!grown)
		{
			views_failed = 1;
			return NULL;
		}
		streams = grown;
		stream_room = stream_room ? stream_room * 2 : 16;
	}
	places = malloc(count * sizeof(*places));
	cases = malloc(count * sizeof(*cases));
	records = calloc(count, descriptor->host_size);
	if (!places || !cases || !records)
	{
		free(places);
		free(cases);
		free(records);
		views_failed = 1;
		return NULL;
	}
	at = place;
	number = record_case(descriptor, holder, place);
	for (uint32_t index = 0; index < count; index++)
	{
		places[index] = at;
		cases[index] = number;
		record_follows(descriptor, holder, &at, &number);
	}
	/* (the stream is listed before its records are filled: a link that leads back into it finds it) */
	streams[stream_count++] = (record_stream){ kind, holder, count, places, cases, records };
	for (uint32_t index = 0; index < count; index++)
	{
		uint8_t *record = records + index * descriptor->host_size;
		const rom_record_case *found = cases[index] < variants->case_count ? &variants->cases[cases[index]] : NULL;
		const void *next = NULL;

		if (!found || found->first <= found->last)    /* (what only follows a record has no number, nor the kind's own) */
			fill_members(descriptor->members, descriptor->member_count, holder, places[index], record);
		if (found)
			fill_members(found->members, found->member_count, holder, places[index], record);
		at = places[index];
		number = cases[index];
		if (found && found->next == ROM_NEXT_LINK)
			next = link_target(chip_number(holder, places[index] + found->detail, 4), kind);
		else if (record_follows(descriptor, holder, &at, &number))
			next = index + 1 < count ? record + descriptor->host_size : stream_record(kind, holder, at);
		memcpy(record + variants->next, &next, sizeof(next));
	}
	return records;
}

/* What a link leads to: the native record of 'kind' there, or the piece's bytes for ROM_RECORD_NONE; none where it
   is no address of such a record or of some data (0, or with a byte on top) */
static const void *link_target(uint32_t address, unsigned kind)
{
	if (address == 0 || address > 0xffffff)
		return NULL;
	if (kind == ROM_RECORD_STATE)
		return (address & 0xf00000u) == 0x200000u ? ram(address) : NULL;    /* (a place of the state, where it is) */
	return kind == ROM_RECORD_NONE ? data_if_any(address) : rom_view(kind, address);
}

/* Fills the first 'members' members of the native record 'record' of the kind from the piece at 'place' (all of
   them for a whole record; the rest stay 0, NULL, NO_FUNCTION: a partial record's) */
static int fill_record(const rom_record_kind *kind, const piece *holder, uint32_t place, uint8_t *record, size_t members)
{
	for (size_t index = 0; index < members; index++)
	{
		const rom_record_member *member = &kind->members[index];
		uint32_t at = place + member->offset, count = 0, number;
		uint8_t *into = record + member->place;
		uint16_t distance;
		const void *pointer;
		const void **links;

		switch (member->what)
		{
		case ROM_MEMBER_VALUE:
			memcpy(into, holder->data + at, (size_t)member->width * member->count);
			break;
		case ROM_MEMBER_FUNCTION:
			/* (the function's number, which call_function and the C's switches go by) */
			number = function_at(holder, at);
			memcpy(into, &number, sizeof(number));
			break;
		case ROM_MEMBER_RECORDS_AFTER:
			/* (the records that follow this one: the view of the first, or the piece's bytes for a kind read in place;
			   none at the piece's end. The run is listed before its records are filled, so a kind followed by its own
			   records finds them in it) */
			if (at >= holder->size)
				pointer = NULL;
			else if (member->kind == ROM_RECORD_NONE)
				pointer = holder->data + at;
			else
				pointer = rom_view(member->kind, holder->address + at);
			memcpy(into, &pointer, sizeof(pointer));
			break;
		case ROM_MEMBER_LINK:
			for (uint32_t element = 0; element < member->count; element++, at += 4, into += sizeof(pointer))
			{
				pointer = link_target(word_at(holder, at), member->kind);
				memcpy(into, &pointer, sizeof(pointer));
			}
			break;
		case ROM_MEMBER_LINKS_AFTER:
			/* (the links that follow the record: as many as the 32-bit values that follow each other there) */
			while (at + count * 4 + 4 <= holder->size && holder->units[at + count * 4] == UNIT(4, 0))
				count++;
			if (!(links = malloc(count * sizeof(*links))))
				return 0;
			for (uint32_t element = 0; element < count; element++)
				links[element] = link_target(word_at(holder, at + element * 4), member->kind);
			memcpy(into, &links, sizeof(links));
			break;
		case ROM_MEMBER_WORDS_AFTER:
			pointer = holder->data + at;
			memcpy(into, &pointer, sizeof(pointer));
			break;
		case ROM_MEMBER_LINKS_CLOSED:
			/* (the links that follow the record up to the 0, or where the 32-bit values end with none; the 0 as NULL;
			   and the record right after it) */
			while (at + count * 4 + 4 <= holder->size && holder->units[at + count * 4] == UNIT(4, 0)
			       && word_at(holder, at + count * 4) != 0)
				count++;
			if (!(links = malloc((count + 2) * sizeof(*links))))
				return 0;
			for (uint32_t element = 0; element < count; element++)
				links[element] = link_target(word_at(holder, at + element * 4), member->kind);
			at += count * 4;
			links[count] = NULL;
			links[count + 1] = at + 4 < holder->size && holder->units[at] == UNIT(4, 0)
				? link_target(holder->address + at + 4, member->kind) : NULL;
			memcpy(into, &links, sizeof(links));
			break;
		case ROM_MEMBER_LINK_24:
			pointer = link_target(word_at(holder, at) & 0xffffff, member->kind);
			memcpy(into, &pointer, sizeof(pointer));
			break;
		case ROM_MEMBER_TOP_BYTE:
			*into = (uint8_t)(word_at(holder, at) >> 24);
			break;
		case ROM_MEMBER_OBJECT_LINK:
			pointer = object_link_at(holder, at);
			memcpy(into, &pointer, sizeof(pointer));
			break;
		case ROM_MEMBER_LINK_SELF:
			memcpy(&distance, holder->data + at, sizeof(distance));
			pointer = link_target(holder->address + at + distance, member->kind);
			memcpy(into, &pointer, sizeof(pointer));
			break;
		case ROM_MEMBER_STATE_LINK:
			/* (a place of the state, which stays where it is: game points at the one world's work RAM; none for any
			   other value, as a run of records can go on past its table over other data) */
			if (member->width == 1u)
			{
				/* (the low byte of a place of the state in the 256-byte page the descriptor says: the place with the
				   page) */
				pointer = ram(member->page | holder->data[at]);
				memcpy(into, &pointer, sizeof(pointer));
				break;
			}
			number = word_at(holder, at);
			pointer = number <= 0xffffffu && (number & 0xf00000u) == 0x200000u ? ram(number) : NULL;
			memcpy(into, &pointer, sizeof(pointer));
			break;
		case ROM_MEMBER_STATE_BYTE:
			/* (step 9, r9d: the low byte of a place of the state in the 256-byte page whose offset in the state the
			   descriptor says: the place from game's start) */
			pointer = (uint8_t *)game + (member->page | holder->data[at]);
			memcpy(into, &pointer, sizeof(pointer));
			break;
		case ROM_MEMBER_ARRAY:
		{
			/* (a value of an array, or the record a list's jump goes on at: the pointer to it; none for the value that
			   is none, 0 or the member's closing one) */
			const piece_link *link = link_at(holder, at, LINK_ARRAY);

			if (link ? link->of != member->array : chip_number(holder, at, member->width) != member->closing)
			{
				snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "the assets' link at %06X is to no value of %s",
				         (unsigned)(holder->address + at), asset_array_names[member->array]);
				return 0;
			}
			pointer = link ? asset_array_value(link->of, link->value) : NULL;
			memcpy(into, &pointer, sizeof(pointer));
			break;
		}
		case ROM_MEMBER_STEP:
			/* (a number of bytes of an array's values: the number of values) */
			number = word_at(holder, at);
			if (number % member->unit)
			{
				snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "the assets' step at %06X is no whole number of values",
				         (unsigned)(holder->address + at));
				return 0;
			}
			number /= member->unit;
			memcpy(into, &number, sizeof(number));
			break;
		case ROM_MEMBER_NEXT:
			/* (the record after it in its stream: closed_view sets it once the stream is made) */
			break;
		case ROM_MEMBER_BITS:
			/* (one of the values a byte holds: its bits from 'unit' up, as many as 'closing' keeps; step 9 t9b) */
			*into = (uint8_t)((holder->data[at] >> member->unit) & member->closing);
			break;
		case ROM_MEMBER_CELL_BITS:
		{
			/* (cells of the text layer: of each halfword its bits from 'unit' up that 'closing' keeps, a uint16_t
			   each; step 9 t9e) */
			uint16_t cell;

			for (uint32_t element = 0; element < member->count; element++, at += 2, into += sizeof(cell))
			{
				memcpy(&cell, holder->data + at, sizeof(cell));
				cell = (uint16_t)((cell >> member->unit) & member->closing);
				memcpy(into, &cell, sizeof(cell));
			}
			break;
		}
		}
	}
	return 1;
}

/* The records of a kind of values closed by 0 (rom_record_kind's 'closed') that follow each other in a piece, from one
   a link or a table leads to, laid out one after another as the piece has them: each its struct (packed) and its
   values with their 0, so that the place past a record's 0 is the record that follows. Up to a record whose first
   member holds its closing value (a list's FFFF: a record of that member alone, which ends the stream), or to where
   no whole record with its 0 follows, or one whose link is none of its array's (closed_other). A stream made from a
   place before a record of another one goes on through that record with its own copy of it: the same values */
typedef struct
{
	unsigned kind;
	const piece *holder;
	uint32_t count;
	uint32_t *places;     /* where each record is, from the piece's start */
	size_t *offsets;      /* where each native record is in 'bytes' */
	size_t size;          /* the bytes of them all */
	uint8_t *bytes;
} closed_stream;

static closed_stream *closed_streams;
static size_t closed_count, closed_room;

/* How many values, with their 0, a record of the kind at 'place' of the piece ends with; 0 where no 0 closes them
   in the piece */
static uint32_t closed_values(const rom_record_kind *kind, const piece *holder, uint32_t place)
{
	uint32_t count = 0;

	for (uint32_t at = place + kind->size; at + kind->closed <= holder->size; at += kind->closed)
	{
		count++;
		if (chip_number(holder, at, kind->closed) == 0)
			return count;
	}
	return 0;
}

/* The member of the kind that is the record after it in its stream (ROM_MEMBER_NEXT), or NULL */
static const rom_record_member *closed_next(const rom_record_kind *kind)
{
	for (size_t index = 0; index < kind->member_count; index++)
		if (kind->members[index].what == ROM_MEMBER_NEXT)
			return &kind->members[index];
	return NULL;
}

/* 1 where the record of the kind at 'place' of the piece is its stream's end: its first member an array's link that
   holds its closing value (or 0, none, in a kind whose records have the one after them, ROM_MEMBER_NEXT) */
static int closed_end(const rom_record_kind *kind, const piece *holder, uint32_t place)
{
	const rom_record_member *first = kind->member_count ? &kind->members[0] : NULL;
	uint16_t value;

	if (!first || first->what != ROM_MEMBER_ARRAY || (!first->closing && !closed_next(kind))
	    || place + first->offset + 2 > holder->size
	    || !holder->units || holder->units[place + first->offset] != UNIT(2, 0))
		return 0;
	memcpy(&value, holder->data + place + first->offset, sizeof(value));
	return value == first->closing && !link_at(holder, place + first->offset, LINK_ARRAY);
}

/* 1 where the record of the kind at 'place' of the piece is none of its kind: its first member an array's link that
   holds neither a value of it nor the closing one (what follows a stream of texts with no FFFF) */
static int closed_other(const rom_record_kind *kind, const piece *holder, uint32_t place)
{
	const rom_record_member *first = kind->member_count ? &kind->members[0] : NULL;

	return first && first->what == ROM_MEMBER_ARRAY && !link_at(holder, place + first->offset, LINK_ARRAY)
	       && !closed_end(kind, holder, place);
}

/* The native record of a kind of values closed by 0 at 'place' of the piece, made with the ones that follow it */
static const void *closed_view(unsigned kind, const piece *holder, uint32_t place)
{
	const rom_record_kind *descriptor = &game_record_kinds[kind];
	uint32_t count = 0, at = place, values;
	size_t bytes = 0, ending = descriptor->host_size;    /* (a zeroed record after a stream with no closing one) */
	closed_stream made;

	for (size_t index = 0; index < closed_count; index++)
	{
		const closed_stream *stream = &closed_streams[index];

		for (uint32_t record = 0; stream->kind == kind && stream->holder == holder && record < stream->count; record++)
			if (stream->places[record] == place)
				return stream->bytes + stream->offsets[record];
	}
	/* (how many records, and their bytes: each a whole record and its values, or the closing one) */
	for (;;)
	{
		if (closed_end(descriptor, holder, at))
		{
			count++;
			bytes += descriptor->host_size;
			ending = 0;
			break;
		}
		if (record_members_at(descriptor, holder, at) != descriptor->member_count
		    || (at != place && closed_other(descriptor, holder, at))
		    || !(values = closed_values(descriptor, holder, at)))
			break;
		count++;
		bytes += descriptor->host_size + (size_t)values * descriptor->closed;
		at += descriptor->size + values * descriptor->closed;
	}
	if (count == 0)
		return NULL;
	if (closed_count == closed_room)
	{
		closed_stream *grown = realloc(closed_streams, (closed_room ? closed_room * 2 : 16) * sizeof(*closed_streams));

		if (!grown)
		{
			views_failed = 1;
			return NULL;
		}
		closed_streams = grown;
		closed_room = closed_room ? closed_room * 2 : 16;
	}
	made.kind = kind;
	made.holder = holder;
	made.count = count;
	made.size = bytes;
	made.places = malloc(count * sizeof(*made.places));
	made.offsets = malloc(count * sizeof(*made.offsets));
	/* (a stream that ends with no closing record gets a zeroed one after it, none of the stream's: its link NULL, so
	   that a walk on past the last record, which the data's lists never make, stops inside the stream) */
	made.bytes = calloc(1, bytes + ending);
	if (!made.places || !made.offsets || !made.bytes)
	{
		free(made.places);
		free(made.offsets);
		free(made.bytes);
		views_failed = 1;
		return NULL;
	}
	at = place;
	bytes = 0;
	for (uint32_t record = 0; record < count; record++)
	{
		made.places[record] = at;
		made.offsets[record] = bytes;
		if (record + 1 == count && closed_end(descriptor, holder, at))
		{
			/* (the closing record: its first member alone, none) */
			if (!fill_record(descriptor, holder, at, made.bytes + bytes, 1))
				views_failed = 1;
			break;
		}
		values = closed_values(descriptor, holder, at);
		if (!fill_record(descriptor, holder, at, made.bytes + bytes, descriptor->member_count))
			views_failed = 1;
		bytes += descriptor->host_size;
		for (uint32_t value = 0; value < values; value++, bytes += descriptor->closed)
		{
			/* (the values in the host's order, at their width: the C reads them so) */
			const uint32_t number = chip_number(holder, at + descriptor->size + value * descriptor->closed,
			                                    descriptor->closed);
			const uint16_t halfword = (uint16_t)number;

			if (descriptor->closed == 2)
				memcpy(made.bytes + bytes, &halfword, 2);
			else
				made.bytes[bytes] = (uint8_t)number;
		}
		at += descriptor->size + values * descriptor->closed;
	}
	if (closed_next(descriptor))
	{
		/* (each record's next: the one after it in the stream; past the last, the zeroed record after a stream with
		   no closing one, or none) */
		const size_t place_of_next = closed_next(descriptor)->place;

		for (uint32_t record = 0; record < count; record++)
		{
			const void *after = record + 1 < count ? (const void *)(made.bytes + made.offsets[record + 1])
			                    : ending ? (const void *)(made.bytes + made.size) : NULL;

			memcpy(made.bytes + made.offsets[record] + place_of_next, &after, sizeof(after));
		}
	}
	closed_streams[closed_count++] = made;
	return made.bytes;
}

const void *rom_view(unsigned kind, uint32_t address)
{
	const rom_record_kind *descriptor;
	const piece *holder;
	uint32_t place, start, end, count;
	size_t made, members, tail;
	uint8_t *records;

	if (kind >= game_record_kind_count || address == 0 || address > 0xffffff)
		return NULL;    /* (no address of the program's data: 0, or a value with a byte on top) */
	address = folded(address);
	descriptor = &game_record_kinds[kind];
	if (descriptor->variants)
		return find(&program, address) ? stream_view(kind, &program.pieces[program.last],
		                                             address - program.pieces[program.last].address) : NULL;
	if (descriptor->closed)
		return find(&program, address) ? closed_view(kind, &program.pieces[program.last],
		                                             address - program.pieces[program.last].address) : NULL;
	for (size_t index = 0; index < run_count; index++)
	{
		const view_run *run = &runs[index];

		if (run->kind == kind && address >= run->first && address < run->first + run->count * descriptor->size
		    && (address - run->first) % descriptor->size == 0)
			return run->records + (address - run->first) / descriptor->size * descriptor->host_size;
	}
	if (!find(&program, address))
		return NULL;
	holder = &program.pieces[program.last];
	place = address - holder->address;
	members = record_members_at(descriptor, holder, place);
	if (members == 0)
		return NULL;
	/* (the run: the whole records laid one after another before and after the one asked for, as far as they go,
	   and the first record after them that is not whole where its first member is: a partial record closes the run;
	   the record asked for may be that one, a list's closing marker) */
	start = place;
	end = place + descriptor->size;
	while (start >= descriptor->size && record_members_at(descriptor, holder, start - descriptor->size) == descriptor->member_count)
		start -= descriptor->size;
	tail = members;
	if (members == descriptor->member_count)
	{
		while ((tail = record_members_at(descriptor, holder, end)) == descriptor->member_count)
			end += descriptor->size;
		if (tail)
			end += descriptor->size;
		else
			tail = descriptor->member_count;
	}
	count = (end - start) / descriptor->size;
	if (run_count == run_room)
	{
		view_run *grown = realloc(runs, (run_room ? run_room * 2 : 16) * sizeof(*runs));

		if (!grown)
		{
			views_failed = 1;
			return NULL;
		}
		runs = grown;
		run_room = run_room ? run_room * 2 : 16;
	}
	if (!(records = calloc(count, descriptor->host_size)))
	{
		views_failed = 1;
		return NULL;
	}
	made = run_count++;
	runs[made].kind = kind;
	runs[made].holder = holder;
	runs[made].first = holder->address + start;
	runs[made].count = count;
	runs[made].tail = tail;
	runs[made].records = records;
	/* (the run is listed before its records are filled: a record whose link leads back into the run finds it) */
	for (uint32_t index = 0; index < count; index++)
		if (!fill_record(descriptor, holder, start + index * descriptor->size, records + index * descriptor->host_size,
		                 index + 1 == count ? tail : descriptor->member_count))
			views_failed = 1;
	return records + (place - start) / descriptor->size * descriptor->host_size;
}

/* Makes the array of pointers of a table of links ('table' points at its first one): as many as the 32-bit
   values that follow each other there in its piece (its units: where they end, the records after the
   table start), each to the native record of 'kind' (game_record_kinds) or to the piece's bytes
   (ROM_RECORD_NONE) */
static int read_links(const void **table, unsigned kind)
{
	uint32_t address, place, count = 0;
	const piece *holder;
	const void **links;

	if (!program_data_address(*table, &address) || !find(&program, address))
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "no memory for the assets");
		return 0;
	}
	holder = &program.pieces[program.last];
	place = address - holder->address;
	while (holder->units && place + count * 4 + 4 <= holder->size && holder->units[place + count * 4] == UNIT(4, 0))
		count++;
	if (count == 0)
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "the assets have no links in the table at %06X", (unsigned)address);
		return 0;
	}
	if (!(links = malloc(count * sizeof(*links))))
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "no memory for the assets");
		return 0;
	}
	for (uint32_t index = 0; index < count; index++)
		links[index] = link_target(word_at(holder, place + index * 4), kind);
	*table = links;
	return 1;
}

/* The arrays of pointers read_array_links makes, by game_array_tables' index: where each is, how many pointers, and the
   address of the program's data it was made from (a pointer that walks one stands for that address: view_address) */
typedef struct
{
	const void *const *values;
	uint32_t count, address;
} array_links;

static array_links *links_made;

/* Makes a table of links into an array (game_array_tables) an array of pointers to its values, as many as the 16-bit
   values at its address in its piece (none for one that is no link: what follows the table) */
static int read_array_links(const game_array_table *table)
{
	uint32_t address, place, count = 0;
	const piece *holder;
	const void **values;

	if (!program_data_address(*table->data, &address) || !find(&program, address))
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "no memory for the assets");
		return 0;
	}
	holder = &program.pieces[program.last];
	place = address - holder->address;
	while (holder->units && place + count * 2 + 2 <= holder->size && holder->units[place + count * 2] == UNIT(2, 0))
		count++;
	if (count == 0 || !link_at(holder, place, LINK_ARRAY))
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "the assets have no links in the table at %06X", (unsigned)address);
		return 0;
	}
	if (!(values = malloc(count * sizeof(*values))))
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "no memory for the assets");
		return 0;
	}
	for (uint32_t index = 0; index < count; index++)
	{
		const piece_link *link = link_at(holder, place + index * 2, LINK_ARRAY);

		values[index] = link && link->of == table->array ? asset_array_value(link->of, link->value) : NULL;
	}
	*table->data = (const void *)values;
	if (!links_made && !(links_made = calloc(game_array_table_count, sizeof(*links_made))))
	{
		snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "no memory for the assets");
		return 0;
	}
	links_made[table - game_array_tables] = (array_links){ values, count, address };
	return 1;
}

/* The address of the program's data a pointer into a native record (rom_view) stands for (1): the record's, or a
   member's where it points at one (address_of(&setup->video_register_bits)); 0 where it points into no record. For
   a record of several sizes, the record's only */
static int view_address(const void *pointer, uint32_t *address)
{
	for (size_t index = 0; links_made && index < game_array_table_count; index++)
	{
		/* (a pointer that walks an array of links_made, up to just past its end: its link's address) */
		const array_links *array = &links_made[index];
		const uintptr_t offset = (uintptr_t)pointer - (uintptr_t)array->values;

		if (array->values && offset <= (uintptr_t)array->count * sizeof(*array->values)
		    && offset % sizeof(*array->values) == 0)
		{
			*address = array->address + (uint32_t)(offset / sizeof(*array->values)) * 2u;
			return 1;
		}
	}
	for (size_t index = 0; index < stream_count; index++)
	{
		const record_stream *stream = &streams[index];
		const size_t host_size = game_record_kinds[stream->kind].host_size;
		const uintptr_t offset = (uintptr_t)pointer - (uintptr_t)stream->records;

		if (offset >= (uintptr_t)stream->count * host_size)
			continue;
		if (offset % host_size)
			return 0;
		*address = stream->holder->address + stream->places[offset / host_size];
		return 1;
	}
	for (size_t index = 0; index < closed_count; index++)
	{
		/* (a record of values closed by 0: its start, or one of its values or just past its 0, the next one's) */
		const closed_stream *stream = &closed_streams[index];
		const rom_record_kind *kind = &game_record_kinds[stream->kind];
		const uintptr_t offset = (uintptr_t)pointer - (uintptr_t)stream->bytes;

		if (offset > stream->size)
			continue;
		for (uint32_t record = stream->count; record-- > 0;)
		{
			const size_t within = (size_t)offset - stream->offsets[record];

			if (offset < stream->offsets[record])
				continue;
			if (within != 0 && within < kind->host_size)
				return 0;
			*address = stream->holder->address + stream->places[record]
			           + (within ? kind->size + (uint32_t)(within - kind->host_size) : 0u);
			return 1;
		}
	}
	for (size_t index = 0; index < run_count; index++)
	{
		const view_run *run = &runs[index];
		const rom_record_kind *kind = &game_record_kinds[run->kind];
		const uintptr_t offset = (uintptr_t)pointer - (uintptr_t)run->records;
		uint32_t record, within;

		if (offset >= (uintptr_t)run->count * kind->host_size)
			continue;
		record = (uint32_t)(offset / kind->host_size);
		within = (uint32_t)(offset % kind->host_size);
		*address = run->first + record * kind->size;
		if (within == 0)
			return 1;
		for (size_t member = 0; member < kind->member_count; member++)
		{
			const rom_record_member *found = &kind->members[member];

			if ((found->what == ROM_MEMBER_VALUE || found->what == ROM_MEMBER_FUNCTION)
			    && within >= found->place
			    && within < found->place + (size_t)found->width * found->count)
			{
				*address += found->offset + (within - (uint32_t)found->place);
				return 1;
			}
			if (within == found->place)
			{
				*address += found->offset + (found->what == ROM_MEMBER_TOP_BYTE ? 3u : 0u);
				return 1;
			}
		}
		return 0;
	}
	return 0;
}

const char *assets_load(const char *folder)
{
	assets_problem[0] = 0;
	if (!read_region(folder, &program) || !read_region(folder, &sound))
	{
		forget_files();
		return assets_problem;
	}
	forget_files();
	if (!assets_read_tilesets(folder) || !assets_read_sprites(folder) || !assets_read_samples(folder))
		return assets_problem;
	for (size_t index = 0; index < game_table_count; index++)
	{
		const uint8_t *found = find(&program, folded(game_tables[index].address));
		named_address key;
		const named_address *named;

		/* (assets that name the table at another address are cut another way: the table the C reads is not
		   whole there) */
		key.name = (char *)game_tables[index].name;
		named = bsearch(&key, program.names, program.name_count, sizeof(*program.names), by_name);
		if (!found || (named && folded(named->address) != folded(game_tables[index].address)))
		{
			snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "the assets have no table %s", game_tables[index].name);
			return assets_problem;
		}
		*game_tables[index].data = found;
	}
	for (size_t index = 0; index < game_link_table_count; index++)
		if (!read_links(game_link_tables[index], game_link_table_kinds[index]))
			return assets_problem;
	for (size_t index = 0; index < game_array_table_count; index++)
		if (!read_array_links(&game_array_tables[index]))
			return assets_problem;
	for (size_t index = 0; index < game_record_table_count; index++)
	{
		/* (a table of records of a kind the loader makes native: its pointer goes to the records made from its
		   piece, the table's first and the ones that follow it) */
		const game_record_table *table = &game_record_tables[index];
		uint32_t address = 0;
		const void *view;

		if (!program_data_address(*table->data, &address) || !(view = rom_view(table->kind, address)))
		{
			snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "the assets have no record of %s at %06X",
				table->kind < game_record_kind_count ? game_record_kinds[table->kind].name : "?", (unsigned)address);
			return assets_problem;
		}
		*table->data = view;
	}
	if (views_failed)
	{
		if (!assets_problem[0])    /* (or a record that cannot be made: fill_record's) */
			snprintf(assets_problem, ASSETS_PROBLEM_SIZE, "no memory for the assets");
		return assets_problem;
	}
	return NULL;
}

size_t assets_piece_count(void)
{
	return program.count + sound.count;
}

size_t assets_data_bytes(void)
{
	return program.bytes + sound.bytes;
}

int assets_dump_units(const char *path)
{
	FILE *output = fopen(path, "w");
	int written = output != NULL;

	if (written)
		fprintf(output, "# ADDRESS WIDTH: the values of the program's data wider than a byte, as the loader lays them\n"
			"# out (ORUNNERS_DUMP_UNITS); every other byte is a byte of its own\n");
	for (size_t index = 0; index < program.count && written; index++)
	{
		const piece *each = &program.pieces[index];

		for (uint32_t at = 0; each->units && at < each->size && written; at++)
			if (UNIT_WIDTH(each->units[at]) > 1 && UNIT_PLACE(each->units[at]) == 0)
				written = fprintf(output, "%06X %d\n", each->address + at, UNIT_WIDTH(each->units[at])) > 0;
	}
	if (output && fclose(output) != 0)
		written = 0;
	return written;
}

int assets_dump(const char *path)
{
	FILE *output = fopen(path, "wb");
	int written = output != NULL;

	/* (the program's pieces, then the sound program's, their addresses with bit 31 set) */
	for (int which = 0; which < 2 && written; which++)
	{
		const data_region *region = which ? &sound : &program;

		for (size_t index = 0; index < region->count && written; index++)
		{
			const piece *each = &region->pieces[index];
			const uint32_t address = each->address | (which ? 0x80000000u : 0u);
			const uint8_t head[8] = {
				(uint8_t)address, (uint8_t)(address >> 8), (uint8_t)(address >> 16), (uint8_t)(address >> 24),
				(uint8_t)each->size, (uint8_t)(each->size >> 8), (uint8_t)(each->size >> 16), (uint8_t)(each->size >> 24) };

			written = fwrite(head, 1, 8, output) == 8 && fwrite(each->data, 1, each->size, output) == each->size;
		}
	}
	if (output && fclose(output) != 0)
		written = 0;
	return written;
}
