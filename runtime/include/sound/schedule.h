/**
 *    Name:        schedule.h
 *    Description: when the sound program runs: its tick and its passes, each at its own rate
 *    Version:     0.1.0
 *    Created:     12-12-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 */
#ifndef SOUND_SCHEDULE_H
#define SOUND_SCHEDULE_H

#include <stdbool.h>
#include <stdint.h>

/* The program's ticks and passes before 'until', each at its time (sound_time); it starts (sound_reset) the
   first time after it was held */
void sound_schedule_run(uint64_t until);

/* When what the program does now happens */
extern uint64_t sound_time;

/* The game holds the program, or lets it start again from its beginning */
void sound_schedule_hold(bool held);

#endif
