/**
 *    Name:        main.c
 *    Description: the game in a window: SDL2 shows its two screens, plays its sound, reads the controls and
 *                 keeps the pace, around the same game and board the headless runs check
 *    Version:     0.1.0
 *    Created:     21-10-2026
 *    Modified:    13-11-2026
 *    Author:      Sebastian Toyos
 *
 *    license:BSD-3-Clause
 *    Usage: orunners [--script FILE [--fast]] [--hashes FILE] [--video-hashes FILE] [--sound-hashes FILE]
 *                    [--assets FOLDER]
 *
 *    The game (src/) and the board (runtime/) run as they are: this file only wraps them. Where the board
 *    has its hooks, the port does its part: when VBLANK starts the video draws both screens and the port
 *    puts them in the window, the left screen beside the right; when the board reads the controls the port
 *    hands it the keyboard and the game controllers; when the game finishes a frame the port queues the
 *    frame's sound and waits for the frame's time (60 a second) to pass. What the board keeps with the power
 *    off is kept in two files, beside the executable on Windows and in the user's folder for the game
 *    elsewhere (saves_folder): orunners.eeprom the EEPROM (the settings and their copy), orunners.bookkeeping
 *    the part of the sound board's RAM the game keeps on the battery (the bookkeeping, the ten course records
 *    and the credits among it, its checksum and its copy), each value low byte first as the V70 holds it, so
 *    that the files are the same on a processor of either byte order.
 *
 *    The game's data is its assets (game/assets.h), the files extract_assets.py writes from the player's
 *    ROM set: --assets, or the folder 'assets' beside the executable, beside the .app on macOS, in the
 *    folder of what the game keeps, or in the current folder.
 *
 *    --script plays a control script (runtime/include/s32/script.h) instead of the keyboard, to its end,
 *    from a blank EEPROM and sound RAM that it does not keep; --fast runs it without waiting for the frames'
 *    time.
 *    --hashes, --video-hashes and --sound-hashes write for each frame the hashes ports/headless and
 *    tools/core/system32/reference/s32ref write, so a script run in the window compares with the reference
 *    frame by frame.
 *
 *    Controls (the cabinet's player 1; player 2 on the second game controller):
 *      left, right arrows             the wheel (it comes back to the centre when let go)
 *      up arrow, down arrow           gas, brake
 *      Q, A                           shift up, shift down
 *      space                          DJ (the music)      [ ]    << and >> (the song)
 *      5, 6                           coins 1-2           1, 2   starts 1-2
 *      9                              service             F2     test (the operator's menu)
 *      Escape                         quit                F11 or Alt+Enter   full screen
 *      F3                             smooth or sharp pixels
 *    Game controllers: the left stick is the wheel, the right trigger the gas, the left trigger the brake,
 *    the right and left shoulders shift up and down, Y the DJ, the pad's left and right << and >>, Start
 *    the start, Back a coin.
 */
#include "s32/machine.h"
#include "s32/program.h"
#include "s32/script.h"
#include "s32/video.h"
#include "sound/chips.h"
#include "game/assets.h"

#include <SDL.h>

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TITLE               "OutRunners"
#define PLAYERS             2
#define WINDOW_SCALE        2
#define QUEUE_FRAMES_MAX    6          /* sound queued beyond this many frames is dropped */
#define WHEEL_LEFT          0x10       /* the wheel's travel, as MAME has it */
#define WHEEL_CENTRE        0x80
#define WHEEL_RIGHT         0xf0
#define WHEEL_TURN          6          /* a frame, while a key holds it */
#define WHEEL_RETURN        8          /* a frame, back to the centre */
#define PEDAL_PRESS         0x20       /* a frame, while a key holds it */
#define PEDAL_LIFT          0x30
#define STICK_DEAD_ZONE     4000
#define BACKUP_RAM_START    0x1f00     /* what the game keeps of the sound board's RAM: 701F00-701FF9 */
#define BACKUP_RAM_SIZE     0xfa

#define USAGE "Usage: orunners [--script FILE [--fast]] [--hashes FILE] [--video-hashes FILE] [--sound-hashes FILE]" \
	" [--assets FILE]"

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static SDL_AudioDeviceID audio;
static SDL_GameController *controllers[PLAYERS];
static bool smooth;
static uint64_t next_frame;           /* performance counter value the next frame waits for */
static char eeprom_path[1024];
static char backup_ram_path[1024];
static uint8_t backup_ram_saved[BACKUP_RAM_SIZE];    /* as the board's memory had it when it was saved or loaded */
static s32_script *script;
static bool fast;
static FILE *hashes;
static FILE *video_hashes;
static FILE *sound_hashes;

