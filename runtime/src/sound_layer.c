/**
 *    Name:        sound_layer.c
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
#include "sound/support.h"
#include "sound.h"    /* (multiply_bytes: the program's, for its time) */

/* The MultiPCM on the Z80's bus */
#define PCM_STATUS_AND_DATA 0xC000u
#define PCM_VOICE 0xC001u
#define PCM_REGISTER 0xC002u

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

/* By screen: the voice each thing plays on, and the side its speakers are */
static const uint8_t engine_voices[2] = { 0x1D, 0x1E };
static const uint8_t tyre_voices[2] = { 0x1B, 0x1C };
static const uint8_t pans[2] = { 0x70, 0x90 };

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
	pcm_voice(voice);
	pcm_write(PITCH_HIGH, (uint8_t)(pitch >> 8));
	z80_block(21, 3);
	pcm_write(PITCH_LOW, (uint8_t)pitch);
}

void sampled_level(uint8_t voice, uint8_t level, uint8_t volume)
{
	uint8_t attenuation;

	pcm_wait();
	z80_block(81, 8);
	pcm_voice(voice);
	attenuation = attenuation_of(level, volume);
	z80_block(39, 5);
	pcm_write(LEVEL, (uint8_t)(attenuation & ~LEVEL_AT_ONCE));
}

void sampled_vibrato(uint8_t voice, uint8_t speed_and_depth)
{
	pcm_wait();
	z80_block(73, 7);
	pcm_voice(voice);
	pcm_write(VIBRATO, speed_and_depth);
}

void sampled_note_off(uint8_t voice)
{
	pcm_wait();
	z80_block(54, 6);
	pcm_voice(voice);
	pcm_write(KEY, KEY_OFF);
}

void engine_start(uint8_t screen)
{
	pcm_voice(engine_voices[screen & 1u]);
	pcm_write(PAN, pans[screen & 1u]);
	z80_block(31, 3);
	pcm_write(KEY, KEY_ON);
	z80_block(10, 1);
}

void engine_sample(uint8_t screen, uint8_t sample)
{
	pcm_voice(engine_voices[screen & 1u]);
	pcm_write(PITCH_LOW, 0);
	z80_block(28, 3);
	pcm_write(SAMPLE, sample);
	z80_block(10, 1);
}

void engine_pitch(uint8_t screen, uint16_t pitch, uint8_t attenuation)
{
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
	pcm_voice(engine_voices[screen & 1u]);
	pcm_write(LEVEL, attenuation);
}

void engine_stop(uint8_t screen)
{
	pcm_voice(engine_voices[screen & 1u]);
	pcm_write(KEY, KEY_OFF);
	z80_block(31, 4);
}

void tyre_noise_start(uint8_t screen, uint8_t sample, uint8_t pitch, uint8_t attenuation)
{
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
	pcm_wait();
	z80_block(51, 5);
	pcm_voice(tyre_voices[screen & 1u]);
	pcm_write(KEY, KEY_OFF);
	z80_block(10, 1);
}
