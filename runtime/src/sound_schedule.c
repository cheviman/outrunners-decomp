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
#include "sound/output.h"
#include "sound/support.h"

/* (of SOUND_TIME_RATE a second) */
#define TICK_PERIOD 5760u    /* 3472 ticks a second */
#define PASS_PERIOD 7625u    /* 2623 passes */

/* the sound program's ways in (sound_symbols.txt) */
void sound_reset(void);
void sound_tick(void);
void sound_pass(void);

uint64_t sound_time;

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
	if (!schedule.running)
	{
		schedule.running = true;
		schedule.random = 1;
		schedule.next_tick = schedule.time + TICK_PERIOD;
		schedule.next_pass = schedule.time + PASS_PERIOD;
		sound_time = schedule.time;
		sound_reset();
	}
	while (schedule.next_tick < until || schedule.next_pass < until)
	{
		const bool tick = schedule.next_tick <= schedule.next_pass;

		sound_time = tick ? schedule.next_tick : schedule.next_pass;
		if (tick)
			schedule.next_tick += TICK_PERIOD;
		else
			schedule.next_pass += PASS_PERIOD;
		if (tick)
			sound_tick();
		else
			sound_pass();
	}
	if (schedule.time < until)
		schedule.time = until;
}

uint8_t sound_random(void)
{
	schedule.random = schedule.random * 1103515245u + 12345u;
	return (schedule.random >> 16) & 0x7Fu;
}