/* The wheels and pedals as the keyboard leaves them, frame to frame */
static int wheel[PLAYERS] = { WHEEL_CENTRE, WHEEL_CENTRE };
static int gas[PLAYERS];
static int brake[PLAYERS];

/* ---- files ---- */

/* The EEPROM's 64 words, each low byte first: the file is the same on a processor of either byte order */
static void save_eeprom(void)
{
	uint8_t bytes[S32_EEPROM_WORDS * 2];
	FILE *output;

	if (script || !s32_board.eeprom.dirty)    /* (a script starts from a blank EEPROM: the player's stays) */
		return;
	output = fopen(eeprom_path, "wb");
	if (!output)
		return;
	for (int word = 0; word < S32_EEPROM_WORDS; word++)
	{
		bytes[word * 2] = (uint8_t)s32_board.eeprom.data[word];
		bytes[word * 2 + 1] = (uint8_t)(s32_board.eeprom.data[word] >> 8);
	}
	fwrite(bytes, 1, sizeof(bytes), output);
	fclose(output);
	s32_board.eeprom.dirty = false;
}

static void load_eeprom(void)
{
	FILE *input = fopen(eeprom_path, "rb");
	uint8_t bytes[S32_EEPROM_WORDS * 2];

	if (!input)
		return;
	if (fread(bytes, 1, sizeof(bytes), input) == sizeof(bytes))
		for (int word = 0; word < S32_EEPROM_WORDS; word++)
			s32_board.eeprom.data[word] = (uint16_t)(bytes[word * 2] | bytes[word * 2 + 1] << 8);
	fclose(input);
}

/* The sound board's 8 KB RAM is on the board's battery. The game keeps its bookkeeping in it (the checksum
   at 701F00, the block from 701F02 with the course records at 701F32 and the credits at 701F74, its copy
   from 701F7E: bookkeeping_check, load_course_records); the rest is the sound program's, which clears
   E000-FDFF (700000-701DFF) when it starts, and the game clears 701FFF. MAME keeps none of it. The
   bookkeeping is halfwords (bookkeeping_checksum sums it so: symbols.txt), which the board's memory keeps in the
   host's order; the file has each one low byte first, as the V70 holds it, the same on a processor of either
   byte order */
static void save_backup_ram(void)
{
	const uint8_t *kept = &s32_board.shared_ram[BACKUP_RAM_START];
	uint8_t bytes[BACKUP_RAM_SIZE];
	uint16_t halfword;
	FILE *output;

	if (script || memcmp(kept, backup_ram_saved, BACKUP_RAM_SIZE) == 0)    /* (a script's stays apart too) */
		return;
	output = fopen(backup_ram_path, "wb");
	if (!output)
		return;
	for (int at = 0; at < BACKUP_RAM_SIZE; at += 2)
	{
		memcpy(&halfword, &kept[at], sizeof(halfword));
		bytes[at] = (uint8_t)halfword;
		bytes[at + 1] = (uint8_t)(halfword >> 8);
	}
	if (fwrite(bytes, 1, BACKUP_RAM_SIZE, output) == BACKUP_RAM_SIZE)
		memcpy(backup_ram_saved, kept, BACKUP_RAM_SIZE);
	fclose(output);
}

static void load_backup_ram(void)
{
	FILE *input = fopen(backup_ram_path, "rb");
	uint8_t *kept = &s32_board.shared_ram[BACKUP_RAM_START];
	uint8_t bytes[BACKUP_RAM_SIZE];

	if (!input)
		return;
	if (fread(bytes, 1, sizeof(bytes), input) == sizeof(bytes))
	{
		for (int at = 0; at < BACKUP_RAM_SIZE; at += 2)
		{
			const uint16_t halfword = (uint16_t)(bytes[at] | bytes[at + 1] << 8);
			memcpy(&kept[at], &halfword, sizeof(halfword));
		}
		memcpy(backup_ram_saved, kept, BACKUP_RAM_SIZE);
	}
	fclose(input);
}

/* ---- the picture ---- */

