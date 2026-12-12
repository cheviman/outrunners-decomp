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

/* The MultiPCM on the Z80's bus */
#define PCM_STATUS_AND_DATA 0xC000u
#define PCM_VOICE 0xC001u
#define PCM_REGISTER 0xC002u

/* Its registers */
enum
{
	PAN = 0,
	SAMPLE = 1,
	PITCH_HIGH = 3,
	KEY = 4,
	LEVEL = 5,
};

#define KEY_ON 0x80u
#define KEY_OFF 0u

/* By screen: the voice each thing plays on, and the side its speakers are */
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
