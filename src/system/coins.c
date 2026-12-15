/**
 *    Name:        system/coins.c
 *    Description: the coins and credits, and the bookkeeping
 *    Version:     0.1.0
 *    Created:     12-10-2026
 *    Modified:    15-12-2026
 *    Author:      Sebastian Toyos
 *
 *    OutRunners (arcade, Sega System Multi 32): the game's V70 program decompiled into C by
 *    tools/decompile.py, with the names of symbols.txt.
 */
#include "game.h"

/* Sets up the coins: chute_entry_offset 14 (the two chutes shared: the second's coins counted as the
   first's, on its meter) when not on free play and both chutes give the same units
   (first_chute_multiplier = second_chute_multiplier), else 0; the seats' credits back from the
   bookkeeping (701F74-701F7A, bytes); and the low four bits of I/O chip 1's port F, inverted, into
   second_io_chip_port_f (nothing reads it). */
void init_coins(void)
{
	uint8_t chip_2_port_f = 0;

	chip_2_port_f = device_read8(IO_2_PORT_F);
	world->second_io_chip_port_f = ~chip_2_port_f & 0xFu;
	world->chute_entry_offset = 0u;
	if (game->eeprom.settings.free_play == 0u && game->eeprom.settings.second_chute_multiplier == game->eeprom.settings.first_chute_multiplier)
		world->chute_entry_offset = 0x14u;
	game->seat_credits[0].credits = (uint8_t)shared->bookkeeping[bookkeeping_seat_1_credits];
	game->seat_credits[0].bookkeeping_byte = (uint8_t)shared->bookkeeping[bookkeeping_seat_1_byte];
	game->seat_credits[1].credits = (uint8_t)shared->bookkeeping[bookkeeping_seat_2_credits];
	game->seat_credits[1].bookkeeping_byte = (uint8_t)shared->bookkeeping[bookkeeping_seat_2_byte];
}

/* The coins and service credits, in the vertical blank unless on free play (free_play): queues each
   seat's pending coin sound (4E, seat1_coin_sounds, seat2_coin_sounds) and service sound (50,
   seat1_service_sounds, seat2_service_sounds), one each vertical blank; SERVICE newly pressed
   (switches_pressed bits 0-1) gives that seat a credit (add_service_credit), counted in the
   bookkeeping's service credits (701F04); a coin chute let go (switches_released bits 2-3 seat 1's two
   chutes, 4-5 seat 2's) counts its coin (insert_coin, entries at 0114D4) and the credits it gives in the
   bookkeeping (701F02); then drives the coin meters (pulse_coin_meter: each seat's first, and its second
   unless the chutes are shared, chute_entry_offset). */