static void on_frame_shown(void)
{
	int widths[2];
	int left = 0;

	s32_video_draw_frame();
	for (int screen = 0; screen < 2; screen++)
	{
		const uint32_t *pixels = s32_video_frame(screen, &widths[screen]);
		SDL_Rect place;

		place.x = screen * S32_VIDEO_MAX_WIDTH;
		place.y = 0;
		place.w = widths[screen];
		place.h = S32_VIDEO_HEIGHT;
		SDL_UpdateTexture(texture, &place, pixels, S32_VIDEO_MAX_WIDTH * (int)sizeof(uint32_t));
	}
	SDL_RenderSetLogicalSize(renderer, widths[0] + widths[1], S32_VIDEO_HEIGHT);
	SDL_RenderClear(renderer);
	for (int screen = 0; screen < 2; screen++)
	{
		SDL_Rect source, target;

		source.x = screen * S32_VIDEO_MAX_WIDTH;
		source.y = 0;
		source.w = widths[screen];
		source.h = S32_VIDEO_HEIGHT;
		target = source;
		target.x = left;
		SDL_RenderCopy(renderer, texture, &source, &target);
		left += widths[screen];
	}
	SDL_RenderPresent(renderer);
}

static void toggle_full_screen(void)
{
	const bool full = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN_DESKTOP) == 0;

	SDL_SetWindowFullscreen(window, full ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
}

static void toggle_smooth(void)
{
	smooth = !smooth;
	SDL_SetTextureScaleMode(texture, smooth ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
}

/* ---- the controls ---- */

static void read_events(void)
{
	SDL_Event event;

	while (SDL_PollEvent(&event))
	{
		switch (event.type)
		{
			case SDL_QUIT:
				program_stop();    /* (back to main, which saves: the game runs on a task's stack, which a
				                      longjmp to main's does not leave on Windows) */
				return;
			case SDL_KEYDOWN:
				if (event.key.repeat)
					break;
				if (event.key.keysym.sym == SDLK_ESCAPE)
				{
					program_stop();
					return;
				}
				if (event.key.keysym.sym == SDLK_F11
					|| (event.key.keysym.sym == SDLK_RETURN && (event.key.keysym.mod & KMOD_ALT)))
					toggle_full_screen();
				if (event.key.keysym.sym == SDLK_F3)
					toggle_smooth();
				break;
			case SDL_CONTROLLERDEVICEADDED:
				for (int player = 0; player < PLAYERS; player++)
					if (!controllers[player])
					{
						controllers[player] = SDL_GameControllerOpen(event.cdevice.which);
						break;
					}
				break;
			case SDL_CONTROLLERDEVICEREMOVED:
				for (int player = 0; player < PLAYERS; player++)
					if (controllers[player]
						&& SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(controllers[player])) == event.cdevice.which)
					{
						SDL_GameControllerClose(controllers[player]);
						controllers[player] = NULL;
					}
				break;
			default:
				break;
		}
	}
}

static int clamp(int value, int low, int high)
{
	return value < low ? low : (value > high ? high : value);
}

/* the keyboard's wheel: turned while a key holds it, back to the centre when let go */
static int steer(int position, bool left, bool right)
{
	if (left != right)
		return clamp(position + (right ? WHEEL_TURN : -WHEEL_TURN), WHEEL_LEFT, WHEEL_RIGHT);
	if (position < WHEEL_CENTRE)
		return position + WHEEL_RETURN > WHEEL_CENTRE ? WHEEL_CENTRE : position + WHEEL_RETURN;
	return position - WHEEL_RETURN < WHEEL_CENTRE ? WHEEL_CENTRE : position - WHEEL_RETURN;
}

static int press(int position, bool held)
{
	return clamp(position + (held ? PEDAL_PRESS : -PEDAL_LIFT), 0, 0xff);
}

/* a trigger's travel as a pedal's */
static int trigger_pedal(SDL_GameController *pad, SDL_GameControllerAxis axis)
{
	return SDL_GameControllerGetAxis(pad, axis) * 0xff / 32767;
}

