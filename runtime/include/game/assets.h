/**
 *    Name:        assets.h
 *    Description: the game's assets, loaded from the files the extractor writes, and the data an address the
 *                 game holds reaches
 *    Version:     0.1.0
 *    Created:     27-10-2026
 *    Modified:    01-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The game is the decompiled C and these files (extract_assets.py takes them out of the player's ROM
 *    set once): every piece of the program's data from its text file (assets/data), in a block of memory
 *    of its own. The C reads a table by its name (NAME[i]: the pointer game_tables sets), a table of links
 *    as an array of pointers (game_link_tables: the loader makes it), a record with links as a native struct
 *    (game_record_kinds: the loader fills it, rom_view); an address the game keeps in its variables (a pointer
 *    into its data) is the identity of a piece or of a native record, and data_at() finds the piece it falls
 *    in. No image of the ROM is made: the pieces are where the loader put them.
 */
#ifndef GAME_ASSETS_H
#define GAME_ASSETS_H

#include <stddef.h>
#include <stdint.h>

#include "s32/video.h"

#ifdef __cplusplus
extern "C" {
#endif

/* A table of the program's data the C reads by name (the decompiler's registry, table.c): its name, its
   address, and the pointer the loader sets to the piece that holds it */
typedef struct
{
	const char *name;
	uint32_t address;
	const void **data;
} game_table;

extern const game_table game_tables[];
extern const size_t game_table_count;

/* Those of the tables that hold links (32-bit addresses of the program's data): the pointers game_tables sets,
   which the loader sets again to an array of pointers, in the host's memory, to what each link leads to. The
   pieces keep the links as they are */
extern const void **const game_link_tables[];
extern const size_t game_link_table_count;

/* Those of the tables that hold the addresses of the board's devices (memory.DEVICE_FIELDS): the pointers
   game_tables sets, which the loader sets again to an array of their places (DEVICE_PLACE; 0 for any value that is
   no device's address, 0 or what follows the table), as many as the 32-bit values there */
extern const void **const game_device_tables[];
extern const size_t game_device_table_count;

/* Those of the tables that hold the low halves of the addresses of halfwords of an array of the board's areas in one
   64 KB page (memory.BOARD_LINK_TABLES: the test mode's cursor cells): the pointers game_tables sets, which the
   loader sets again to an array of pointers to those halfwords (board(page | link)), as many as the 16-bit values
   there */
typedef struct
{
	const void **data;    /* the table's pointer, game_tables' */
	uint32_t page;        /* the high half of the addresses of the array's values */
} game_board_link_table;

extern const game_board_link_table game_board_link_tables[];
extern const size_t game_board_link_table_count;

/* The record kinds of the program's data the loader makes native records of (the decompiler's registry, table.c:
   memory.ROM_LINK_RECORDS): a record of such a kind is a struct of the host's, its links the pointers the C
   keeps, its values at their C widths, filled once from the piece that holds the record; the pieces keep the
   chips' bytes. A descriptor says what each member is: where it lies in the record as the V70 holds it (offset)
   and in the struct (place), what it is, its width in the record and its count, and, for a link, the kind it
   leads to (a native record of that kind, or ROM_RECORD_NONE: the piece's bytes, read in place). The links that
   follow a record (ROM_MEMBER_LINKS_AFTER) become an array of pointers, as far as the piece holds 32-bit values
   one after another; the same words in place (ROM_MEMBER_WORDS_AFTER) where they hold numbers at other times. A
   member that holds the address of code (ROM_MEMBER_FUNCTION) becomes the function's number (enum game_function,
   function_number(): NO_FUNCTION where no function starts there). The records that follow a record
   (ROM_MEMBER_RECORDS_AFTER: a list's length, then its entries) become a pointer to the first of them, a native
   record of the member's kind, or the piece's bytes for ROM_RECORD_NONE. Links that follow a record up to a 0, with
   one more record of their kind right after the 0 (ROM_MEMBER_LINKS_CLOSED), become an array of pointers: each
   link's, NULL, then the one to that record (none where no 0 closes them). A 24-bit link and the byte on top of it
   in one 32-bit value are two members (ROM_MEMBER_LINK_24, ROM_MEMBER_TOP_BYTE), both at the value's offset. A link
   an object starts with (ROM_MEMBER_OBJECT_LINK) is the pointer the game's object_link() gives for it and the
   function of the same record, the one the object will run, whose address lies in the record where the member's
   'kind' says, at its place in the object ('object_place'). A halfword that is how many bytes from its own place to the record it leads to
   (ROM_MEMBER_LINK_SELF) is the pointer to that record. A link that is a number at other times has a value beside
   it, at the same offset: the number (its pointer is none where it is no link). A link into the game's state
   (ROM_MEMBER_STATE_LINK: the copies of the video registers a tilemap's set-up says) is the place ram() gives for
   it; none for any value that is no address of the work RAM (0, or past a table, over other data); one of one byte,
   the low byte of a place of the state in a 256-byte page (the output test's output bytes), is the place ram()
   gives for it with the page, 'page'. The low half
   of the address of a halfword of the board's in one 64 KB page (ROM_MEMBER_BOARD: the output test's cells) is
   the pointer board() gives for it with the page's high half, 'page'; none for 0. A number of bytes the code moves
   a pointer into such an array by (ROM_MEMBER_BOARD_STEP: the cells to a time's next digit) is the number of its
   values, of 'unit' bytes each; the assets do not load where it is no whole number of them. Where such a member
   has a closing value ('closing': a list's FFFF), that value is none (NULL) and 0 a value like the rest, and the
   assets do not load where a value is none of the array's halfwords, from 'first' to 'last' (the low halves of
   their addresses). The record that follows a record of values closed by 0 in its stream (ROM_MEMBER_NEXT: a test
   mode text's next line) is a pointer to it, which the loader makes: none of the record's bytes; a stream of such a
   kind ends at a record whose first member is none (0, or its closing value), a record of that member alone.
   A run of records of one kind ends at the first record that does not lie as the descriptor says; that record
   joins the run as a partial one when its first member lies as said (a list's closing marker shorter than a
   record: the traffic lists' 8000 FFFF, the demo captions' 0000FFFF), its members from the first that does not
   none (0, NULL, NO_FUNCTION). A jump word of a list of the board's records (ROM_MEMBER_BOARD_JUMP: a sprite list's
   8003, the chip's 0x8000 or-ed with the number of the record it goes on at, from the array's first) is the pointer
   to that record of the array whose number 'first' is (or from 'first' to 'last'); the assets do not load where it
   is no jump to one of them. A byte a member holds two values of (ROM_MEMBER_BITS, step 9 t9b: a text record's
   attribute, its cells' colour above the character's ninth bit) is two members at its offset, each its value's bits:
   the byte shifted right by 'unit', and-ed with 'closing' */
typedef enum
{
	ROM_MEMBER_VALUE,
	ROM_MEMBER_LINK,
	ROM_MEMBER_LINKS_AFTER,
	ROM_MEMBER_WORDS_AFTER,
	ROM_MEMBER_FUNCTION,
	ROM_MEMBER_RECORDS_AFTER,
	ROM_MEMBER_LINKS_CLOSED,
	ROM_MEMBER_LINK_24,
	ROM_MEMBER_TOP_BYTE,
	ROM_MEMBER_OBJECT_LINK,
	ROM_MEMBER_LINK_SELF,
	ROM_MEMBER_STATE_LINK,
	ROM_MEMBER_DEVICE,
	ROM_MEMBER_BOARD,
	ROM_MEMBER_BOARD_STEP,
	ROM_MEMBER_NEXT,
	ROM_MEMBER_BOARD_JUMP,
	ROM_MEMBER_BITS,
	ROM_MEMBER_STATE_BYTE,   /* (step 9, r9d: ROM_MEMBER_STATE_LINK's byte with 'page' its page's offset in the state,
	                            memory.STATE_BYTE_PAGES: the place from game's start, as ram() gives the address) */
	ROM_MEMBER_CELL_BITS     /* (step 9, t9e: 'count' cells of the text layer, halfwords as the chip has them, of which
	                            the member keeps one value each, a uint16_t: the halfword shifted right by 'unit' and
	                            and-ed with 'closing', the characters below the colour's first bit or the colours from
	                            it up; memory.CELL_RECORDS) */
} rom_member_what;

typedef struct
{
	uint32_t offset;
	size_t place;
	rom_member_what what;
	uint32_t width;
	uint32_t count;
	unsigned kind;
	size_t object_place;      /* ROM_MEMBER_OBJECT_LINK: where in struct object the code stores it */
	uint32_t page;            /* ROM_MEMBER_BOARD: the high half of the addresses of its values; ROM_MEMBER_STATE_LINK
	                             of one byte: the address of its page of the work RAM; ROM_MEMBER_STATE_BYTE: the
	                             offset of its page in the state */
	uint32_t unit;            /* ROM_MEMBER_BOARD_STEP: the bytes of one of its array's values */
	uint32_t closing;         /* ROM_MEMBER_BOARD: the value that is none (NULL); 0 for 0, and no range */
	uint32_t first, last;     /* ROM_MEMBER_BOARD with a closing value: its array's values, by their low halves */
} rom_record_member;

/* A kind whose records are of several sizes, one after another in a stream (the road's courses: a run of segments,
   or a command): a number every record has says which case it is of, how long it is and the members it has besides
   the kind's own. Its native struct has the members of all the cases (those of the others 0, NULL) and 'next', the
   record that follows: the one after it, the one a link in it leads to (a jump), none, or one of a case no number
   says (what follows a fork: its branches). A record of a number no case has ends its stream, with the kind's own
   members only. Each record is one address of the program's data, which its pointer stands for */
typedef enum
{
	ROM_NEXT_RECORD,
	ROM_NEXT_NONE,
	ROM_NEXT_LINK,
	ROM_NEXT_CASE
} rom_next_what;

typedef struct
{
	int32_t first, last;      /* its records' numbers: none (last before first) for what only follows a record */
	uint32_t size;            /* its records', as the V70 holds them */
	rom_next_what next;
	uint32_t detail;          /* ROM_NEXT_LINK: where the link lies in the record; ROM_NEXT_CASE: the case that follows */
	const rom_record_member *members;
	size_t member_count;
} rom_record_case;

typedef struct
{
	uint32_t offset, width;   /* where the number lies in the record, and how many bytes it takes */
	int is_signed;
	size_t next;              /* where the struct's 'next' is */
	const rom_record_case *cases;
	size_t case_count;
} rom_record_variants;

typedef struct
{
	const char *name;
	uint32_t size;         /* the record's, as the V70 holds it (of what every record has, for several sizes) */
	size_t host_size;      /* sizeof the struct */
	const rom_record_member *members;
	size_t member_count;
	const rom_record_variants *variants;    /* NULL for records of one size */
	uint32_t closed;       /* the width of the values closed by 0 each record ends with, its records laid out one
	                          after another as the data has them, packed, each one's values and their 0 right after
	                          its struct (so that the place past a record's 0 is the next record); 0 for none */
} rom_record_kind;

#define ROM_RECORD_NONE 0xFFFFu
/* a table's links that lead to places of the state (memory.STATE_LINK_TABLES): pointers into the work RAM, ram() */
#define ROM_RECORD_STATE 0xFFFEu

extern const rom_record_kind game_record_kinds[];
extern const size_t game_record_kind_count;

/* the game's (src/projection.c): the number of the function at an address of its code (enum game_function), 0
   (NO_FUNCTION) where none starts there; what a ROM_MEMBER_FUNCTION member gets */
uint32_t function_number(uint32_t address);

/* the game's too: the link at 'address' as an object that runs the function (its number) keeps it when it starts with
   it at 'place' of struct object, a native record or the data in place; NULL where it keeps none there, or there is no
   data. What a ROM_MEMBER_OBJECT_LINK member gets */
const void *object_link(uint32_t function, size_t place, uint32_t address);

/* the kind each table of links (game_link_tables, in its order) leads to: a native record's, ROM_RECORD_NONE, or
   ROM_RECORD_STATE */
extern const unsigned game_link_table_kinds[];

/* The tables of records of those kinds: the pointers game_tables sets, which the loader sets again to the native
   records made from the table's piece, as many as follow each other there */
typedef struct
{
	const void **data;
	unsigned kind;
} game_record_table;

extern const game_record_table game_record_tables[];
extern const size_t game_record_table_count;

/* The native record of 'kind' (an index of game_record_kinds) at an address of the program's data, made once, with
   the records next to it that lie as the descriptor says: the same pointer for the same address. NULL where no such
   record is (0, no data, a member laid out otherwise in the piece). The projection takes the links of the state
   this way (rom_view_link) */
const void *rom_view(unsigned kind, uint32_t address);

/* Loads the assets in 'folder' (the extractor's assets/), sets every table's pointer, makes the tables of links'
   arrays and the native records they and the tables of records lead to: NULL, or what failed, in words for the
   player */
const char *assets_load(const char *folder);

/* The data at an address of the program's data the game holds (a pointer it keeps): the piece's bytes
   there. The board decodes the program's chips more than once (the code's four times below 0x100000, the
   first MB again from 0xF00000), so those addresses reach the same pieces; an address of the work RAM
   reaches the work RAM, as the bus would send it. Anywhere else, or in code, the program stops. The pieces
   keep each value in the host's order, at the width the asset gives it (what the C reads in place). */
const uint8_t *data_at(uint32_t address);

/* The byte at an address of the program's data as the program's chips hold it, for the board's bus
   (s32_board.program_at): on a big-endian processor a value's bytes lie the other way round in its piece */
const uint8_t *data_byte_at(uint32_t address);

#ifdef S32_BYTE_ORDER_CHECK
/* (s32_order_data) Where the chips' byte is for each of 'size' bytes of one piece at 'at': how far from it. 0 when
   they are not one piece's */
int assets_places(const void *at, int8_t *places, size_t size);
#endif

/* The same for an address of the program's chips without stopping: NULL where no piece has data (the copies
   of the ROM ram_outside makes, for a pointer the C keeps that may hold an address nothing reads through) */
const uint8_t *data_if_any(uint32_t address);

/* The address of the program's data a pointer into one of its pieces, or just past its end, stands for (1),
   or 0 where it points into none: the address the original holds for what a pointer the C keeps into the ROM
   points at (one that walks a list stands past its end before it jumps back: welcome_letter_palette_steps) */
int program_data_address(const void *pointer, uint32_t *address);

/* A table of the sound's data by its name (assets/sound/data/names.txt), NULL where it has none: sound_source's */
const void *assets_sound_table(const char *name);

/* Where the link the sound's data holds at 'place' leads, NULL for none: a place of the data or, in the part of it
   'part' says, one of that part (a song's record gives its sequence's) */
const uint8_t *assets_sound_link(const void *place, uint8_t part);

/* Opens the game's sound (sound/output.h) with the assets' data, on the game's time (game_sound.c); the assets have to
   be loaded */
void game_sound_open(void);

/* The number of the loaded pieces of the programs' data, and the bytes they hold */
size_t assets_piece_count(void);
size_t assets_data_bytes(void);

/* The board's graphics from the tilesets and the sprite sheets, for the video (s32_video_init_graphics) */
const s32_graphics *assets_graphics(void);

/* The sound 'number' (0-1FF) with the samples of 'group' (0-7), for the game's sampler (sound_source's): NULL when
   there is none */
const struct sampler_sample *assets_sample(unsigned number, unsigned group);

/* Every loaded piece into 'path' (a development aid: what the loader read, to compare with the ROM set):
   per piece its address and size (32 bits, little endian), then its bytes; false when it cannot be written */
int assets_dump(const char *path);

/* Where the loader lays out the program's data's values wider than a byte (each one's address and width), as
   text: what tools/width_census.py checks the original's reads against */
int assets_dump_units(const char *path);

#ifdef __cplusplus
}
#endif

#endif