void update_coins(void)
{
	uint8_t meter_bit = 0, pressed_switches = 0, released_switches = 0, sound = 0;
	uint16_t credits_given = 0;
	uint16_t *counter = NULL;
	const struct coin_chute *chute_entry = NULL;
	struct coin_meter *coin_meter = NULL;
	uint8_t *meter_bits = NULL;
	struct screen *seat_screen = NULL;
	struct seat_credits *seat_credits = NULL;
	uint8_t *service_sounds = NULL;
	struct screen *saved_screen = NULL;
	uint8_t released_chutes = 0;

	if (game->eeprom.settings.free_play != 0u)
		return;
	saved_screen = screen;
	if (game->seat1_coin_sounds != 0u)
	{
		sound = 0x4Eu;
		screen = &game->screen_1;
		queue_sound(sound);
		game->seat1_coin_sounds--;
	}
	if (game->seat2_coin_sounds != 0u)
	{
		sound = 0x4Eu;
		screen = &game->screen_2;
		queue_sound(sound);
		game->seat2_coin_sounds--;
	}
	if (game->seat1_service_sounds != 0u)
	{
		sound = 0x50u;
		screen = &game->screen_1;
		queue_sound(sound);
		game->seat1_service_sounds--;
	}
	if (game->seat2_service_sounds != 0u)
	{
		sound = 0x50u;
		screen = &game->screen_2;
		queue_sound(sound);
		game->seat2_service_sounds--;
	}
	screen = saved_screen;
	pressed_switches = world->switches_pressed;
	credits_given = 0u;
	if ((pressed_switches & 1u) != 0u)
	{
		seat_credits = &game->seat_credits[0];
		service_sounds = &game->seat1_service_sounds;
		seat_screen = &game->screen_1;
		credits_given = add_service_credit(credits_given, seat_credits, service_sounds, seat_screen);
		counter = &shared->bookkeeping[bookkeeping_service_credits];
		bookkeeping_add16(counter, credits_given);
	}
	credits_given = 0u;
	if ((pressed_switches & 2u) != 0u)
	{
		seat_credits = &game->seat_credits[1];
		service_sounds = &game->seat2_service_sounds;
		seat_screen = &game->screen_2;
		credits_given = add_service_credit(credits_given, seat_credits, service_sounds, seat_screen);
		counter = &shared->bookkeeping[bookkeeping_service_credits];
		bookkeeping_add16(counter, credits_given);
	}
	released_chutes = world->switches_released & 0x3Cu;
	released_switches = released_chutes;
	if (released_chutes != 0u)
	{
		credits_given = 0u;
		seat_screen = &game->screen_1;
		chute_entry = seat1_first_chute_entry;
		credits_given = insert_coin(released_switches, credits_given, seat_screen, chute_entry);
		chute_entry = seat1_second_chute_entry;
		credits_given = insert_coin(released_switches, credits_given, seat_screen, chute_entry);
		seat_screen = &game->screen_2;
		chute_entry = seat2_first_chute_entry;
		credits_given = insert_coin(released_switches, credits_given, seat_screen, chute_entry);
		chute_entry = seat2_second_chute_entry;
		credits_given = insert_coin(released_switches, credits_given, seat_screen, chute_entry);
		counter = &shared->bookkeeping[bookkeeping_coin_credits];
		bookkeeping_add16(counter, credits_given);
	}
	if (world->chute_entry_offset == 0u)
	{
		coin_meter = &game->coin_meters[1];
		meter_bit = 1u;
		meter_bits = &game->port_d_outputs[0];
		pulse_coin_meter(meter_bit, coin_meter, meter_bits);
	}
	coin_meter = &game->coin_meters[0];
	meter_bit = 0u;
	meter_bits = &game->port_d_outputs[0];
	pulse_coin_meter(meter_bit, coin_meter, meter_bits);
	if (world->chute_entry_offset == 0u)
	{
		coin_meter = &game->coin_meters[3];
		meter_bit = 1u;
		meter_bits = &game->port_d_outputs[1];
		pulse_coin_meter(meter_bit, coin_meter, meter_bits);
	}
	coin_meter = &game->coin_meters[2];
	meter_bit = 0u;
	meter_bits = &game->port_d_outputs[1];
	pulse_coin_meter(meter_bit, coin_meter, meter_bits);
}

/* Drives coin meter R1 (its bit in the port D outputs at R12, port_d_outputs: bit 0 a seat's first
   chute's meter, bit 1 its second's) from its record R7 in coin_meters (frames on, frames off, pulses
   owed): when idle with a pulse owed, the bit goes on for 6 vertical blanks and off for 6. Then writes
   the credits into the bookkeeping and its backup (write_bookkeeping_credits) with the checksum. */
void pulse_coin_meter(uint8_t meter_bit, struct coin_meter *coin_meter, uint8_t *meter_bits)
{
	uint32_t meter_frames = 0;
	uint16_t *credits_place = NULL;
	uint8_t frames_on = 0;

	meter_frames = (coin_meter->frames_on | ((uint32_t)coin_meter->frames_off << 8u));
	if (meter_frames == 0u)
	{
		if (coin_meter->pulses_owed != 0u)
		{
			coin_meter->pulses_owed--;
			meter_bits[0] |= shift_by(1u, meter_bit, 8);
			coin_meter->frames_on = 6u;
			coin_meter->frames_off = 6u;
		}
		credits_place = &shared->bookkeeping[bookkeeping_seat_1_credits];
		write_bookkeeping_credits(credits_place);
		bookkeeping_update_checksum((uint16_t)meter_frames);
		credits_place = &shared->bookkeeping[bookkeeping_backup_seat_1_credits];
		write_bookkeeping_credits(credits_place);
		return;
	}
	if ((uint8_t)meter_frames == 0u)
	{
		coin_meter->frames_off--;
		credits_place = &shared->bookkeeping[bookkeeping_seat_1_credits];
		write_bookkeeping_credits(credits_place);
		bookkeeping_update_checksum((uint16_t)meter_frames);
		credits_place = &shared->bookkeeping[bookkeeping_backup_seat_1_credits];
		write_bookkeeping_credits(credits_place);
		return;
	}
	frames_on = coin_meter->frames_on;
	coin_meter->frames_on = frames_on - 1u;
	if (frames_on != 1u)
	{
		credits_place = &shared->bookkeeping[bookkeeping_seat_1_credits];
		write_bookkeeping_credits(credits_place);
		bookkeeping_update_checksum((uint16_t)meter_frames);
		credits_place = &shared->bookkeeping[bookkeeping_backup_seat_1_credits];
		write_bookkeeping_credits(credits_place);
		return;
	}
	meter_bits[0] &= rotate_by(0xFEu, meter_bit, 8);
	credits_place = &shared->bookkeeping[bookkeeping_seat_1_credits];
	write_bookkeeping_credits(credits_place);
	bookkeeping_update_checksum((uint16_t)meter_frames);
	credits_place = &shared->bookkeeping[bookkeeping_backup_seat_1_credits];
	write_bookkeeping_credits(credits_place);
}