/* the state of every control once a frame, where the board reads them (VBLANK) */
static void on_controls_update(void)
{
	const Uint8 *keys;
	s32_inputs *input = &s32_board.input;
	bool shift_up[PLAYERS] = { false }, shift_down[PLAYERS] = { false };
	bool music[PLAYERS] = { false }, previous[PLAYERS] = { false }, next[PLAYERS] = { false };
	bool coin[PLAYERS] = { false }, start[PLAYERS] = { false };
	int wheels[PLAYERS], gases[PLAYERS], brakes[PLAYERS];

	read_events();
	if (script)
	{
		s32_script_apply(script, s32_board.frame);
		return;
	}
	keys = SDL_GetKeyboardState(NULL);
	wheel[0] = steer(wheel[0], keys[SDL_SCANCODE_LEFT], keys[SDL_SCANCODE_RIGHT]);
	gas[0] = press(gas[0], keys[SDL_SCANCODE_UP]);
	brake[0] = press(brake[0], keys[SDL_SCANCODE_DOWN]);
	shift_up[0] = keys[SDL_SCANCODE_Q] != 0;
	shift_down[0] = keys[SDL_SCANCODE_A] != 0;
	music[0] = keys[SDL_SCANCODE_SPACE] != 0;
	previous[0] = keys[SDL_SCANCODE_LEFTBRACKET] != 0;
	next[0] = keys[SDL_SCANCODE_RIGHTBRACKET] != 0;
	for (int player = 0; player < PLAYERS; player++)
	{
		SDL_GameController *pad = controllers[player];

		coin[player] = keys[SDL_SCANCODE_5 + player] != 0;
		start[player] = keys[SDL_SCANCODE_1 + player] != 0;
		wheels[player] = wheel[player];
		gases[player] = gas[player];
		brakes[player] = brake[player];
		if (!pad)
			continue;
		/* the controller's stick and triggers, where they are moved, over the keyboard's */
		{
			const int stick = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX);
			const int pad_gas = trigger_pedal(pad, SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
			const int pad_brake = trigger_pedal(pad, SDL_CONTROLLER_AXIS_TRIGGERLEFT);

			if (stick > STICK_DEAD_ZONE || stick < -STICK_DEAD_ZONE)
				wheels[player] = clamp(WHEEL_CENTRE + stick * (WHEEL_RIGHT - WHEEL_CENTRE) / 32767, WHEEL_LEFT, WHEEL_RIGHT);
			if (pad_gas > gases[player])
				gases[player] = pad_gas;
			if (pad_brake > brakes[player])
				brakes[player] = pad_brake;
		}
		shift_up[player] |= SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) != 0;
		shift_down[player] |= SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) != 0;
		music[player] |= SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_Y) != 0;
		previous[player] |= SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_LEFT) != 0;
		next[player] |= SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) != 0;
		start[player] |= SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_START) != 0;
		coin[player] |= SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_BACK) != 0;
	}

	/* each player's 315-5296 (chip 0 player 1, chip 1 player 2); its ports are active low: a cleared bit
	   is a pressed button */
	for (int player = 0; player < PLAYERS; player++)
	{
		input->port_a[player] = (uint8_t)(0xff & ~(shift_up[player] ? 0x01 : 0) & ~(shift_down[player] ? 0x02 : 0));
		input->port_b[player] = (uint8_t)(0xff & ~(music[player] ? 0x01 : 0) & ~(previous[player] ? 0x02 : 0)
			& ~(next[player] ? 0x04 : 0));
		input->port_e[player] = (uint8_t)(0xff & ~(coin[player] ? 0x04 : 0) & ~(start[player] ? 0x10 : 0));
	}
	if (keys[SDL_SCANCODE_9])
		input->port_e[0] &= (uint8_t)~0x01;
	if (keys[SDL_SCANCODE_F2])
		input->port_e[0] &= (uint8_t)~0x02;
	input->analog[0] = (uint8_t)wheels[0];
	input->analog[1] = (uint8_t)gases[0];
	input->analog[2] = (uint8_t)brakes[0];
	input->analog[3] = (uint8_t)wheels[1];
	input->analog[6] = (uint8_t)gases[1];
	input->analog[7] = (uint8_t)brakes[1];
}

/* ---- the frame ---- */

static void wait_for_frame(void)
{
	const uint64_t frequency = SDL_GetPerformanceFrequency();
	uint64_t now = SDL_GetPerformanceCounter();

	next_frame += frequency / S32_FRAME_RATE;
	if (now > next_frame + frequency / 4)
		next_frame = now;    /* far behind (the window was moved, the machine was busy): start over */
	while ((now = SDL_GetPerformanceCounter()) < next_frame)
	{
		const uint64_t left = (next_frame - now) * 1000 / frequency;
		if (left > 2)
			SDL_Delay((Uint32)(left - 1));
	}
}

