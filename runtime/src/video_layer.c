/**
 *    Name:        video_layer.c
 *    Description: the video layer's back-end for the PC: the board's video RAM and sprite RAM from the layer's
 *    Version:     0.1.0
 *    Created:     14-12-2026
 *    Modified:    14-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The game draws into the layer's memories (video/layer.h). The board's devices (the renderer, runtime/src/video.c;
 *    the sprite chip; the state's hash, which the comparison with the reference reads) read the board's memories only
 *    at the game's waits (runtime/src/machine.c: VBLANK, the sprite update, the hash), so the back-end copies the
 *    layer's into them there: at each of those moments they hold what the original's had, byte for byte.
 */
#include <string.h>

#include "video/layer.h"

struct video_layer video_layer;

void video_layer_start(void)
{
	/* (the board's power-on contents: MAME's video start sets a register of the video RAM) */
	memcpy(video_layer.video_ram, s32_board.video_ram, sizeof(video_layer.video_ram));
	memcpy(video_layer.sprite_ram, s32_board.sprite_ram, sizeof(video_layer.sprite_ram));
}

void video_layer_show(void)
{
	memcpy(s32_board.video_ram, video_layer.video_ram, sizeof(s32_board.video_ram));
	memcpy(s32_board.sprite_ram, video_layer.sprite_ram, sizeof(s32_board.sprite_ram));
}