/* Writes the seats' credits (the halfwords at seat_credits[0].credits, seat_credits[0].bookkeeping_byte,
   seat_credits[1].credits, seat_credits[1].bookkeeping_byte) at R12: 701F74 in the bookkeeping or 701FF0
   in its backup. */
void write_bookkeeping_credits(uint16_t *bookkeeping_place)
{
	bookkeeping_place[0] = (game->seat_credits[0].credits | ((uint32_t)game->seat_credits[0].coin_units << 8u));
	bookkeeping_place++;
	bookkeeping_place[0] = (game->seat_credits[0].bookkeeping_byte | ((uint32_t)game->seat_credits[0].bookkeeping_high << 8u));
	bookkeeping_place++;
	bookkeeping_place[0] = (game->seat_credits[1].credits | ((uint32_t)game->seat_credits[1].coin_units << 8u));
	bookkeeping_place[1] = (game->seat_credits[1].bookkeeping_byte | ((uint32_t)game->seat_credits[1].bookkeeping_high << 8u));
}

/* A service credit for the seat whose credits are at R10 (seat_credits[0].credits or
   seat_credits[1].credits): one credit more, up to 9 (at 9 its coin units are cleared; beyond, nothing);
   a credit given brings the screen R12 to the title from the attract mode (show_title_on_credit), asks
   for the seat's service sound (R11) and counts one in R9, which it returns. Not run in the scenarios. */
uint16_t add_service_credit(uint16_t credits_given, struct seat_credits *seat_credits, uint8_t *service_sounds, struct screen *seat_screen)
{
	uint32_t zero = 0;
	uint8_t credits = 0;

	seat_credits->credits++;
	credits = seat_credits->credits;
	zero = (uint8_t)(credits - 9u) == 0u;
	if (credits >= 9u)
	{
		seat_credits->bonus_units = 0u;
		seat_credits->coin_units = 0u;
		if (zero == 0u)
		{
			seat_credits->credits = 9u;
			return credits_given;
		}
	}
	show_title_on_credit(seat_screen);
	service_sounds[0] = 1u;
	credits_given = (uint8_t)(credits_given + 1u);
	return credits_given;
}

/* A coin from the chute of entry R19 (when its bit is in R6): takes the entry's variant
   (chute_entry_offset: with the chutes shared, the second counts as the first), writes its byte to I/O
   C00074, owes the chute's coin meter a pulse (coin_meters) and counts the coin in the bookkeeping
   (701F06-701F0C, bookkeeping_increment16); with fewer than 9 credits: the screen's coin sound, and the
   chute's coin units (first_chute_multiplier or second_chute_multiplier) go toward a bonus unit (the
   credit record's third byte; one more unit each bonus_adder, when set) and toward a credit (its second
   byte, seat_credits[0].coin_units: a credit each coins_per_credit, up to 9, show_title_on_credit).
   Returns R9 plus the credits given. */
