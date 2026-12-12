/**
 *    Name:        chip_layer.c
 *    Description: the sound layer's events on the board's chips (the MultiPCM and the YM3438)
 *    Version:     0.1.0
 *    Created:     12-12-2026
 *    Modified:    12-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    Every event writes the registers the sound program wrote for it, in its order and at its cycles: the
 *    z80_block calls here are the ones of the blocks the event stands for (sound_cpu.c: the chips' timers and the
 *    interrupt fall between them as they did). Nothing but this file knows which voice of which chip an event is
 */
#include "sound/layer.h"
#include "timed.h"
#include "sound.h"    /* (multiply_bytes: the program's, for its time) */

#include <stdio.h>
#include <stdlib.h>

/* The MultiPCM on the Z80's bus */
#define PCM_STATUS_AND_DATA 0xC000u
#define PCM_VOICE 0xC001u
#define PCM_REGISTER 0xC002u
#define PCM_MARK 0xC009u    /* (what for is not known: the chip as MAME has it ignores it) */

/* Its registers */
enum
{
	PAN = 0,
	SAMPLE = 1,
	PITCH_LOW = 2,     /* (and the sample number's bit 8: the screen's set) */
	PITCH_HIGH = 3,
	KEY = 4,
	LEVEL = 5,
	VIBRATO = 6,       /* its speed, and its depth */
	TREMOLO = 10,
};

#define KEY_ON 0x80u
#define KEY_OFF 0u
#define LEVEL_AT_ONCE 1u    /* else the chip glides to it */

/* The YM3438's registers, a channel's by its number in its part */
enum
{
	FM_PITCH_LOW = 0xA0,
	FM_PITCH_HIGH = 0xA4,    /* (taken with the low one's write) */
	FM_SIDES_AND_DEPTH = 0xB4,
	FM_TIMERS = 0x27,
	FM_KEY = 0x28,
};

#define FM_OPERATORS 4
#define FM_PATCH_REGISTERS 21    /* a patch's bytes before its operators' levels */
#define FM_KEY_ON 0xF0u          /* the four operators */
#define PART_2 4u                /* the voice's bit that says which part of the chip it is on */
#define CHANNEL 3u
#define TIMER_A_ON 0x15u       /* loaded, its interrupt on, its overflow cleared */

/* By screen: the voice each thing plays on, and the side its speakers are */
static const uint8_t engine_voices[2] = { 0x1D, 0x1E };
static const uint8_t tyre_voices[2] = { 0x1B, 0x1C };
static const uint8_t pans[2] = { 0x70, 0x90 };

/* The events log: with ORUNNERS_SOUND_EVENTS=FILE in the environment, a line for each event: the tick it is in (0
   before the first), the board's cycles since that tick, the frame, the event's name and its arguments. It is what a
   port's own layer gets, in its order */
static struct
{
	FILE *file;
	bool opened;
	unsigned long tick;
	uint64_t tick_time;
} events_log;

static void log_event(const char *name, const unsigned *values, size_t count)
{
	if (!events_log.opened)
	{
		const char *path = getenv("ORUNNERS_SOUND_EVENTS");

		events_log.opened = true;
		if (path && !(events_log.file = fopen(path, "w")))
		{
			fprintf(stderr, "Cannot write the sound's events to %s\n", path);
			exit(3);
		}
	}
	if (!events_log.file)
		return;
	fprintf(events_log.file, "%lu %llu %llu %s", events_log.tick,
	        (unsigned long long)(s32_board.sound_cycles - events_log.tick_time), (unsigned long long)s32_board.frame,
	        name);
	for (size_t index = 1; index < count; index++)
		fprintf(events_log.file, " %X", values[index]);
	fputc('\n', events_log.file);
}

/* An event's line, its arguments' list first (the 0 before them: an event may have none) */
#define EVENT(...) log_event(__func__, (const unsigned[]){ 0, __VA_ARGS__ }, \
                             sizeof((const unsigned[]){ 0, __VA_ARGS__ }) / sizeof(unsigned))

/* The program's wait for the chip, which is never busy: its time */
static void pcm_wait(void)
{
	z80_block(27, 3);
}

static void pcm_voice(uint8_t voice)
{
	z80_write8(PCM_VOICE, voice);
}

