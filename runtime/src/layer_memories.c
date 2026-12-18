/**
 *    Name:        layer_memories.c
 *    Description: the layers' memories the game keeps its pointers to: the video's, the sprites', the link's, the sound's
 *    Version:     0.1.0
 *    Created:     18-12-2026
 *    Modified:    18-12-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    The game's C reaches each layer's memory through a pointer (src/ram.h's struct video_ram, sprite_ram, link_ram and
 *    shared_ram): the video layer's two (video/layer.h), and the link's and the sound's own, here. Of the sound's the
 *    game uses the bookkeeping alone; what it asks the sound for is in the sound's requests (sound/requests.h). On the PC
 *    the machine reads and writes these same memories (program_reset, runtime/src/game.c); a port keeps them where it
 *    wants.
 */
#include "game.h"

struct video_ram *video = (struct video_ram *)video_layer.video_ram;
struct sprite_ram *sprites = (struct sprite_ram *)video_layer.sprite_ram;

static struct link_ram link_memory;
struct link_ram *link = &link_memory;

static struct shared_ram sound_memory;
struct shared_ram *shared = &sound_memory;