uint16_t insert_coin(uint8_t released_switches, uint16_t credits_given, struct screen *seat_screen, const struct coin_chute *chute_entry)
{
	uint8_t bonus_units = 0, chute_units = 0, credit_units = 0, units_per_credit = 0;
	uint32_t units_per_bonus = 0;
	uint16_t *counter = NULL;
	const struct coin_chute_variant *variant = NULL;
	struct seat_credits *seat_credits = NULL;
	uint8_t *coin_sounds = NULL;
	uint8_t *owed_pulses = NULL;
	uint32_t switch_bit = 0;

	switch_bit = chute_entry->switch_bit;
	if ((released_switches & shl32(1u, (int)(switch_bit))) == 0u)
		return credits_given;
	coin_sounds = chute_entry->coin_sounds;
	variant = &chute_entry->variants[world->chute_entry_offset / 0x14u];
	seat_credits = variant->credits;
	device_write8(EVENT_CODE, variant->event_code);
	owed_pulses = variant->pulses_owed;
	owed_pulses[0]++;
	counter = variant->counter;
	bookkeeping_increment16(counter);
	if (seat_credits->credits >= 9u)
		return credits_given;
	coin_sounds[0]++;
	chute_units = variant->coin_units[0];
	units_per_bonus = game->eeprom.settings.bonus_adder;
	if (units_per_bonus != 0u)
	{
		bonus_units = (uint8_t)(seat_credits->bonus_units + chute_units);
		while (units_per_bonus <= bonus_units)
		{
			seat_credits->coin_units++;
			bonus_units -= units_per_bonus;
		}
		seat_credits->bonus_units = bonus_units;
	}
	units_per_credit = game->eeprom.settings.coins_per_credit;
	credit_units = (uint8_t)(seat_credits->coin_units + chute_units);
	do
	{
		if (credit_units < units_per_credit)
		{
			seat_credits->coin_units = credit_units;
			return credits_given;
		}
		seat_credits->credits++;
		show_title_on_credit(seat_screen);
		credits_given = (uint8_t)(credits_given + 1u);
		credit_units -= units_per_credit;
	} while (seat_credits->credits < 9u);
	credit_units = 0u;
	seat_credits->bonus_units = 0u;
	seat_credits->coin_units = credit_units;
	return credits_given;
}

/* A credit on the screen R12 during the attract mode (game modes 1-5, the low byte of its game_mode)
   brings it to the title: game_mode = 2 (game mode 2, game_mode_title, from its first step). */
void show_title_on_credit(struct screen *screen_block)
{
	if ((int8_t)screen_block->game_mode > 0 && (int8_t)screen_block->game_mode < 6)
	{
		screen_block->game_mode = 2u;
		screen_block->mode_step = 0u;
		screen_block->game_step = 0u;
		screen_block->game_mode_spare = 0u;
	}
}

/* Adds one to the 16-bit bookkeeping counter at R7 (and its backup's, 7C on) unless it is at FFFF, with
   the checksum: the coins by chute (insert_coin), the games by seat and the races' results
   (game_mode_play). */
void bookkeeping_increment16(uint16_t *counter)
{
	if (counter[0] != 0xFFFFu)
	{
		counter[0]++;
		bookkeeping_update_checksum(0u);
		counter[62]++;
	}
}

/* Unused: adds one to the 8-bit bookkeeping counter at R7 (and its backup's, 7C on) unless it is at FF,
   with the checksum (bookkeeping_update_checksum). */
void bookkeeping_increment8(uint16_t *counter)
{
	if ((uint8_t)counter[0] != 0xFFu)
	{
		counter[0] = (counter[0] & 0xFF00u) | ((uint8_t)counter[0] + 1u & 0xFFu);
		bookkeeping_update_checksum(0u);
		counter[62] = (counter[62] & 0xFF00u) | ((uint8_t)counter[62] + 1u & 0xFFu);
	}
}

/* Adds R9 to the 16-bit bookkeeping counter at R7 (the credits from coins, 701F02, and the service
   credits, 701F04: update_coins) and to its backup's (7C on), with the checksum; past FFFF it stays at
   FFFF (and the backup's is left as it was: the code writes R7 twice). */
void bookkeeping_add16(uint16_t *counter, uint16_t amount)
{
	uint32_t carry = 0;
	uint16_t count = 0;

	count = counter[0];
	carry = (uint16_t)(count + amount) < count;
	counter[0] = count + amount;
	if (carry)
	{
		counter[0] = 0xFFFFu;
		bookkeeping_update_checksum(0u);
		counter[0] = 0xFFFFu;
		return;
	}
	bookkeeping_update_checksum(0u);
	counter[62] += amount;
}