/* write_pcm_register of the program's, with its time */
static void pcm_write(uint8_t number, uint8_t value)
{
	z80_block(11, 1);
	pcm_wait();
	z80_block(55, 4);
	z80_write8(PCM_REGISTER, number);
	pcm_wait();
	z80_block(33, 3);
	z80_write8(PCM_STATUS_AND_DATA, value);
}

/* level * volume as a total level: 7 bits, 0 the loudest */
static uint8_t attenuation_of(uint8_t level, uint8_t volume)
{
	return (uint8_t)~(multiply_bytes(volume, (uint16_t)(level << 8)) >> 8);
}

void sampled_note_on(uint8_t voice, uint8_t screen, uint16_t pitch, uint8_t sample, uint8_t level, uint8_t volume)
{
	uint8_t attenuation;

	EVENT(voice, screen, pitch, sample, level, volume);
	pcm_voice(voice);
	pcm_write(PITCH_HIGH, (uint8_t)(pitch >> 8));
	if (screen)
		z80_block(36, 5);
	else
		z80_block(28, 3);
	pcm_write(PITCH_LOW, (uint8_t)(pitch | screen));
	z80_block(37, 3);
	pcm_write(SAMPLE, sample);
	z80_block(53, 5);
	attenuation = attenuation_of(level, volume);
	z80_block(39, 5);
	pcm_write(LEVEL, attenuation | LEVEL_AT_ONCE);
	z80_block(31, 3);
	pcm_write(PAN, pans[screen & 1u]);
	z80_block(24, 3);
	pcm_write(KEY, KEY_ON);
}

void sampled_retune(uint8_t voice, uint16_t pitch)
{
	EVENT(voice, pitch);
	pcm_voice(voice);
	pcm_write(PITCH_HIGH, (uint8_t)(pitch >> 8));
	z80_block(21, 3);
	pcm_write(PITCH_LOW, (uint8_t)pitch);
}

void sampled_level(uint8_t voice, uint8_t level, uint8_t volume)
{
	uint8_t attenuation;

	EVENT(voice, level, volume);
	pcm_wait();
	z80_block(81, 8);
	pcm_voice(voice);
	attenuation = attenuation_of(level, volume);
	z80_block(39, 5);
	pcm_write(LEVEL, (uint8_t)(attenuation & ~LEVEL_AT_ONCE));
}

void sampled_vibrato(uint8_t voice, uint8_t speed_and_depth)
{
	EVENT(voice, speed_and_depth);
	pcm_wait();
	z80_block(73, 7);
	pcm_voice(voice);
	pcm_write(VIBRATO, speed_and_depth);
}

void sampled_note_off(uint8_t voice)
{
	EVENT(voice);
	pcm_wait();
	z80_block(54, 6);
	pcm_voice(voice);
	pcm_write(KEY, KEY_OFF);
}

/* write_fm and write_fm_part2 of the program's, with their time */
static void fm_write(uint8_t voice, uint8_t number, uint8_t value)
{
	z80_block(73, 10);
	interrupts_off();
	port_out((voice & PART_2) ? FM_PART2_ADDRESS : FM_ADDRESS, number);
	port_out((voice & PART_2) ? FM_PART2_DATA : FM_DATA, value);
	interrupts_on();
}

/* ... and its write_fm_channel */
static void fm_write_by_voice(uint8_t voice, uint8_t number, uint8_t value)
{
	z80_block(39, 6);
	fm_write(voice, number, value);
}

static void fm_pitch(uint8_t voice, uint16_t pitch, int cycles_between)
{
	if (voice & PART_2)
		z80_block(47, 7);
	else
		z80_block(40, 6);
	fm_write(voice, FM_PITCH_HIGH | (voice & CHANNEL), (uint8_t)(pitch >> 8));
	z80_block(cycles_between, 9);
	fm_write(voice, FM_PITCH_LOW | (voice & CHANNEL), (uint8_t)pitch);
}

/* The levels of a patch's operators, the attenuation added to those it is for: the ones with bit 7 are the patch's
   alone, which a note that starts writes and one that sounds has already */
