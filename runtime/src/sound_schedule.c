/**
 *    Name:        sound_schedule.c
 *    Description: when the sound program runs: its tick and its passes, each at its own rate
 *    Version:     0.1.0
 *    Created:     12-12-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The tick (sound_tick) moves the music on, so its rate is the arcade's. A pass (sound_pass) takes a message of each
 *    screen's queue and follows the cars: on the arcade they followed one another as fast as they could, about 44 a
 *    frame in a race, and what counts them (the tyres' noise) needs that rate: here it is fixed.
 */
#include "sound/schedule.h"
#include "sound/support.h"
#include "sound.h"

/* In the board's time, 20,000,000 a second */
#define TICK_PERIOD 5760u    /* 3472 ticks a second */
#define PASS_PERIOD 7625u    /* 2623 passes */

/* the sound program's ways in (sound_symbols.txt) */
void sound_reset(void);
void sound_tick(void);
void sound_pass(void);
/* the links into its RAM the program's C keeps as pointers (src/sound/host.c, tools/core/z80/host_links.py): their
   addresses into the RAM's bytes, and back */
void sound_project(void);
void sound_unproject(void);

static struct
{
	bool held;
	bool running;
	uint64_t time;         /* it has run up to here */
	uint64_t next_tick;
	uint64_t next_pass;
	uint32_t random;
} schedule = { .held = true, .random = 1 };

void sound_schedule_hold(bool held)
{
	if (held)
		schedule.running = false;
	schedule.held = held;
}

void sound_schedule_run(uint64_t until)
{
	if (schedule.held)
	{
		if (schedule.time < until)
			schedule.time = until;
		return;
	}
	/* the program's C runs only here: before it, the links it keeps as pointers are taken from the RAM's bytes,
	   which the game may have written (the memory test's patterns, put back); after it, their addresses go into
	   them, so that the game and the state's hash read the original's bytes */
	sound_unproject();
	if (!schedule.running)
	{
		schedule.running = true;
		schedule.random = 1;
		schedule.next_tick = schedule.time + TICK_PERIOD;
		schedule.next_pass = schedule.time + PASS_PERIOD;
		s32_board.sound_cycles = schedule.time;
		sound_reset();
	}
	while (schedule.next_tick < until || schedule.next_pass < until)
	{
		const bool tick = schedule.next_tick <= schedule.next_pass;

		s32_board.sound_cycles = tick ? schedule.next_tick : schedule.next_pass;
		if (tick)
			schedule.next_tick += TICK_PERIOD;
		else
			schedule.next_pass += PASS_PERIOD;
		if (sound->sound_cpu_hold)    /* (the game stops it: nothing until it lets go) */
			continue;
		if (tick)
			sound_tick();
		else
			sound_pass();
	}
	if (schedule.time < until)
		schedule.time = until;
	sound_project();
}

uint8_t sound_random(void)
{
	schedule.random = schedule.random * 1103515245u + 12345u;
	return (schedule.random >> 16) & 0x7Fu;
}