/* Adds R9 to the 32-bit bookkeeping counter at R7 and to its backup's (7C on), with the checksum; past
   FFFFFFFF it stays there (the backup's left as it was): the play time by seat (game_mode_play). */
void bookkeeping_add32(uint16_t *counter, uint32_t amount)
{
	uint32_t carry = 0;
	uint32_t count = 0, counter_0_long = 0, counter_62_long = 0;

	count = (counter[0] | ((uint32_t)counter[1] << 16u));
	carry = count + amount < count;
	counter_0_long = count + amount;
	counter[0] = (uint16_t)counter_0_long;
	counter[1] = (uint16_t)(counter_0_long >> 16u);
	if (carry)
	{
		counter[0] = 0xFFFFu;
		counter[1] = 0xFFFFu;
		bookkeeping_update_checksum(0u);
		counter[0] = 0xFFFFu;
		counter[1] = 0xFFFFu;
		return;
	}
	bookkeeping_update_checksum(0u);
	counter_62_long = (counter[62] | ((uint32_t)counter[63] << 16u)) + amount;
	counter[62] = (uint16_t)counter_62_long;
	counter[63] = (uint16_t)(counter_62_long >> 16u);
}

/* Unused: adds R9 to the 8-bit bookkeeping counter at R7 and to its backup's (7C on), with the checksum;
   past FF it stays at FF (and the backup's is left as it was: the code writes R7 twice), as
   bookkeeping_add16 does. */
void bookkeeping_add8(uint16_t *counter, uint8_t amount)
{
	uint32_t carry = 0;
	uint8_t count = 0;

	count = (uint8_t)counter[0];
	carry = (uint8_t)(count + amount) < count;
	counter[0] = (counter[0] & 0xFF00u) | (count + amount & 0xFFu);
	if (carry)
	{
		counter[0] = (counter[0] & 0xFF00u) | 0xFFu;
		bookkeeping_update_checksum(0u);
		counter[0] = (counter[0] & 0xFF00u) | 0xFFu;
		return;
	}
	bookkeeping_update_checksum(0u);
	counter[62] = (counter[62] & 0xFF00u) | ((uint8_t)counter[62] + amount & 0xFFu);
}

/* Sets the 16-bit bookkeeping value at R7 and its backup's (7C on) to R9, with the checksum: the longest
   and shortest play (701F20, 701F22; game_mode_play). */
void bookkeeping_set16(uint16_t *counter, uint16_t amount)
{
	counter[0] = amount;
	bookkeeping_update_checksum(0u);
	counter[62] = amount;
}

/* Unused: sets the 32-bit bookkeeping value at R7 and its backup's (7C on) to R9, with the checksum. */
void bookkeeping_set32(uint16_t *counter, uint32_t amount)
{
	counter[0] = (uint16_t)amount;
	counter[1] = (uint16_t)(amount >> 16u);
	bookkeeping_update_checksum(0u);
	counter[62] = (uint16_t)amount;
	counter[63] = (uint16_t)(amount >> 16u);
}

/* Unused: sets the 8-bit bookkeeping value at R7 and its backup's (7C on) to R9, with the checksum. */
void bookkeeping_set8(uint16_t *counter, uint8_t amount)
{
	counter[0] = (counter[0] & 0xFF00u) | (amount & 0xFFu);
	bookkeeping_update_checksum(0u);
	counter[62] = (counter[62] & 0xFF00u) | (amount & 0xFFu);
}

/* Clears the credits kept in the bookkeeping (701F74-701F7B) and in its backup (701FF0-701FF7), with the
   checksum. Not run in the scenarios. */
void bookkeeping_clear_credits(void)
{
	shared->bookkeeping[bookkeeping_seat_1_credits] = 0u;
	shared->bookkeeping[bookkeeping_seat_1_byte] = 0u;
	shared->bookkeeping[bookkeeping_seat_2_credits] = 0u;
	shared->bookkeeping[bookkeeping_seat_2_byte] = 0u;
	bookkeeping_update_checksum(0u);
	shared->bookkeeping[bookkeeping_backup_seat_1_credits] = 0u;
	shared->bookkeeping[bookkeeping_backup_seat_1_byte] = 0u;
	shared->bookkeeping[bookkeeping_backup_seat_2_credits] = 0u;
	shared->bookkeeping[bookkeeping_backup_seat_2_byte] = 0u;
}