static void on_frame_done(void)
{
	const uint64_t frame = program_frames() - 1;
	size_t count;
	const int16_t *mix;

	/* (in the headless runs' order: the board's hashes, then the sound) */
	if (hashes)
		fprintf(hashes, "%" PRIu64 " %016" PRIx64 "\n", frame, s32_state_hash());
	if (video_hashes)
		fprintf(video_hashes, "%" PRIu64 " %016" PRIx64 "\n", frame, s32_video_frame_hash());

	/* the sound board up to the frame's end, then the samples that start before it */
	if (s32_board.time_passes)
		s32_board.time_passes(s32_board.cycles);
	sound_chips_end_frame(s32_board.cycles);
	mix = sound_chips_frame_mix(&count);
	if (audio && !fast && SDL_GetQueuedAudioSize(audio) < sound_chips_mix_rate() / S32_FRAME_RATE * 4 * QUEUE_FRAMES_MAX)
		SDL_QueueAudio(audio, mix, (Uint32)(count * 2 * sizeof(int16_t)));
	if (sound_hashes)
		fprintf(sound_hashes, "%" PRIu64 " %016" PRIx64 " %016" PRIx64 "\n", frame, sound_chips_frame_hash(),
			sound_board_state_hash());
	if (script && s32_script_frames(script) && program_frames() >= s32_script_frames(script))
		program_stop();

	if (program_frames() % 600 == 0)
	{
		save_eeprom();
		save_backup_ram();
	}
	if (!fast)
		wait_for_frame();
}

static void on_irq_changed(bool asserted)
{
	program_irq_line(asserted);
}

static void on_log(const char *message)
{
	(void)message;
}

/* A window with what went wrong: the port has no console */
static int fail(const char *what, const char *detail)
{
	char message[1200];

	snprintf(message, sizeof(message), "%s\n%s", what, detail);
	fprintf(stderr, "%s\n", message);
	SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, TITLE, message, NULL);
	return 1;
}

static FILE *open_hashes(const char *path)
{
	return path ? fopen(path, "w") : NULL;
}

/* Where the game keeps what it writes (the EEPROM, the sound RAM's bookkeeping): beside the executable on
   Windows; elsewhere the user's own folder for the game (SDL_GetPrefPath: ~/.local/share/OutRunners,
   ~/Library/Application Support/OutRunners), as the executable's may not be written (an .app, /usr/bin).
   The caller frees it (SDL_free) */
static char *saves_folder(void)
{
#ifdef _WIN32
	return SDL_GetBasePath();
#else
	return SDL_GetPrefPath("", "OutRunners");
#endif
}

/* On macOS, the folder the .app is in (the game's base is the .app's Resources folder: where the player sees
   the game is beside the .app); 0 elsewhere */
static int app_folder(const char *base, char *folder, size_t size)
{
#ifdef __APPLE__
	static const char inside[] = ".app/Contents/Resources/";
	const size_t length = base ? strlen(base) : 0, tail = sizeof(inside) - 1;
	size_t end;

	if (length < tail || length >= size || strcmp(base + length - tail, inside) != 0)
		return 0;
	for (end = length - tail; end > 0 && base[end - 1] != '/'; end--)
		;    /* (back over the .app's name) */
	memcpy(folder, base, end);
	folder[end] = '\0';
	return end > 0;
#else
	(void)base;
	(void)folder;
	(void)size;
	return 0;
#endif
}