static void fm_levels(uint8_t voice, const uint8_t *levels, uint8_t attenuation, int starting)
{
	for (int operator = 0; operator < FM_OPERATORS; operator++)
	{
		const uint8_t number = (uint8_t)(fm_level_registers[operator] + (voice & CHANNEL));
		const uint8_t level = levels[operator];
		const int follows = (level & 0x80u) == 0;

		z80_block(63, 10);
		if (starting)
		{
			if (follows)
				z80_block(21, 3);
			z80_block(17, 1);
		}
		else if (follows)
			z80_block(38, 4);
		if (starting || follows)
			fm_write_by_voice(voice, number, follows ? (uint8_t)(level + attenuation) : level);
		z80_block(18, 2);
		if (operator + 1 < FM_OPERATORS)
			z80_cycles(5);
	}
}

void synth_note_on(uint8_t voice, uint16_t pitch, uint8_t patch, uint8_t attenuation, uint8_t sides_and_depth)
{
	const uint8_t *values = synth_patches[patch];

	EVENT(voice, pitch, patch, attenuation, sides_and_depth);
	fm_pitch(voice, pitch, 65);
	if (!(voice & PART_2))
		z80_block(10, 1);
	z80_block(31, 4);
	z80_block(17, 1);
	z80_block(51, 5);
	z80_block(88, 11);
	z80_block(17, 2);
	for (int index = 0; index < FM_PATCH_REGISTERS; index++)
	{
		z80_block(62, 8);
		fm_write(voice, (uint8_t)(fm_patch_registers[index] + (voice & CHANNEL)), values[index]);
		z80_block(18, 2);
		if (index + 1 < FM_PATCH_REGISTERS)
			z80_cycles(5);
	}
	z80_block(10, 1);
	if (!(voice & PART_2))
		z80_block(10, 1);
	z80_block(7, 1);
	fm_levels(voice, values + FM_PATCH_REGISTERS, attenuation, 1);
	z80_block(61, 6);
	fm_write_by_voice(voice, FM_SIDES_AND_DEPTH + (voice & CHANNEL), sides_and_depth);
	z80_block(37, 4);
	fm_write(0, FM_KEY, voice | FM_KEY_ON);
}

void synth_retune(uint8_t voice, uint16_t pitch)
{
	EVENT(voice, pitch);
	fm_pitch(voice, pitch, 58);
}

void synth_level(uint8_t voice, uint8_t patch, uint8_t attenuation)
{
	EVENT(voice, patch, attenuation);
	z80_block(88, 11);
	z80_block(38, 4);
	fm_levels(voice, synth_patches[patch] + FM_PATCH_REGISTERS, attenuation, 0);
}

void synth_modulation(uint8_t voice, uint8_t sides_and_depth)
{
	EVENT(voice, sides_and_depth);
	fm_write_by_voice(voice, FM_SIDES_AND_DEPTH + (voice & CHANNEL), sides_and_depth);
}

void synth_note_off(uint8_t voice)
{
	EVENT(voice);
	fm_write(0, FM_KEY, voice);
}

/* The board's interrupt controller: the timer's line on the Z80's interrupt, with nothing pending */
void sound_layer_open(void)
{
	EVENT();
	port_out(IRQ_VECTOR0_INPUT, 0);
	port_out(IRQ_VECTOR1_INPUT, 1);
	port_out(IRQ_VECTOR2_INPUT, 2);
	port_out(IRQ_CONTROL, 0);
	port_out(IRQ_ACKNOWLEDGE, 0);
	port_out(IRQ_CONTROL_D8, 0x0B);
	port_out(IRQ_MASK, 0);
}

static void pcm_silence(void)
{
	enum { VOICES = 28 };    /* (the last 4 are the YM3438's voices: the sampler's 0-2 and 4 are set up twice) */

	z80_block(55, 6);
	z80_write8(PCM_MARK, 3);
	port_out(PCM_BANKS, 0x1A);
	for (int index = 0; index < VOICES; index++)
	{
		z80_block(13, 2);
		pcm_wait();
		z80_block(48, 5);
		pcm_voice(layer_voices[index]);
		pcm_write(PAN, 0x80);
		z80_block(31, 3);
		pcm_write(KEY, KEY_OFF);
		z80_block(31, 3);
		pcm_write(LEVEL, 0xFE);
		z80_block(8, 1);
		if (index + 1 < VOICES)
			z80_cycles(5);
	}
	z80_block(30, 3);
	z80_write8(PCM_MARK, 3);
}