/* Checks the bookkeeping at boot: when the block (701F02) matches the checksum (701F00), copies it over
   the backup (701F7E); else when the backup matches, the backup over the block; else resets both
   (bookkeeping_reset). */
void bookkeeping_check(void)
{
	uint16_t stored_checksum = 0;
	uint32_t checksum = 0;
	uint16_t *block = NULL, *destination = NULL, *source = NULL;

	stored_checksum = shared->bookkeeping[bookkeeping_stored_checksum];
	block = &shared->bookkeeping[bookkeeping_coin_credits];
	checksum = bookkeeping_checksum(0u, block);
	if (checksum == stored_checksum)
	{
		source = &shared->bookkeeping[bookkeeping_coin_credits];
		destination = &shared->bookkeeping[bookkeeping_backup];
		bookkeeping_copy(checksum, (const uint16_t *)source, destination);
		return;
	}
	block = &shared->bookkeeping[bookkeeping_backup];
	checksum = bookkeeping_checksum(checksum, block);
	if (checksum == stored_checksum)
	{
		destination = &shared->bookkeeping[bookkeeping_coin_credits];
		source = &shared->bookkeeping[bookkeeping_backup];
		bookkeeping_copy(checksum, (const uint16_t *)source, destination);
		return;
	}
	bookkeeping_reset(checksum);
}

/* Resets the bookkeeping: the defaults at 011458 into the block (701F02), then the block into its backup
   (701F7E), with the checksum. */
uint16_t bookkeeping_reset(uint32_t checksum)
{
	uint16_t *destination = NULL, *source = NULL;
	const uint16_t *defaults = NULL;

	defaults = bookkeeping_defaults;
	destination = &shared->bookkeeping[bookkeeping_coin_credits];
	bookkeeping_copy(checksum, defaults, destination);
	source = &shared->bookkeeping[bookkeeping_coin_credits];
	destination = &shared->bookkeeping[bookkeeping_backup];
	return bookkeeping_copy(checksum, (const uint16_t *)source, destination);
}

/* Copies the 3E halfwords at R2 (the bookkeeping's, its backup's at 701F7E or the defaults) over R3,
   then bookkeeping_update_checksum. */
uint16_t bookkeeping_copy(uint32_t checksum, const uint16_t *source, uint16_t *destination)
{
	for (uint32_t repeat = 0; repeat < 0x3Eu; repeat++)
		destination[repeat] = source[repeat];
	return bookkeeping_update_checksum((uint16_t)checksum);
}

/* Writes the checksum of the bookkeeping (701F02-701F7D in the shared sound RAM) into 701F00, after a
   change to it; returns it. */
uint16_t bookkeeping_update_checksum(uint16_t checksum)
{
	uint16_t *block = NULL;

	block = &shared->bookkeeping[bookkeeping_coin_credits];
	checksum = bookkeeping_checksum(checksum, block);
	shared->bookkeeping[bookkeeping_stored_checksum] = checksum;
	return checksum;
}

/* Unused: checks the bookkeeping block (701F02) against its checksum (701F00) and resets both it and its
   backup (bookkeeping_reset) when they differ; unlike bookkeeping_check it does not try the backup. */
void bookkeeping_check_block(void)
{
	uint32_t checksum = 0;
	uint16_t *block = NULL;

	block = &shared->bookkeeping[bookkeeping_coin_credits];
	checksum = bookkeeping_checksum(0u, block);
	if (shared->bookkeeping[bookkeeping_stored_checksum] != checksum)
	{
		bookkeeping_reset(checksum);
		return;
	}
}

/* Returns the checksum of the 3E halfwords at R2 (the bookkeeping or its backup): from 1, each halfword
   XORed in, then a shift right by one, with 8810 XORed in when the bit shifted out was 1. */
uint16_t bookkeeping_checksum(uint32_t checksum, uint16_t *block)
{
	uint32_t carry = 0;
	uint16_t sum = 0;
	uint32_t halfwords_left = 0;

	sum = 1u;
	halfwords_left = 0x3Eu;
	do
	{
		sum ^= block[0];
		carry = sum & 1u;
		sum = sum >> 1;
		block++;
		if (carry)
			sum ^= 0x8810u;
		halfwords_left--;
	} while (halfwords_left != 0u);
	return sum;
}