int main(int argc, char **argv)
{
	SDL_AudioSpec wanted;
	const char *script_path = NULL;
	const char *hashes_path = NULL, *video_hashes_path = NULL, *sound_hashes_path = NULL;
	const char *assets_path = NULL;
	char *base, *saves;

	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMECONTROLLER) != 0)
		return fail("SDL could not start.", SDL_GetError());
	for (int index = 1; index < argc; index++)
	{
		if (strcmp(argv[index], "--script") == 0 && index + 1 < argc)
			script_path = argv[++index];
		else if (strcmp(argv[index], "--hashes") == 0 && index + 1 < argc)
			hashes_path = argv[++index];
		else if (strcmp(argv[index], "--video-hashes") == 0 && index + 1 < argc)
			video_hashes_path = argv[++index];
		else if (strcmp(argv[index], "--sound-hashes") == 0 && index + 1 < argc)
			sound_hashes_path = argv[++index];
		else if (strcmp(argv[index], "--fast") == 0)
			fast = true;
		else if (strcmp(argv[index], "--assets") == 0 && index + 1 < argc)
			assets_path = argv[++index];
		else
			return fail("Unknown option.", USAGE);
	}
	if (script_path)
	{
		char error[256];

		script = s32_script_load(script_path, error, sizeof(error));
		if (!script)
			return fail("The control script cannot be read.", error);
	}
	fast = fast && script;
	hashes = open_hashes(hashes_path);
	video_hashes = open_hashes(video_hashes_path);
	sound_hashes = open_hashes(sound_hashes_path);
	if ((hashes_path && !hashes) || (video_hashes_path && !video_hashes) || (sound_hashes_path && !sound_hashes))
		return fail("A hash file cannot be written.", hashes_path && !hashes ? hashes_path
			: (video_hashes_path && !video_hashes ? video_hashes_path : sound_hashes_path));

	base = SDL_GetBasePath();
	saves = saves_folder();
	snprintf(eeprom_path, sizeof(eeprom_path), "%sorunners.eeprom", saves ? saves : "");
	snprintf(backup_ram_path, sizeof(backup_ram_path), "%sorunners.bookkeeping", saves ? saves : "");
	{
		/* the folder of the game's assets: --assets, else beside the executable, beside the .app on macOS, in
		   the folder of what the game keeps, or in the current folder */
		char beside_app[1024], folder[1100], layout[1200];
		const char *places[4];
		const char *found = assets_path;
		const char *problem;
		size_t count = 0;

		places[count++] = base ? base : "";
		if (app_folder(base, beside_app, sizeof(beside_app)))
			places[count++] = beside_app;
		if (saves)
			places[count++] = saves;
		places[count++] = "";
		for (size_t place = 0; place < count && !found; place++)
		{
			FILE *probe;

			snprintf(folder, sizeof(folder), "%sassets", places[place]);
			snprintf(layout, sizeof(layout), "%s/data/layout.json", folder);
			if ((probe = fopen(layout, "rb")) != NULL)
			{
				fclose(probe);
				found = folder;
			}
		}
		if (!found)
			return fail("The game's assets are missing.", "No folder 'assets' beside the game.");
		if ((problem = assets_load(found)) != NULL)
			return fail("The game's assets cannot be read.", problem);
	}
	SDL_free(base);
	SDL_free(saves);

	window = SDL_CreateWindow(TITLE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
		2 * 320 * WINDOW_SCALE, S32_VIDEO_HEIGHT * WINDOW_SCALE, SDL_WINDOW_RESIZABLE);
	renderer = window ? SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED) : NULL;
	if (window && !renderer)
		renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
	texture = renderer ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING,
		2 * S32_VIDEO_MAX_WIDTH, S32_VIDEO_HEIGHT) : NULL;
	if (!texture)
		return fail("The window could not be opened.", SDL_GetError());
	SDL_RenderSetIntegerScale(renderer, SDL_FALSE);
	SDL_SetTextureScaleMode(texture, SDL_ScaleModeNearest);

	/* the mix at the YM3438's rate; SDL takes it to the device's */
	SDL_zero(wanted);
	wanted.freq = (int)sound_chips_mix_rate();
	wanted.format = AUDIO_S16SYS;
	wanted.channels = 2;
	wanted.samples = 1024;
	audio = SDL_OpenAudioDevice(NULL, 0, &wanted, NULL, 0);
	if (audio)
		SDL_PauseAudioDevice(audio, 0);

	/* the board, the video, the sound board and the game, as the headless runs set them up */
	s32_board.irq_changed = on_irq_changed;
	s32_board.controls_update = on_controls_update;
	s32_board.log = on_log;
	s32_board.frame_timing = true;
	s32_board.program_at = data_byte_at;
	s32_init(NULL);
	s32_video_init_graphics(assets_graphics());
	s32_board.frame_shown = on_frame_shown;
	s32_board.sound_at = assets_sound_data;
	s32_board.sound_byte_at = assets_sound_byte;
	s32_board.sound_offset_of = assets_sound_offset;
	s32_board.pcm_at = assets_pcm_byte;
	sound_chips_attach();
	sound_cpu_attach();
	if (!script)
	{
		load_eeprom();
		load_backup_ram();
	}
	program_reset();
	program_frame_done = on_frame_done;
	next_frame = SDL_GetPerformanceCounter();

	program_run();

	save_eeprom();
	save_backup_ram();
	if (hashes)
		fclose(hashes);
	if (video_hashes)
		fclose(video_hashes);
	if (sound_hashes)
		fclose(sound_hashes);
	if (audio)
		SDL_CloseAudioDevice(audio);
	SDL_Quit();
	return 0;
}