static void fm_silence(void)
{
	enum { GLOBAL = 11, OPERATORS = 36 };    /* the pairs of fm_global_init, and of fm_operator_init (both parts) */

	z80_block(17, 2);
	for (int index = 0; index < GLOBAL; index++)
	{
		z80_block(43, 5);
		fm_write(0, fm_global_init[index].register_number, fm_global_init[index].value);
		z80_block(8, 1);
		if (index + 1 < GLOBAL)
			z80_cycles(5);
	}
	z80_block(17, 2);
	for (int index = 0; index < OPERATORS; index++)
	{
		z80_block(43, 5);
		fm_write(0, fm_operator_init[index].register_number, fm_operator_init[index].value);
		z80_block(67, 6);
		fm_write(PART_2, fm_operator_init[index].register_number, fm_operator_init[index].value);
		z80_block(8, 1);
		if (index + 1 < OPERATORS)
			z80_cycles(5);
	}
	z80_block(10, 1);
}

void sound_layer_silence(void)
{
	EVENT();
	z80_block(17, 1);
	pcm_silence();
	z80_block(17, 1);
	fm_silence();
}

void sound_tick_start(void)
{
	EVENT();
	fm_write(0, FM_TIMERS, TIMER_A_ON);
}

void sound_tick_taken(void)
{
	events_log.tick++;
	events_log.tick_time = s32_board.sound_cycles;
	port_out(IRQ_ACKNOWLEDGE, 0);
	port_out(FM_ADDRESS, FM_TIMERS);
	port_out(FM_DATA, TIMER_A_ON);
}

void sample_sets(uint8_t by_screen)
{
	EVENT(by_screen);
	port_out(PCM_BANKS, by_screen);
}

void engine_start(uint8_t screen)
{
	EVENT(screen);
	pcm_voice(engine_voices[screen & 1u]);
	pcm_write(PAN, pans[screen & 1u]);
	z80_block(31, 3);
	pcm_write(KEY, KEY_ON);
	z80_block(10, 1);
}

void engine_sample(uint8_t screen, uint8_t sample)
{
	EVENT(screen, sample);
	pcm_voice(engine_voices[screen & 1u]);
	pcm_write(PITCH_LOW, 0);
	z80_block(28, 3);
	pcm_write(SAMPLE, sample);
	z80_block(10, 1);
}

void engine_pitch(uint8_t screen, uint16_t pitch, uint8_t attenuation)
{
	EVENT(screen, pitch, attenuation);
	pcm_voice(engine_voices[screen & 1u]);
	pcm_write(PITCH_LOW, (uint8_t)(pitch & 0xFCu));
	z80_block(28, 3);
	pcm_write(PITCH_HIGH, (uint8_t)(pitch >> 8));
	z80_block(67, 8);
	pcm_write(LEVEL, attenuation);
	z80_block(40, 5);
	pcm_write(VIBRATO, refresh_read(2) & 0x3Fu);    /* (the program's random number: its opcode fetches so far) */
	z80_block(31, 3);
	pcm_write(TREMOLO, 1);
	z80_block(10, 1);
}

void engine_attenuation(uint8_t screen, uint8_t attenuation)
{
	EVENT(screen, attenuation);
	pcm_voice(engine_voices[screen & 1u]);
	pcm_write(LEVEL, attenuation);
}

void engine_stop(uint8_t screen)
{
	EVENT(screen);
	pcm_voice(engine_voices[screen & 1u]);
	pcm_write(KEY, KEY_OFF);
	z80_block(31, 4);
}

void tyre_noise_start(uint8_t screen, uint8_t sample, uint8_t pitch, uint8_t attenuation)
{
	EVENT(screen, sample, pitch, attenuation);
	pcm_voice(tyre_voices[screen & 1u]);
	pcm_write(SAMPLE, sample);
	z80_block(43, 4);
	pcm_write(LEVEL, attenuation);
	z80_block(28, 3);
	pcm_write(PAN, pans[screen & 1u]);
	z80_block(43, 4);
	pcm_write(PITCH_HIGH, pitch);
	z80_block(31, 3);
	pcm_write(KEY, KEY_ON);
	z80_block(10, 1);
}

void tyre_noise_stop(uint8_t screen)
{
	EVENT(screen);
	pcm_wait();
	z80_block(51, 5);
	pcm_voice(tyre_voices[screen & 1u]);
	pcm_write(KEY, KEY_OFF);
	z80_block(10, 1);
}
