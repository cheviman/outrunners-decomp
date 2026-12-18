"""
Name:        game_profile.py
Description: what the shared decompiler core (tools/core) needs to know of OutRunners: where the game is,
             its ROM set, and its settings
Version:     0.1.0
Created:     25-10-2026
Modified:    06-11-2026
Author:      Sebastian Toyos

The core (arcade-decomp: the decompiler, the V60 and Z80 frontends, the analysis, the checks) is the same
for every game; this module gives it OutRunners': the repository's root, the ROM set's module
(orunners_rom: the regions as the board has them), the names the generated files carry, and the
decompiler's settings for the V70 program, which it puts in the core's modules when it is imported: the
structures (the objects, 0x100 bytes; the screen's car, at 1000 of the screen's block; the block of the
screen a task runs, R25; the objects' area below it), the fixed ones (the two screens' blocks, the race
records), the registers the whole program shares and what they hold, the game's variables (from R24,
0x20E000), the object handler's slot, and the sound board's chip for the Z80 program (its MultiPCM).
"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "core"))

import orunners_rom as rom  # noqa: E402
from decompiler import constants
from decompiler import dataflow
from decompiler import function
from decompiler import memory
from decompiler import pointers
from decompiler import signatures

ROOT = Path(__file__).resolve().parents[1]
GAME = "OutRunners (arcade, Sega System Multi 32)"      # in the generated files' headers
ROM_SET_TITLE = "OutRunners (orunners, World)"
CPU = "V70"
BINARY = "orunners"                             # its executables: orunners_game_headless, orunners_headless
GUARD = "ORUNNERS"                           # the generated headers' include guards: ORUNNERS_GAME_H...

# the program's structures, registers and variables (decompiler/pointers.py, memory.py, signatures.py)
pointers.STRUCTS = {"object": 0x100, "car": 0x300, "screen": 0x6000, "object_area": 0x8000}
pointers.VARIABLES = 0x20E000
pointers.PLAYERS = (0, 0, 0)
pointers.CONTEXT_KINDS = {20: ("object", 0), 23: ("car", 0), 25: ("screen", 0)}
pointers.OBJECT_REGISTERS = (20,)
pointers.OWN_REGISTERS = (20,)
pointers.HANDLER_FIELD = ("object", 4)
pointers.VARIABLE_BLOCKS = {0x20E600: 0x80,      # the settings, which the test mode walks with R20
                            0x20E716: 0x19}      # the memory test's results, which it writes through R20
pointers.WORK_RAM = (0x200000, 0x220000)
# the board's devices (runtime/src/machine.c): the sprite control, the two screens' palettes and mixers, the
# link board's registers (its memory, a byte on each halfword, is an area: memory.HALF_AREAS), the two I/O chips,
# the interrupt controller, the random number generator, and where the boot writes and the board maps nothing
pointers.DEVICE_AREAS = ((0x500000, 0x500010), (0x600000, 0x700000), (0x801000, 0x801004),
                         (0xC00000, 0xD00010), (0xD80000, 0xD80010), (0xE00000, 0xE00010), (0xE80000, 0xE80004))
pointers.BASE_KINDS = {0x208000: ("screen", 0), 0x218000: ("screen", 0)}
pointers.PAGE_LINK_KINDS = {"screen": ("object", 0)}
pointers.NESTED = {"screen": ((0x1000, 0x300, "car"),)
                  + tuple((0x2000 + 0x20 * n, 0x20, "road_segment") for n in range(128)),    # the course's ring
                   "object_area": ((0x100, 0x100, "object"), (0x200, 0x100, "object_list"),
                                   (0x300, 0x100, "object_list"))
                   + tuple((0x400 + 0x100 * n, 0x100, "object") for n in range(124))}
pointers.BELOW = {"screen": (0x8000, "object_area")}
pointers.INSTANCES = {0x208000: ("screen", 0x6000), 0x218000: ("screen", 0x6000), 0x20FB00: ("race", 0x80),
                      0x20FB80: ("race", 0x80), 0x20FC00: ("race", 0x80), 0x20FC80: ("race", 0x80)}
# records the code reaches by a number from a fixed address, whose places have names of their own: each screen's
# page of the sound RAM, by the screen's index (set_tyre_noise)
pointers.NUMBERED_RECORDS = {0x700700: "screen_sound_page"}
memory.WORK_RAM = (0x200000, 0x220000)
memory.VARIABLES = 0x20E000
# the program's data is the game's assets, loaded by name (runtime/src/assets.c): its tables are pointers the
# loader sets (NAME_data), and an address the code holds reaches its data through data_at()
memory.LOADED_TABLES = True
memory.ROM_MACRO, memory.ROM_FUNCTION = "DATA", "data_at"
pointers.ROM_FUNCTION = "data_at"
SOUND_LOADED_TABLES = True    # the sound program's tables too: sound/support.h's sound_tables
memory.PLAYER_FIELDS = ()
memory.BUS_ONLY = []
memory.CANONICAL = rom.canonical_address
memory.NAMED_COPIES = False     # a constant in a mirror of the code ROM may be no address (the memory test's counts)
memory.NAMED_BASES = {0x208000: "SCREEN_1", 0x218000: "SCREEN_2", 0x20FB00: "RACE_1", 0x20FB80: "RACE_2",
                      0x20FC00: "RACE_COPY_1", 0x20FC80: "RACE_COPY_2"}
# the game's state, struct game, which the C reaches through game (game->game_frame_count): the work RAM, a
# 64 KB page for each screen, its objects' area below its block; the game's variables after screen 1's block,
# then the race records: this cabinet's two players', and the copies of every player's (eight with the link,
# whose records link_receive_records brings in); after screen 2's the race records the ISDN link brings in,
# and the stacks
memory.STATE = "game"
memory.STATE_BLOCKS = ((0x200000, "object_area_1", "object_area", 1), (0x208000, "screen_1", "screen", 1),
                       (0x20E080, "coin_meters", "coin_meter", 4),
                       (0x20E600, "eeprom", "eeprom_contents", 1),
                       (0x20FB00, "races", "race", 2), (0x20FC00, "race_copies", "race", 8),
                       (0x210000, "object_area_2", "object_area", 1), (0x218000, "screen_2", "screen", 1),
                       (0x21E000, "isdn_races", "race", 8), (0x21F000, "stacks", None, 0x1000))
# a copy whose ends are each one exact thing of its size is typed C (memset from zero_block, the ROM's 400 bytes of
# zeros; an assignment between two of the same type)
memory.TYPED_MOVES = True
memory.UNREAD_ADDRESSES = False    # ram.h's #define NAME_ADDRESS only for the addresses the C reads (phase 2)
# a place of the state is a C pointer from where it is made to where it is read: locals that only carry it,
# parameters whose callers all pass one (phase 2, typed pointers)
memory.TYPED_POINTERS = True
memory.ZERO_BLOCK = (0x100800, 0x100C00)
# the game's variables the code reaches only by name, never by its address (63 of them: none an array the code indexes
# past, none sharing bytes with another name, none read with the next ones at once; the ones it writes by their
# address stay in the work RAM: the settings the EEPROM is read into, the screens' VBLANK counts, the analog inputs,
# the coin sounds, the tile banks, and the seats' bookkeeping bytes, read as the halfword the backup keeps) live in
# struct world in the host's memory, and only there (step 9, p9: the projection that put them at their places in the
# work RAM for the board's hash is gone; the state's hash reads struct world)
memory.HOST = "world"
memory.HOST_VARIABLES = frozenset(("waiting_task_stack", "vblanks_since_start", "debug_timer_rounds",
                                   "sprite_list_buffers", "sprite_lists_set_up", "single_task", "game_frame_count",
                                   "send_video_registers", "task_swapping", "second_task_waiting",
                                   "timer_interrupts_left", "vblank_counter", "cleared_on_race_over", "car_numbers",
                                   "link_wait_frames_start", "total_time_count", "player_count", "link_off",
                                   "link_failed", "link_wait_frames", "network_check_blink_counter",
                                   "isdn_players_this_side", "isdn_players_other_side", "link_wait_count",
                                   "chute_entry_offset", "seat1_coin_units", "seat2_coin_units", "wheel_motor",
                                   "switches", "previous_switches", "switches_pressed", "switches_released",
                                   "second_io_chip_port_f", "seat_1_player", "seat_1_wheel", "seat_1_gas",
                                   "seat_1_brake", "seat_2_player", "seat_2_wheel", "seat_2_gas", "seat_2_brake",
                                   "lcd_send_buffer_1", "lcd_send_buffer_2", "lcd_restart_frames", "lcd_send_step",
                                   "lcd_busy", "lcd_init_step", "test_mode_on", "test_mode_flags", "test_mode_cursor",
                                   "test_mode_page_cursor", "test_mode_routine", "test_mode_buttons",
                                   "test_mode_buttons_previous", "test_mode_buttons_pressed",
                                   "test_mode_buttons_released", "test_mode_blink_timer", "sound_test_number_a",
                                   "sound_test_number_b", "test_mode_sound_queue_write", "test_mode_sound_queue_read",
                                   "test_mode_sound_queue", "test_mode_privilege_mode"))
memory.HOST_SYNCED = frozenset(("test_mode_memory_test_words", "unrolled_copy"))
# (the settings, read from and written to the EEPROM by halfwords in the V70's order, and their checksums)
memory.V70_ORDER_WALKS = {"eeprom_contents": ("game->eeprom", {"eeprom_read_settings": "settings",
                                                               "eeprom_write_settings": "settings"})}
memory.V70_ORDER_FORMS = {"crc16": ("eeprom_contents", "data", "byte_count", ("load_settings", "eeprom_write_settings"))}
# (the clears of the game's variables, 20E000-20FFFF, at the boot and after the test mode: the scenarios that leave
# the test mode or reset the board show them)
memory.HOST_SYNCED_WALKS = {"boot": ("clear_address = &game->waiting_task_frame",),
                            "second_task": ("clear_address = &game->waiting_task_frame",)}
memory.CODE_FIELDS = frozenset(("object.handler", "test_mode_routine"))
# the objects' and the cars' fields that hold an address in the program ROM, typed pointers in their host part
# (host_of(object)->family.member, host_of(car)->member); the clears of their bytes after which the C makes them
# again from them
memory.ROM_FIELDS = frozenset(("object.automatic_panel.palette_list", "object.branch_arrow.palette_list",
                               "object.car_name_letter.palette_list", "object.manual_panel.palette_list",
                               "object.race_background.next_page_words", "object.race_opening.sound_list",
                               "object.staff_credits_code.code_place", "object.stage_end_sounds.sound_list",
                               "object.step_palette.palette_list", "object.title_logo.palette_list",
                               "object.title_logo_copy.palette_list", "object.title_screen.wave_times",
                               "object.welcome_letter.palette_list",
                               "object.backdrop.data", "object.backdrop_flashing.data",
                               "object.backdrop_landmark.data", "object.backdrop_translucent.data",
                               "object.flagman.record", "object.goal_parade.record", "object.kangaroo.record",
                               "object.moving_scenery.record", "object.palette_cycle.data",
                               "object.road_crosser.record", "object.road_row.record", "object.santa_sleigh.record",
                               "object.sounding_scenery.record", "object.start_balloon.record",
                               "object.start_flagman.record", "object.start_gate.record", "object.sunset_fade.data",
                               "object.swooping_helicopter.record",
                               # (the hit boxes the handlers keep, item_hit_box records inside their records, and
                               # the lists and scripts they walk)
                               "object.flashing_scenery.hit_box", "object.road_row.hit_box",
                               "object.start_gate.hit_box", "object.traffic.hit_box",
                               "object.sounding_scenery.sound_entry",
                               "object.goal_actor.script", "object.goal_actor.step",
                               "object.palette_cycle.palette_list", "object.palette_fade.from",
                               "object.palette_fade.to", "object.road_tiles_change.data",
                               "object.traffic_spawner.list", "object.turntable_scenery.item_list",
                               # (the views of race_car's: host_of(first_rider)->seat_places, memory.ROM_VIEWS)
                               "race_car_rider.seat_places", "race_car_spray.kind_animations",
                               "race_car_spray.wheel_places",
                               # (what the road's stream, the traffic's lists and lines and the radio give the
                               # objects they start, 3c.4 (d): the first four hold a link of another kind at other
                               # times, memory.ROM_ALIASES; the followers run traffic's code, with its hit box)
                               "object.aurora.animation_list", "object.flashing_scenery.palette_cycle",
                               "object.song_title.text", "object.traffic.record", "object.traffic_follower.record",
                               "object.traffic_follower.hit_box", "object.pulled_vehicle.record",
                               "object.pulled_vehicle.hit_box",
                               # (the road's stream of objects: its next entry, or its fork's branches)
                               "object.road_object_stream.stream",
                               # (the screens' cars: struct car, host_of(player_car)->member)
                               "car.course_entry", "car.crash_table", "car.gear_ratios", "car.handling", "car.surface_entry_1",
                               "car.surface_entry_2", "car.torque_curves",
                               # (the lists the handlers walk whose kinds the loader makes native, 3c.4 (c1): the
                               # sunset's fade list, the demo captions' cues, the DJ's remark routines)
                               "object.sunset_fade.fade_list", "object.demo_captions.timeline",
                               "object.car_radio.remark_list",
                               # (the screens' links: host_of(screen)->member)
                               "screen.dj_mouth_shapes", "screen.lcd_scroll_request", "screen.lcd_scroll",
                               "screen.road_palette_fades", "screen.unpack_source",
                               # (the queue of palettes to upload and the ring of tile pages to unpack, each
                               # record's link: memory.ROM_QUEUES)
                               "palette_upload.colour_record", "unpack_request.packed_data",
                               # (the state's variables: world->name)
                               "global.test_mode_prompt_text"))
# the screens' links to the race record each shows (a race copy, 20FC00 or 20FC80), the cars' to their objects, and
# the objects' to other objects (the one that started them, or one they follow) and to the background's page
# words, tile banks and tilemap registers, kept as pointers (not the fade watchers' fades: arrays of links the code walks by their bytes)
memory.RAM_FIELDS = frozenset(("screen.race_copy", "screen.sprite_list_last", "screen.sprite_list_limit", "screen.race", "screen.host_record", "screen.last_record",
                                "screen.next_sprite_place",
                                "object_area.frame_list", "object_area.next_frame_list",
                                "screen.ahead_record", "screen.behind_record", "screen.shown_view", "car.object",
                                "object.automatic_panel.choice", "object.car_attendant.car_select",
                                "object.car_caption.car_select", "object.car_gears_caption.car_select",
                                "object.car_presentation.staff_credits_code", "object.car_radio.title",
                                "object.car_select.scroll_x_address", "object.car_select.scroll_y_address",
                                "object.car_select.second_scroll_x_address",
                                "object.car_select.second_scroll_y_address", "object.car_select_entries.car_select",
                                "object.choice_flag.entries", "object.choice_flag.top_flag",
                                "object.choice_flag_number.flag", "object.coin_prompt_message.prompt",
                                "object.entry_countdown.car_ring", "object.goal_actor.scene",
                                "object.manual_panel.choice", "object.name_entry_lcd.name_entry",
                                "object.name_entry_letter.name_entry", "object.place_count.number",
                                "object.pulled_vehicle.leader", "object.race_background.page_word_address",
                                "object.race_background.scroll_x_address", "object.race_background.scroll_y_address",
                                "object.race_background.tile_bank_address",
                                "object.race_background_fade_watch.background",
                                "object.race_background_lower_animation.page_word_address",
                                "object.race_background_upper_animation.page_word_address", "object.race_car.record",
                                "object.ranking_background.cleared_scroll_x_address",
                                "object.ranking_background.cleared_scroll_y_address",
                                "object.ranking_background.pages_address", "object.ranking_background.ranking",
                                "object.ranking_background.scroll_x_address",
                                "object.ranking_background.scroll_y_address",
                                "object.ranking_background.second_scroll_x_address",
                                "object.ranking_background.second_scroll_y_address",
                                "object.ranking_background.tile_bank_address",
                                "object.ranking_background.zoom_center_x_address",
                                "object.ranking_background.zoom_center_y_address",
                                "object.ranking_background.zoom_x_address",
                                "object.ranking_background.zoom_y_address", "object.ranking_course_banner.ranking",
                                "object.ranking_record_character.ranking_record", "object.road_surface.page_register",
                                "object.road_tiles_change.road", "object.route_map.pages_address",
                                "object.route_map.register_scroll_x_address",
                                "object.route_map.register_scroll_y_address", "object.route_map.scroll_x_address",
                                "object.route_map.scroll_y_address", "object.route_map.second_pages_address",
                                "object.route_map.second_register_scroll_x_address",
                                "object.route_map.second_register_scroll_y_address",
                                "object.route_map.second_scroll_x_address",
                                "object.route_map.second_scroll_y_address",
                                "object.route_map.second_tile_bank_address", "object.route_map.tile_bank_address",
                                "object.route_map.zoom_center_x_address", "object.route_map.zoom_center_y_address",
                                "object.route_map.zoom_x_address", "object.route_map.zoom_y_address",
                                "object.route_map_car.route_map", "object.route_map_checkpoint.leg",
                                "object.route_map_landmark.route_map", "object.route_map_leg.map",
                                "object.route_map_leg_car.leg", "object.route_map_sign.route_map",
                                "object.select_car_heading.car_select", "object.select_instruction.car_select",
                                "object.shift_up_hint.indicator", "object.stacked_choice_flag.below",
                                "object.staff_credits_code.presentation", "object.title_car_driver.car",
                                "object.title_car_passenger.car", "object.title_rider.car",
                                "object.title_screen.pages_address", "object.title_screen.scroll_x_address",
                                "object.title_screen.scroll_y_address", "object.title_screen.second_pages_address",
                                "object.title_screen.second_scroll_x_address",
                                "object.title_screen.second_scroll_y_address",
                                "object.title_screen.second_tile_bank_address",
                                "object.title_screen.tile_bank_address", "object.traffic.leader",
                                "object.traffic_follower.leader", "object.transmission_choice.car_select",
                                "object.transmission_label.panel", "object.turntable_car.car_select",
                                "object.turntable_scenery.car_select", "object.waiting_banner.car_select"))
# the ROM fields that hold a number at other times, and the number's name: lcd_scroll is the text lcd_update scrolls
# in (lcd_scroll_step 0-1), then the count of spaces still to shift in after it (2-3); test_mode_blink_address is
# the prompt's text record on the prompt pages (test_mode_prompt_text), the cursor's cell of the text layer on the
# pages with a cursor
memory.ROM_MIXED = {"screen.lcd_scroll": "lcd_scroll_spaces", "global.test_mode_prompt_text": "test_mode_blink_address"}
# (sunset_fade_start lists the fades it starts from +18 on, 4 bytes each, over its fade list's address at +38
# with the ninth: stage 5's, Hawaii's sunset)
memory.ROM_OVERWRITTEN = frozenset(("object.sunset_fade.fade_list",))
# the ROM fields whose place holds a link to another kind at other times, by the other name, and what in the object
# says so: the record the spawner gives, in state 0, and the list, text or animations in it, from then on; a line of
# traffic's record, for the two handlers that start one, and the leader's own, for the handler it goes on with
memory.ROM_ALIASES = {"object.aurora.record": ("object.aurora.animation_list", "state", (0,)),
                      "object.flashing_scenery.record": ("object.flashing_scenery.palette_cycle", "state", (0,)),
                      "object.song_title.record": ("object.song_title.text", "state", (0,)),
                      "object.traffic.line": ("object.traffic.record", "handler", ("traffic_car_start_convoy",
                                                                                   "traffic_figure_start_team"))}
# what the road's stream and the traffic's lists give the object they start (at +18, its parameter): the pointer the
# loader makes of it by the entry's handler. The stream's may be a number (ambient_sound's), which stays beside it
memory.ROM_OBJECT_LINKS = {"road_object_stream_entry.parameter": "record", "traffic_spawn_entry.record": "record"}
# (the lists of objects' pairs: the link of each, at +80, its list_data; every handler of theirs keeps one there)
memory.ROM_OBJECT_LINKS["object_list_pair.data"] = "data"
memory.ROM_OBJECT_PLACES = True
# (their negative entries are how many bytes back the list goes on: whole entries in the 8 lists of the ROM)
memory.ROM_BACK_LISTS = frozenset(("aurora_animations", "flashing_scenery_palettes", "object_palette_steps",
                                   "palette_cycle_step"))
# the kinds of the program's data whose links the C passes through parameters as typed pointers (the test
# mode's text records: test_mode_draw_texts(character, test_mode_menu_text))
memory.ROM_PARAM_KINDS = frozenset(("test_mode_text_line", "sprite_text_record", "text_layer_record",
                                    # (race_car_put_sprite's palette words and kanji_text_viewer_draw_line's text,
                                    # taken by value and handed back moved)
                                    "sprite_palette_words", "kanji_text",
                                    # (the palette fade lists start_palette_fades and its two kin walk, and the two
                                    # palettes start_palette_fade takes from an entry)
                                    "palette_fade_list", "palette_fade_entry", "palette_colours",
                                    # (the song titles' records: start_song_title, car_radio_show_title)
                                    "song_title_record",
                                    # (3c.5: the pictures' setups, the packed data, the lists of tile pages, the
                                    # palettes and their lists, and the texts' characters)
                                    "background_setup", "coin_chute", "kanji_character_rows",
                                    "packed_bytes", "tile_page_entries", "palette_block",
                                    "palette_block_list", "palette_record", "text_characters"))
# the arrays of a record's the code walks on to from its start: colours = colour_block->colours, characters =
# text_record->characters, entry = colour_list->entries
memory.ROM_FOLLOWING = {"palette_block.colours": "palette_colours",
                        "palette_block_list.entries": "palette_block_entry",
                        "sprite_text_record.characters": "text_characters",
                        "stage_result_place_text.characters": "text_characters",
                        "stage_result_text.characters": "text_characters",
                        "text_layer_halfword_record.characters": "text_halfword_characters",
                        "text_layer_record.characters": "text_characters"}
# (a list of tile pages or a text may be one an object puts together in itself)
memory.ROM_KIN = {"text_characters": ("object_text_characters",), "tile_page_entries": ("object_tile_pages",)}
# (the address after the text they draw: the next record's, in a list of them)
memory.ROM_NEXT_RECORDS = frozenset(("draw_text", "print_text_layer"))
memory.ROM_QUEUES = frozenset(("palette_upload", "unpack_request"))
# (the queue of palettes has 127 records, and its code lets 128 in: the last one over unpack_state and the ring's places)
memory.ROM_QUEUES_PAST = frozenset(("palette_upload",))
# (queue_palette_list's bit: the record is a list of palettes, not one)
memory.ROM_FLAGS = {"palette_upload.colour_record": ("list_flag", 0x80000000)}
memory.ROM_ANY = {"palette_record": ("palette_block", "palette_block_list")}
memory.BYTE_PAIRS = frozenset(("test_mode_backup_data_clear_run", "unpack", "unpack_queued_step"))
# (a register that held a number, then the record it picks)
memory.ROM_OWN_POINTERS = frozenset((("attract_lamps_update", "attract_lamp_step"),
                                     ("insert_coin", "coin_chute_variant"),
                                     ("kanji_text_viewer_character_address", "kanji_character_rows"),
                                     ("road_row_draw", "sprite_size_step"),
                                     ("road_row_pair_draw", "sprite_size_step"),
                                     ("test_mode_bookkeeping_draw_histogram", "test_mode_characters"),
                                     ("unpack_list", "packed_bytes")))
# (the exchange of the script's two places)
memory.ROM_TEMPS = frozenset((("goal_actor_run", "goal_actor_script_words"),
                              ("unpack_list", "packed_block_entry"),
                              ("unpack_tile_pages", "tile_page_entries")))
# (what they go on with after a call)
memory.ROM_SLOTS = frozenset((("car_select_run", "car_select_tilemap_setup"),
                              ("turntable_scenery_show", "turntable_scenery_item")))
# (the screen's arrays reached by a count of bytes: &screen->projected_segments[projected_offset / 16u])
memory.STATE_BYTE_COUNTS = {("draw_object", "depth_list"): "proved",
                            ("player_car_publish", "view"): "proved",
                            ("clear_published_car", "view"): "proved",
                            ("draw_object_between_segments", "projected_segment"): "proved",
                            ("draw_object_from_road_edge", "projected_segment"): "proved",
                            ("draw_object_from_road_edge_unshifted", "projected_segment"): "proved",
                            ("draw_object_from_road_edge_doubled", "projected_segment"): "proved",
                            ("draw_object_at_car_window_segment", "projected_segment"): "proved",
                            ("draw_object_at_segment", "projected_segment"): "proved",
                            ("draw_object_at_car_window_segment_on_road", "projected_segment"): "proved",
                            ("road_row_draw", "road_segment"): "proved",
                            ("road_row_draw", "projected_segment"): "proved",
                            ("road_row_draw", "depth_list"): "proved",
                            ("road_row_pair_draw", "road_segment"): "proved",
                            ("road_row_pair_draw", "projected_segment"): "proved",
                            ("road_row_pair_draw", "depth_list"): "proved",
                            ("fork_branch_draw", "depth_list"): "proved",
                            ("race_car_draw_link", "depth_list"): "proved",
                            ("start_object", "object"): "proved"}
# a pointer to a record of the state's that a definition leaves at one of its fields (load_settings' settings at
# eeprom_write_count, the bytes the crc goes over) keeps its record, and the field's address where the code reads it
memory.STATE_INTERIOR_SETS = True
# the screen's ring of sprite places: every pointer into it the code keeps is into the current screen's (the screen's
# next_sprite_place, set up at its own ring by init_sprite_lists, and moved only by the masks of draw_object_smoothed
# and the road rows, & EFFF, which keep it in its 64 KB page and its 4 KB ring)
# (and the screen's ring of road segments, screen + 2000 and & AFFF: the course's segments around the car, each move a
# step on of less than the ring, 80 segments, before the mask brings it back)
memory.STATE_RINGS = {("screen", "sprite_places"): "proved", ("screen", "road_segments"): "proved"}
# the screen's object area, 8000 bytes below it (pointers.BELOW): object_area_of(screen)
memory.STATE_BELOW = True
# the addresses of the state's places a constant on from a pointer the C keeps, by their names
memory.STATE_KEPT_PLACES = True
# the pointers that walk their records on past their record's end (the time digits)
memory.STATE_WALK_RECORDS = True
# the parameters that walk their records and come in past their start (the hit box at its record field, the link
# event and the LCD text of a screen): pointers to the record, which the callers give
memory.STATE_ENTRY_OFFSETS = True
# R12 and R14's values that a call hands back or takes in C, in the functions where they are the global variables:
# locals, when nothing else in their webs goes to another function (player_car_drive's next segment)
memory.SCRATCH_HANDED = True
# (the next digit's record, kept on the stack across draw_object; step 7, context, third round: the screen the
# vertical blank interrupted, kept on the stack while it works on both screens' mixers, then put back; the join of
# the third round: update_coins' screen, kept on the stack the same way)
memory.STATE_SLOTS = frozenset((("time_digits_draw", "time_digit"), ("int_vector_40", "screen"),
                                ("update_coins", "screen")))
# (the pointers moved by bytes that are whole records)
memory.ROM_BYTE_COUNTS = {("route_map_update", "background_setup"): "proved",
                          ("stage_result_line_draw", "stage_result_place_text"): "proved",
                          ("player_car_update", "crash_entry"): "proved",
                          # (a piece's sprite is three times its first size step's number, and an object's size step
                          # three times its own: the index is in fours of bytes)
                          ("draw_object_one_piece", "sprite_size_step"): "data",
                          ("draw_object_smoothed", "sprite_size_step"): "data",
                          ("fork_branch_sprite", "sprite_size_step"): "data",
                          ("put_object_sprites", "sprite_size_step"): "data",
                          ("race_car_put_flat_sprite", "sprite_size_step"): "data",
                          ("race_car_put_sprite", "sprite_size_step"): "data",
                          ("road_row_draw", "sprite_size_step"): "data",
                          ("road_row_pair_draw", "sprite_size_step"): "data",
                          # (a view's places are 16 bytes, and the riders' are 8 and 12 into them)
                          ("race_car_draw_part", "car_part_place"): "data",
                          ("rider_gesture_place", "car_part_place"): "data",
                          # (chute_entry_offset is 0, or 14 with the chutes shared)
                          ("insert_coin", "coin_chute_variant"): "data"}
# (network_check_blink_text takes its text record in R20, the object's register, where the network check's waits put
# it just before: R26 is none of theirs)
memory.CONTEXT_PARAMETERS = {"network_check_blink_text": (20, 26)}
# (crc16 goes over the settings, all of them in game->eeprom, which has none of the C's own variables, and over
# the program's signature)
memory.ANY_PARAMETERS = {("crc16", 10): "data"}
# (bookkeeping_copy's source: the defaults, or the bookkeeping or its backup, in the RAM the sound program shares)
memory.BOARD_KIN = {"bookkeeping_words": "bookkeeping_halfwords"}
memory.ROM_PARAM_KINDS |= {"bookkeeping_words", "checked_bytes"}
# (the draw mode's routine, which draw_object hands back with the sprite list full, and the one of the courses'
# last command, which init_screen leaves in R0: R26 is none of their own)
memory.JUMP_INDEXES = {"draw_object": (0xEAEE, 26), "init_screen": (0x13D88, 26)}
# (a road row's places of the frame before, in the ring, or the blank places: its register is no part of the V70)
memory.TABLE_PLACES = {"road_row_draw": (0xF61E, 0xF7DD, 28, 33, "previous_sprite_words"),
                       "road_row_pair_draw": (0xF96C, 0xFB1B, 28, 33, "previous_sprite_words")}
# (the objects' own texts, and a fade's own list)
memory.STATE_PLACES = True
memory.ROM_FIELD_SYNCS = frozenset((("reserve_object_slot", "set_halfwords"), ("start_object", "slot"),
                                    ("clear_race_state", "set_halfwords")))
# (what start_object hands out, with the bytes earlier starts left, when all the slots are taken: it is on no list, so
# nothing runs it, and no function reads the pointers of another object's host part)
memory.ROM_SPARES = frozenset(("object_area.spare_object",))
# the race car's rider and spray records, which race_car_draw and race_car_draw_spray point into the car with: the
# place of each in race_car's fields
memory.ROM_VIEWS = {"race_car_rider": {"riders": "object.race_car.riders"},
                    "race_car_spray": {"sprays": "object.race_car.sprays"}}
memory.NESTED_ROM_VIEWS = True
# the tables of links the C reads as arrays of pointers, which the loader makes (runtime/src/assets.c):
# handling = car_handlings[model]; sprite_animations[animation]->frame_time
memory.ROM_LINK_TABLES = frozenset(("advertise_sound_texts", "attract_car_names", "background_leaving_fades",
                                    "automatic_panel_palette_lists", "background_lower_animation_tile_pages",
                                    "background_palettes", "background_upper_animation_tile_pages",
                                    "car_presentation_palette_cycle", "car_select_palette", "isdn_connecting_texts",
                                    "isdn_failed_text", "isdn_other_side_text", "isdn_success_text",
                                    "isdn_this_side_text", "isdn_total_text", "link_board_ic_texts",
                                    "manual_panel_palette_lists", "ranking_palette", "route_map_background_palette",
                                    "route_map_palette", "scene_palettes", "title_palette",
                                    "background_palette_fades", "background_register_lists",
                                    "background_road_palettes", "background_tile_page_lists", "car_crash_physics",
                                    "car_gear_lists", "car_handlings", "car_torque_curves", "coin_prompt_lcd_texts",
                                    "coin_setting_descriptions", "communication_texts", "dj_remark_lists",
                                    "ending_actor_lists", "first_attract_car_lists", "fork_branch_piece_animation",
                                    "goal_stops", "grid_road_place_lists", "grid_segment_lists", "kanji_texts",
                                    "privilege_mode_texts", "race_car_rider_places", "road_row_size_shift_lists",
                                    "road_object_streams", "road_row_size_step_lists",
                                    "screen_hardware_records", "sprite_animations", "sprite_list_switches",
                                    "sprite_palettes", "stage_background_object_lists", "stage_courses",
                                    "stage_level_texts", "stage_road_object_lists", "stage_road_palettes",
                                    "steering_wheel_reaction_texts", "test_mode_menu_headings"))
# (no read of a table of links as the number the original holds is left: race_car_put_frame's palette words go out
# through a typed hand-back, symbols.txt's handback lines)
memory.ROM_LINK_NUMBERS = frozenset()
# the record kinds whose records the loader makes as native structs (table.c's game_record_kinds, runtime/src/assets.c
# rom_view), their links the pointers the C keeps: car_handling->steering[wheel], screen_view_defaults[0].draw_distances[1]
memory.ROM_LINK_RECORDS = frozenset(("car_handling", "palette_cycle_record", "screen_view_default",
                                     "sprite_animation", "stage_roadside_surfaces",
                                     # (3c.4 (c1): the palette fade lists and their entries, and the records whose
                                     # link leads to a fade list, with the list or the palette list that follows)
                                     "palette_fade_list", "palette_fade_entry", "road_palette_record",
                                     "stage_road_palette_record", "sunset_fade_record",
                                     # (the lists that hold functions: a function member is the loader's function
                                     # number, enum game_function; remark_routines a list of them)
                                     "object_start_list", "object_list_pair", "traffic_spawn_entry",
                                     "demo_caption_cue", "remark_routines",
                                     # (3c.4 (c2): the records of several sizes, symbols.txt's variant lines: a
                                     # course's and the road's stream of objects', entry = entry->next)
                                     "course_entry", "road_object_stream_entry",
                                     # (3c.4 (d): what the spawned objects take, the lines of traffic, the song titles,
                                     # and the entries with a byte on top of their link: radio_songs[song].sound)
                                     "aurora_record", "flashing_scenery_record", "traffic_record",
                                     "traffic_line_record", "song_title_record", "radio_song", "dj_message",
                                     # (3c.5: a picture's lists of tile pages and of palettes)
                                     "background_setup", "car_select_tilemap_setup",
                                     # (a palette cycle's steps, the groups of the car select's turntable, whose
                                     # lists are so far from them, and the lists of packed blocks, unused)
                                     "palette_cycle_step", "turntable_scenery_group", "packed_block_entry",
                                     # (4c: the tilemaps' set-ups, whose links lead to the copies of the video
                                     # registers in the state: route_map_registers->scroll_x_address a pointer)
                                     "background_registers", "ranking_background_registers", "route_map_registers",
                                     "road_surface_layer_setup", "race_background_layer_setup",
                                     "title_screen_layer_setup"))
# (an animation's entries after its record: a frame's link when positive, else an order, 0, -1 or -2 and the next
# animation's number: frames[i] the pointer, frame_orders[i] the number)
memory.ROM_LINK_MIXED = {"sprite_animation.frames": "frame_orders",
                         # (a list of palettes, or how many bytes back its steps go on; a block's packed data, or
                         # negative at its list's end)
                         "palette_cycle_step.palettes": "bytes_back", "packed_block_entry.source": "end"}
# (draw_object's draw mode and the road object stream's command: the switch is on the number that picks the
# routine, and the C has no code address)
memory.INDEX_SWITCHES = True
memory.CODE_TABLES = True
memory.CODE_LIST_ELEMENTS = "object_handlers"
pointers.RECORD_POINTERS = True
pointers.RECORD_OFFSETS = True
memory.NOTES = {
    "variables": ["/* the game's variables in work RAM, by their addresses (the fields of struct game, at the end);",
                  "   SCREEN_1 and SCREEN_2 are the blocks of the two screens, which the code reaches through screen",
                  "   (R25 of the task that runs each) */"],
    "state": ["/* The game's state: the work RAM (128 KB at 200000 on the board), laid out as the original had it,",
              "   so that each frame's state compares byte for byte with the original's. The code reaches it",
              "   through game: game->game_frame_count; the runtime keeps one (runtime/src/game.c). The stacks are",
              "   the V70's, which the decompiled program does not use */"],
    "host": ["/* the game's variables the code reaches only by name, and the host parts of its records, in the host's",
             "   memory (host.c's) */"],
    "scoped": ["/* work RAM as one family of functions uses it (their scratch variables) */"],
    "tables": ["/* the program's data */"],
    "hardware": ["/* the board's registers by their numbers: device_read8(NAME), device_write8(NAME, value)...; the address",
                 "   of each is projection.c's (board_register_addresses), and register_place(NAME) where the code",
                 "   works a place out from one */"],
    "board": ["/* the board's memories the code uses as plain memory (the video RAM, the sprite RAM, the RAM the",
              "   sound program shares), by name: lvalues through board() */"],
    "areas": ["/* the board's plain memories as the areas of the game's video and sound layer: the video RAM, the",
              "   sprite RAM, the RAM the sound program shares and the link board's memory, each a structure with its",
              "   variables at their places",
              "   (memory.BOARD_AREAS); their bytes are the board's own, which its devices read as the program runs",
              "   (projection.c points them there) */"],
}
# the link board's memory (runtime/src/machine.c: s32_board.comm_ram, a byte on the low lane of each halfword)
memory.HARDWARE = memory.HARDWARE + [(0x800000, 0x801000, "LINK")]
memory.PLAIN_HARDWARE = ("VIDEO", "SPRITE_RAM", "SOUND", "LINK")
# step 5 (a): the board's memories as areas the C names its variables in (video->video_control), their bytes the
# board's (s32/machine.h); the video RAM and the sprite RAM keep 16-bit words in the host's order: a byte there at
# its lane (BYTE_LANES)
memory.BOARD_AREAS = {"VIDEO": ("video", "video_ram", "s32_board.video_ram"),
                      "SPRITE_RAM": ("sprites", "sprite_ram", "s32_board.sprite_ram"),
                      "SOUND": ("shared", "shared_ram", "s32_board.shared_ram"),
                      "LINK": ("link", "link_ram", "s32_board.comm_ram")}
memory.LANE_AREAS = frozenset(("VIDEO", "SPRITE_RAM"))
# (TEXT_CELL is a cell's number in video->text_layer since step 5 (d), no place)
memory.BOARD_PLACE_NAMES = ("VIDEO_RAM", "TEXT_LAYER", "SPRITE_RAM", "SOUND_RAM")
# step 5 (c): blocks inside the areas, as STATE_BLOCKS in the state: each screen's page of the RAM the sound program
# shares, which the C reaches by the screen's number (shared->screen_sound_pages[sound_page].engine_revs) where the
# original keeps the number shifted to the page's offset in a variable (decompiler/block_numbers.py)
memory.BOARD_BLOCKS = ((0x700700, "screen_sound_pages", "screen_sound_page", 2),
                      (0x31F000, "text_layer", "text_layer_cells", 0x780),
                      (0x800000, "bytes", "link_bytes", 0x800),
                      (0x400000, "words", "sprite_words", 0x10000))
# step 9: ... what the game asks the sound for, in the sound's own records (sound/requests.h) and not in the board's RAM
memory.BOARD_OUTSIDE = {"shared->screen_sound_pages": ("sound_screens", "sound/requests.h"),
                        "shared->sound_program_hold": (None, None),    # (the memory test's, which is the runtime's: BOARD_TESTS)
                        "MUSIC_FADE_DELAYS(music_fade_addresses[screen->index])[0]":
                        ("sound_screens[screen->index].music_fade", "sound/requests.h")}
# ... and the MEMORY TEST of the board's chips, the runtime's own: the C has no chips to measure
memory.BOARD_TESTS = {"test_mode_memory_test": (
    "test_mode_memory_test_checksum", "test_mode_memory_test_nibbles", "test_mode_memory_test_halfwords",
    "test_mode_memory_test_words", "test_mode_memory_test_bytes", "test_mode_memory_test_blink")}
# step 5 (d): the text layer's cells by their column and row (game/support.h: TEXT_CELL(column, row), 64 a row)
memory.BOARD_POINTERS = True
# step 5 (f): the link board's memory, a byte for each halfword of address (link->bytes[n]: a halfword written there
# keeps its low byte, one read is 0xFF00 and the byte), its bytes symbols.txt names by their numbers
# (link->bytes[LINK_BOARD_ERROR]); the odd 8006E1 (LINK_ISDN_RECORDS_READY) and 801000-801003 stay registers
memory.HALF_AREAS = frozenset(("LINK",))
memory.ARRAY_NAMES = frozenset(("bytes",))
memory.BOARD_ARRAY_HELPERS = True    # fill_halfwords and LINK_OF over the text layer's cells
# step 7 (a): the sprite RAM's words by their entry, 8 a sprite (game/support.h: SPRITE_WORD(entry, word)), the
# entries the program names by theirs
SPRITE_ENTRIES = {2: "SPRITE_SCREEN_1_JUMP", 3: "SPRITE_SCREEN_2_JUMP", 0x400: "SPRITE_LIST_1_A",
                  0x700: "SPRITE_LIST_1_A_HALFWAY", 0xA00: "SPRITE_LIST_1_B", 0xD00: "SPRITE_LIST_1_B_HALFWAY",
                  0x1400: "SPRITE_LIST_2_A", 0x1700: "SPRITE_LIST_2_A_HALFWAY", 0x1A00: "SPRITE_LIST_2_B",
                  0x1D00: "SPRITE_LIST_2_B_HALFWAY"}


def sprite_entry_name(entry):
    return SPRITE_ENTRIES.get(entry, f"{entry}")


memory.ARRAY_INDEXES = {"text_layer": lambda number: f"TEXT_CELL({number % 64}, {number // 64})",
                        "words": lambda number: f"SPRITE_WORD({sprite_entry_name(number // 8)}, {number % 8})"}
# step 5 (b): the board's registers by their numbers (enum board_register), their addresses only in projection.c
memory.DEVICE_NUMBERS = True
# step 5 (g): the C keeps places of the devices, DEVICE_PLACE(DEVICE, offset), not their addresses: each device's
# window on the bus (runtime/src/machine.c), in the order of their numbers; the palettes in the screen's order, the
# unit its number picks ((number << 19) | (number >> 13) | 0x600000: the screen's palette, PALETTE_1 + number)
memory.DEVICE_PLACES = True
memory.DEVICES = ((0x500000, 0x10, "SPRITE_CONTROLLER"), (0x600000, 0x10000, "PALETTE_1"),
                  (0x680000, 0x10000, "PALETTE_2"), (0x610000, 0x10000, "MIXER_1"), (0x690000, 0x10000, "MIXER_2"),
                  (0x800000, 0x1000, "LINK_MEMORY"), (0x801000, 0x4, "LINK_REGISTERS"),
                  (0xC00000, 0x80, "IO_CHIP_1"), (0xC80000, 0x80, "IO_CHIP_2"),
                  (0xD00000, 0x10, "INTERRUPT_CONTROLLER"), (0xD80000, 0x10, "RANDOM_NUMBERS"),
                  (0xE00000, 0x10, "UNMAPPED_E00000"), (0xE80000, 0x4, "UNMAPPED_E80000"))
# step 5 (l): where the boot writes and this board maps nothing (boot_e00000_bytes, boot_e80000_bytes) as devices of
# their own: the C keeps those writes, as the reference does them, at places of devices that take nothing
# step 5 (i): the link board's memory a device too, for the code that walks it by number (network_check_memory_test:
# its places, DEVICE_PLACE(LINK_MEMORY, 0u)); the rest of the game reaches it as link->bytes[n]
memory.DEVICE_UNITS = {(0x600000, 19): "PALETTE_1"}
# step 5 (j): what holds a device's address in the original holds its place in the C: the screen's fields set at boot
# from screen_hardware_records (native records now, their members the loader's places) and the route map's sea colour,
# from its table of the two palettes' places
memory.ROM_LINK_RECORDS |= frozenset(("screen_hardware",))
memory.DEVICE_FIELDS = frozenset(("screen.palette_ram", "screen.mixer", "screen.io_chip",
                                  "object.route_map.sea_colour_address", "screen_hardware.palette_ram",
                                  "screen_hardware.mixer", "screen_hardware.io_chip",
                                  "route_map_sea_colour_addresses"))
# the video RAM and the sprite RAM are 16-bit words in the host's order (runtime/include/s32/machine.h): a byte
# of the board's memories through board_byte, which finds its lane (game/support.h)
memory.BOARD_BYTE_FUNCTION = pointers.BOARD_BYTE_FUNCTION = "board_byte"
# the census of the program's access widths (width_census.py): the board's memories it looks at, as the bus
# decodes them (first address, past the last, its name, the size that repeats in that range; the program's data
# by rom.canonical_address), and the routines whose accesses say nothing of how the game lays out what they
# reach: the memory test writes and reads back every element at one width, and a copy moves the bytes in order
WIDTH_MEMORIES = ((0x200000, 0x300000, "work RAM", 0x20000), (0x300000, 0x400000, "video RAM", 0x20000),
                  (0x400000, 0x500000, "sprite RAM", 0x20000), (0x700000, 0x800000, "sound RAM", 0x2000))
WIDTH_ROUTINES = ("test_mode_memory_test_words", "test_mode_memory_test_nibbles", "test_mode_memory_test_bytes",
                  "unrolled_copy")
# the string moves out of the program's data name their table: a fill with the zeros' 0, default_settings over
# game->eeprom, a table's values (the LCD's bars by the links that lead to them); and the interrupts' handlers are
# functions' numbers
memory.ROM_COPIES = True
memory.ROM_STATE_RECORDS = {"default_settings": "eeprom_contents"}
memory.INTERRUPT_TABLE = "vector_table"
memory.ROM_LINK_TABLES |= frozenset(("entry_countdown_lcd_texts", "lcd_countdown_bars"))
# (R27 and R28 are not: no function reads what another left in them; player_car_project_road could, were
# its projection pattern to skip every segment, but segment_projection_pattern starts with a 1)
# (nor R12, step 9: a register like the rest; the one reader of what another handler left in it, race_cars_start, takes
# its high half as the page of the car it has just made: memory.PAGE_KEPT_WRITES)
signatures.CONTEXT = (14, 20, 23, 25, 32)
signatures.INITIAL = {32: 0x21F400}
# all of R14 is what the boundary functions, the interrupts and the code after a call through a slot read of what ran
# before them: proved, the least mask that holds (context_masks.py)
signatures.SCRATCH_CONTEXT = {14: 0xFFFFFFFF}
memory.SCRATCH_MASKS_PROVED = True
signatures.CONSTANT = {24: 0x20E000}
constants.GLOBALS_BASE = 24
constants.GLOBALS_VALUE = 0x20E000
dataflow.HANDLER_SLOTS = (0x4,)
function.INTERRUPTS_BEFORE_POLL = True    # the board's events, and their interrupts, come before the poll
function.FRAME_COUNTER = "frame_ready"

# the sound program's board (z80/emit.py): its banked window and its sound chip
SOUND_HARDWARE = [(0xA000, 0xC000, "SAMPLE_BANK"), (0xC000, 0xE000, "MULTIPCM")]
# step 8: the chips whose accesses go into the sound layer's events (sound_symbols.txt's event lines: z80/events.py)
SOUND_EVENT_DEVICES = ("MULTIPCM",)
SOUND_TIME_EVENTS = ("sound_layer_open", "sound_tick_start", "sound_tick_taken")    # (... and none of these)
SOUND_PROGRAM_TIME = False    # (the C keeps no cycles: the runtime gives its tick and its passes their rate)
# the frame each scenario runs the board's MEMORY TEST in (memory.BOARD_TESTS): the board's copies the work RAM and the
# sound RAM into the sprite RAM while it tests them and leaves its last pattern in the video RAM's registers past the
# ones init_video sets (1FF90-1FFFF), and the game, with no chips to test, does neither (the work RAM and the palettes
# stay the same), so its state is compared up to that frame and its picture and sound to the end
BOARD_TEST_FRAMES = {"test_mode": 5102}
SOUND_CHECK = "check_sound"      # (... so its sound is compared in two steps: tools/check_sound.py)
SOUND_PROGRAM_PORTS = (0xA0,)    # (ROM_BANK: the sequences' window on the ROM)
SOUND_LAYER_TABLES = {"synth_patches"}    # (its links are the layer's to follow: synth_note_on, synth_level)
SOUND_NOTES = {
    "variables": ["/* the sound program's variables, in the RAM it shares with the game */"],
    "scoped": ["/* shared RAM as one family of functions uses it */"],
    "tables": ["/* the program's data */"],
    "hardware": ["/* the MultiPCM's registers, by their numbers (sound_device_read8(NAME)...; where each is on the bus",
                 "   is tables.c's sound_register_addresses) */"],
    "state": ["/* The sound program's state: the RAM it shares with the game (8 KB), laid out as the original had it, its",
              "   variables and its arrays of structures at their places. The code reaches it through sound:",
              "   sound->voices[n].note (runtime/src/sound_data.c) */"],
}
# step 5 (m): the sound board's registers by their numbers, as the game's (memory.DEVICE_NUMBERS)
SOUND_DEVICE_NUMBERS = True

# step 6 (a): the noise report counts the sound program's memory model too (noise_report.SOUND_KINDS)
SOUND_MODEL = True
# step 6 (b): the RAM it shares as the sound program's state, one structure the C reaches through sound
# (z80/emit.py: memory.STATE for the sound program; sound_symbols.txt's arrays its blocks)
SOUND_STATE = "sound"
# and its pointers that walk the voices go on across calls (the voice set_voice_modulation_screen_1 hands back:
# sound_symbols.txt's handback lines) and by the register that holds a voice's size (add hl,de with de = 9: voice++)
SOUND_WALK_HANDED = True
SOUND_WALK_HELD = True
# and the sequence players, one per 256-byte page, are pointers that walk them where the code moves within a page
# (ld l,n; inc l; dec l) or onto the next (inc h): sequence_player->delta_time_high
SOUND_PAGED_WALKS = True
# ... and moved by a number of pages the code works out (add a,h; ld h,a), as many records:
# player += (int8_t)(...), the channel player of an effect's channel
SOUND_PAGE_STEPS = True
# and any pointer moved by a register that holds a whole number of its records, walking them or not: the voices'
# add ix,de with de = 9 (voice++)
SOUND_HELD_MOVES = True
# step 6 (g): the voices PUSH HL keeps on the stack across a loop's body are pointers (memory.STATE_SLOTS:
# pushed_music_voice + 1, the voice popped at its MIDI channel and moved 6 on) ...
SOUND_STATE_SLOTS = frozenset({("play_midi_message_screen_1", "voice"), ("play_midi_message_screen_2", "voice"),
                               ("stop_flagged_voices", "voice"), ("take_voice_screen_1", "voice"),
                               ("take_voice_screen_2", "voice"), ("playlist_command", "sequence_player"),
                               ("step_player", "sequence_player")})
# step 6 (i): the players ex de,hl takes into a temporary are pointers (memory.ROM_TEMPS, which the sound program's
# state takes too), and a parameter kept in such a slot or temporary is one (playlist_command's, start_song's) ...
SOUND_TEMPS = frozenset({("start_song", "sequence_player"), ("start_sound", "sequence_player")})
# ... and a byte of a split pair that holds the pair's on every way into a block is not put back there
# (step_player's E before start_sound: z80/pairs.Splitter.same_at)
SOUND_PAIRS_ACROSS_BLOCKS = False
# step 6 (j): the players start_sound and take_sound_command hand each other, pointers both at once
# (memory.STATE_PARAM_CYCLES: the closure of decompile.state_signatures only grows, so neither would be first)
SOUND_PARAM_CYCLES = True
# step 6 (k): LD (HL),0 then LDIR one byte on, as a memset of what it clears (memory.STATE_FILLS: sound_reset's
# shared RAM below the V70's bookkeeping, playlist_command's halves of the players, clear_player's 31 bytes)
SOUND_FILLS = True
# step 6 (l): step_player's ld l,0 then PUSH HL, the player's page, keeps the player (memory.STATE_PAGE_SLOTS)
SOUND_PAGE_SLOTS = True
# step 6 (h): take_voice's stack slot, which keeps the free voice and at another time the oldest one (at its
# allocation_order) and then the bent pitch, a slot for each (z80/pairs.split_slot_webs)
SOUND_SLOT_WEBS = frozenset({"take_voice_screen_1", "take_voice_screen_2"})
# ... and so is a voice handed in at a field of its (memory.STATE_ENTRY_OFFSETS: apply_synth_channel_volume's at its
# layer_voice, one byte in, voice_field->level where it read the byte before)
SOUND_ENTRY_OFFSETS = True
# step 6 (q6): the MIDI queue the sequence players write, DE (D its page, E the index of its next byte), handed down
# sequence_tick's chain of calls: the queue and the index apart, queue->bytes[write_index] (memory.STATE_QUEUE_PAIRS)
SOUND_QUEUE_PAIRS = frozenset({("step_player", "de"), ("fade_music_volume", "de"), ("fade_player_volume", "de"),
                               ("playlist_command", "de")})
# step 6 (t6): its tables of 16-bit links as arrays of pointers the runtime makes when it hooks the program to the
# board (memory.ROM_LINK_TABLES for the Z80, tools/core/z80/links.py; sound_symbols.txt: ADDRESS table NAME[COUNT] u16
# TARGET): sample_pitch_tables[semitone][bend]
SOUND_LINK_TABLES = frozenset({"sample_pitch_tables", "synth_pitch_tables"})
# ... and the semitone's run moved by the pitch bend, a signed number of steps (the runs go on below and above it, so a
# bend reaches the neighbouring semitones: assets/sound/data/tuning.txt): sample_pitch_tables[semitone] + (int16_t)bend
SOUND_LINK_MOVES = {("take_voice_screen_1", "sample_pitch_steps"): "signed",
                    ("take_voice_screen_2", "sample_pitch_steps"): "signed",
                    ("retune_voice_screen_1", "sample_pitch_steps"): "signed",
                    ("retune_voice_screen_2", "sample_pitch_steps"): "signed",
                    ("start_synth_note", "synth_pitches"): "signed", ("retune_synth_voice", "synth_pitches"): "signed"}
# step 6 (t6, b): read_table_word's calls on these tables written as its body in the caller (z80/links.inline_reads),
# the table read by its name there: instruments[program], a link of a table of links, engine_pitches[revs] a value
SOUND_TABLE_READERS = {"read_table_word": frozenset({"instruments", "drum_kits", "bend_range_tables", "engine_pitches"})}
# step 6 (p): ... and the sound sets, whose bytes are copied into the parts (copy_from_data, SOUND_ROM_MOVES)
SOUND_TABLE_READERS["read_table_word"] |= frozenset({"part_templates"})
SOUND_LINK_TABLES |= frozenset({"instruments", "drum_kits", "bend_range_tables"})
SOUND_LINK_TABLES |= frozenset({"part_templates"})    # (step 6 (p))
# ... copied with LDIR into the parts: copy_from_data(&sound->midi_parts[0], sound_set, 0x50u), in the LDIR's time
# (memory.STATE_ROM_MOVES, z80/rom_moves.py), init_parts' PUSH HL keeping the set
SOUND_ROM_MOVES = True
SOUND_STATE_SLOTS |= frozenset({("init_parts", "sound_set_bytes")})
# step 6 (q): ... and playlist_command's jump table, whose entry the JP (HL) after the read jumps to: the switch on
# the command's low nibble, switch (playlist_byte) with cases 0 to 15, not on code addresses (memory.INDEX_SWITCHES)
SOUND_TABLE_READERS["read_table_word"] |= frozenset({"playlist_command_table"})
SOUND_INDEX_SWITCHES = True
# step 6 (r): a register's constant the address of the memory the blocks after its block read and write at it
# (memory.CONSTANTS_ACROSS): skip_midi_data_screen_N's increments of screen_N_midi_read by name, with no
# local holding its address, and the pages' fields at a page's start by the page
SOUND_CONSTANTS_ACROSS = True
# step 6 (s): CC 50's walk of the first 16 bytes of the pitch bends (halfwords) as a byte offset into them, its
# stores set_halfword_byte(sound->screen_1_pitch_bends, bend_byte, 0u), each byte where the Z80 has it
# (memory.STATE_BYTE_WALKS, z80/byte_walks.py)
SOUND_BYTE_WALKS = True
# step 6 (t): synth_patches, a table of links of 32 patches, read by its name (synth_patches[patch_number]) and past
# its links as far as the reader's 8-bit index reaches: the volume functions read entry 7F (every FM
# instrument's byte 1), whose word F80D is a place of the RAM it shares (sequence player 15's bytes), which the
# runtime makes a pointer into it (z80/links.py, SOUND_LINK_REACH)
SOUND_TABLE_READERS["read_table_word"] |= frozenset({"synth_patches"})
SOUND_LINK_TABLES |= frozenset({"synth_patches"})
SOUND_LINK_REACH = {"synth_patches": 0x100}
# step 6 (u): the 16-bit places the Z80 reads and writes a byte at a time through a register pair with nothing
# between (ld l,(ix+2); ld h,(ix+3); ld l,$02; ld (hl),e; inc l; ld (hl),d), one access of the pair each in the C:
# player->position, player->playlist (memory.STATE_PAIR_ACCESSES, z80/pair_accesses.py)
SOUND_PAIR_ACCESSES = frozenset({"sequence_player.position", "sequence_player.playlist"})
# ... a drum kit's note by the MIDI note, 0-7F (3 bytes a note): kit_note = drum_kits[kit] + note_index * 3u
SOUND_LINK_MOVES.update({("play_midi_message_screen_1", "drum_kit_bytes"): "unsigned",
                         ("play_midi_message_screen_2", "drum_kit_bytes"): "unsigned"})
# step 6 (v6): next_voice, the voice the free voice search starts from, a pointer the C keeps in the sound's host part
# (sound_host->next_voice), whose address the generated sound_project puts into the shared RAM's bytes for the board
# and the V70 (memory.STATE_HOST_LINKS; runtime/src/sound_cpu.c brackets each run of the program)
SOUND_HOST_LINKS = frozenset({"next_voice"})
# step 6, a6: the arrays of values of each screen's MIDI channels, its pitch bends and controls, as arrays the C keeps
# typed pointers into (memory.STATE_VALUE_ARRAYS: uint16_t *bend_entry = &sound->screen_1_pitch_bends[channel])
SOUND_VALUE_ARRAYS = {"screen_1_pitch_bends": "pitch_bend", "screen_2_pitch_bends": "pitch_bend",
                      "screen_1_channel_controls": "channel_controls", "screen_2_channel_controls": "channel_controls"}
# step 6 (o): drum_timeout_cursor, the voice drum_timeout_tick visits, a link too, whose bytes hold the address of the
# voice's drum_timeout, 4 bytes in (sound_symbols.txt: u16 voice+4; memory.STATE_HOST_LINK_OFFSETS): the C keeps the
# voice (cursor->drum_timeout, cursor->flags, cursor + 1), the projection adds the 4
SOUND_HOST_LINKS |= frozenset({"drum_timeout_cursor"})
SOUND_HOST_LINK_OFFSETS = True
# step 6 (v): the engine sweep's position, a 16-bit place (a byte at a time through HL) that holds a place of
# engine_sweep_revs, the program's data: a link the C keeps as a pointer into the data in the host part, which the
# runtime turns into the address and back around each run (memory.STATE_HOST_ROM_LINKS, z80/host_links.py)
SOUND_PAIR_ACCESSES |= frozenset({"engine_sweep_position"})
SOUND_HOST_LINKS |= frozenset({"engine_sweep_position"})
SOUND_HOST_ROM_LINKS = True
# step 6 (w): the songs' and the sound commands' records, read by their names (songs[song], sound_commands[command]:
# read_table_word, every call of which is now written in its caller, kept as a function nothing calls), pointers into
# the program's data (sound_data_bytes) as the loader's tables of links give them
SOUND_TABLE_READERS["read_table_word"] |= frozenset({"songs", "sound_commands"})
SOUND_LINK_TABLES |= frozenset({"songs", "sound_commands"})
# ... the sequence players' position and playlist, places of that data a byte at a time through HL, const pointers the
# C keeps in a host record per player (sequence_player_host(player)->position), which the projection writes as the
# window's address and takes back with the player's bank (memory.STATE_HOST_FIELD_LINKS, z80/host_links.py)
SOUND_HOST_FIELD_LINKS = {"sequence_player.position": "data_page", "sequence_player.playlist": "data_page"}
# ... the links the data holds, read where they are: a playlist's jump (F0, in the fixed part) and a song's sequence
# (in the bank its record gives the player), sound_data_link(place, bank) (memory.STATE_DATA_LINKS)
SOUND_DATA_LINKS = {"playlist_command": None, "start_sequence": "sequence_player.data_page"}
# ... and next_sequence_byte's step past the window's end into the next bank: the position runs on through the data
# to the bank's end, sound_bank_end(player->bank), and its set back to A000 goes (memory.STATE_BANK_WRAPS)
SOUND_BANK_WRAPS = {"next_sequence_byte": "sequence_player.data_page"}
# step 9: ... and in the game's own C (SOUND_PROGRAM_TIME False) nothing of the original's memory is left: its state is
# a structure of plain variables, its links pointers in them, the RAM it shared with the V70 gone; the game asks for
# its sounds through the runtime's sound_screens (sound/requests.h). The C with its time (--timed) keeps it all: it is
# what is compared with the reference (memory.STATE_OWN, z80/own_state.py)
SOUND_OWN_STATE = True
memory.NOTES["own_state"] = ["/* The sound program's state (sound->voices[n].note; runtime/src/sound_program.c). What the game asks for is apart, in",
                             "   sound_screens (sound/requests.h) */"]
SOUND_REQUESTS = {"screen_page": ("sound_screen", "sound_screens")}
# (the sweep's variables, in the bytes after screen 1's page's fields)
SOUND_OWN_NAMES = frozenset({"engine_sweep_on", "engine_sweep_wait", "engine_sweep_position", "engine_sweep_down"})
SOUND_COPIED_RECORDS = frozenset({"midi_part"})    # (the sound sets' bytes are its: copy_from_data)
# ... what that C says otherwise: the page of the data a song is in, which only the link it starts from needs; and the
# walk of the voices by the modulation wheel, which the original lets a synthesizer's voice send on past the 30 of them,
# into whatever its RAM holds there, ends at the last one
SOUND_OWN_LINES = {
    "start_sequence": [("\tplayer->data_page = header[0];\n", ""), ("header + 1, player->data_page)", "header + 1, header[0])")],
    "set_voice_modulation_screen_1": [("((uint32_t)handed_back << 8)", "((uint32_t)count_left << 8)")],
    "set_voice_modulation_screen_2": [("((uint32_t)handed_back << 8)", "((uint32_t)count_left << 8)")],
}

# The tables of the race copies' offsets: entry p is player p's record of game->race_copies (1C00 + 80 * p
# from the game's variables, 0 + 80 * p from RACE_COPY_1; nine entries, the last one past the array), so the C reaches
# the record by the player's number, &game->race_copies[player]. The players are the profile's word: 0-7, two for each
# of the link's four machines (network_check_result: (machine - 1) * 2 and + 1, the machine's number the link board's,
# 1-4, or 1 alone), and the race orders, the screens' host_player and the hit cars hold those numbers; the original,
# given a player past 8, would read past the table into the next one's values
memory.STATE_OFFSET_TABLES = {"race_copy_offsets": "data", "race_copy_player_offsets": "data"}
# (and the race copy a hit box is built from, by its racer's player, a byte; and the one of the player a car has hit,
# hit_other, which a hit of kind 2 sets to the hit box's player, player_car_check_car_hits: the profile's word)
memory.STATE_SHIFTED_NUMBERS = {("player_car_build_hit_boxes", "race_copies"): "proved",
                                ("player_car_update", "race_copies"): "data"}
# The cars' hit boxes: the screen's car's own (screen + 500, a box of car_hit_boxes) is a link the C keeps
memory.RAM_FIELDS |= frozenset(("screen.own_hit_box",))
# and the count of the race's boxes, which the code reaches with the pointer it walks them with (counted_places.py)
memory.STATE_COUNTS = frozenset(("screen.hit_box_count",))
# step 7 (b): a depth layer's tail, the low half of the address of the sprite entry its oldest group ends at, a
# pointer into the sprite RAM's words in the page of its screen's sprite list
memory.RAM_FIELDS |= frozenset(("depth_list.tail",))
memory.BOARD_LINK_PAGES = {"depth_list.tail": "sprite_list_last"}
# and step 7's ways of writing the C of the pointers into the sprite RAM and the state (memory.py says each)
memory.BOARD_POINTER_COMPARES = True
memory.BOARD_PASSED_HANDBACKS = True
memory.BOARD_PLACE_MOVES = True
memory.TABLE_CALL_HANDBACKS = True
memory.STATE_LINK_STEPS = True
memory.BOARD_STEP_NUMBERS = True
memory.POINTER_SELF_MOVES = True
# and the boxes' pointer, which player_car_write_hit_box hands back at the next box
memory.STATE_WALK_HANDBACKS = True
# step 7 (c): a race car's riders keep their car as the low half of its address, in their own page
memory.RAM_FIELDS |= frozenset(("object.race_car_occupant.car", "object.rider_gesture.car"))
memory.STATE_LOW_LINKS = frozenset(("object.race_car_occupant.car", "object.rider_gesture.car"))
# step 7 (d): more links into the state kept as pointers
memory.RAM_FIELDS |= frozenset(("screen.leader_record", "screen.traffic_racer_list", "car.window_record",
                                "object.checkpoint_board.passing_order", "object.checkpoint_board.checkpoint_count",
                                "object.stage_result_line.place_address", "object.car_select_entries.race_order",
                                "object.lcd_race_info.order_list", "object.palette_fade.colour_place",
                                "object.palette_fade.difference_place", "object.road_tiles_change.flag"))
# step 7 (e): parameters that point at values of the state's RAM kept as pointers
memory.STATE_ELEMENT_PARAMS = frozenset(("object_text_characters",))
memory.STATE_FIELD_INDEXES = True
# step 7 (g): the bookkeeping in the RAM the sound program shares as an array of halfwords (701F00-701FF9: the checksum,
# the 3E halfwords it sums and their backup 7C bytes on), its values by the names symbols.txt gives them; a value of it
# moved by a number the code works out and a word or a byte of it read as its halfwords
memory.BOARD_BLOCKS += ((0x701F00, "bookkeeping", "bookkeeping_halfwords", 0x7D),)
memory.ARRAY_NAMES |= {"bookkeeping"}
memory.BOARD_ARRAY_COUNTS = True
memory.BOARD_ARRAY_PARTS = True
# step 7 (g): the test mode's pages that hold a value of their own in R20 (current_object) from where they set it
memory.CONTEXT_WALKS = {"test_mode_bookkeeping_draw_totals": (20, 17), "test_mode_bookkeeping_draw_histogram": (20, 17)}
memory.BOARD_ARRAY_HELD_COUNTS = True
# step 7 (i): R20, current_object, is also where the test mode's pages keep the settings they are at (game->eeprom),
# and the bookkeeping they show (the totals' and the histogram's)
memory.CONTEXT_VIEWS = {20: ("current", "object", (("eeprom_contents", "settings"), ("setting_bytes", "setting"), ("bookkeeping_halfwords", "bookkeeping")))}
# step 7 (j): the copies of the program's data into arrays the C names as memcpy
memory.TYPED_TABLE_COPIES = True
# step 7 (k): the test mode's tables of the text layer's cells (the low halves of their addresses in its page) as
# arrays of pointers to the cells, which the loader makes
memory.BOARD_LINK_TABLES = {name: "text_layer" for name in (
    "test_mode_menu_cursor_cells", "volume_adjustment_cursor_cells", "volume_adjustment_cancel_cell",
    "output_test_cursor_cells", "output_test_exit_cell", "sound_test_cursor_cells", "sound_test_exit_cell",
    "game_assignments_cursor_cells", "game_assignments_exit_cell", "coin_assignments_cursor_cells",
    "coin_manual_cursor_cells", "coin_manual_exit_cell", "network_assignments_cursor_cells",
    "network_assignments_exit_cell", "backup_data_clear_cursor_cells", "backup_data_clear_no_cell")}

# step 7, ring: the road's ring of segments
# a segment's field read at the ring's start plus a number of bytes the code works out as whole segments (hits'
# (segment_offset & 7FF) * 2, sprites' ring_offset & FFF), and the projected segment before the first, where
# player_car_project_road's and scenery's walks start: by the segment's number
memory.STATE_RING_RECORDS = True
# the fields that hold a byte offset of a segment of the ring from its start (20 bytes a segment, 0 to FE0): every
# store of them the code makes is proved but two, whose bound is the data's: player_car_update's start on the grid,
# segment 10 + grid_segment_lists[racers - 1][place] (the lists' values are 0 to 7: segments 10 to 17), and
# player_car_build_segment's build_offset, the next segment's address & ring_mask, which its three callers
# (player_car_start_course, player_car_extend_course) pass as FFF. The blocks that clear the car and the views
# (game_modes' set_halfwords of the car, memset of the views) put 0
memory.STATE_RING_OFFSETS = {"car.segment_offset": ("road_segments", ("player_car_update",)),
                             "car.window_offset": ("road_segments", ()),
                             "car.build_offset": ("road_segments", ("player_car_build_segment",)),
                             "view.window_offset": ("road_segments", ())}
# step 7, cells: the tables of cells the test mode walks with a pointer (the memory test's results, the bars of the
# volume adjustment and of the input test): arrays of pointers to the text layer's cells too, and their walking
# pointers pointers into them (memory.BOARD_LINK_WALKS)
memory.BOARD_LINK_WALKS = frozenset(("test_mode_cells",))
memory.BOARD_LINK_TABLES.update({name: "text_layer" for name in (
    "memory_test_result_cells", "volume_adjustment_bar_cells", "input_test_bar_cells")})
# step 7, views: parameters that point at the game's output port images and a seat's pending sounds kept as pointers
memory.STATE_ELEMENT_PARAMS |= {"port_output_bits", "seat_sound_counts"}
# step 7, views: the screens' lamps, a record each screen, reached by the seat's number (GAME_VARIABLES + 4 * index)
memory.STATE_BLOCKS += ((0x20E0C0, "checkpoint_lamps", "lamp", 2), (0x20E0C8, "leader_lamps", "lamp", 2))
memory.STATE_BLOCK_NUMBERS = frozenset(("checkpoint_lamps", "leader_lamps"))
# step 7, views: a state record's fields reached through a number made from the pointer the C keeps to it, through that pointer
memory.STATE_MADE_PLACES = True
# step 7, blocks: the fills with 0 of whole values of an array of the state's, and of the screen's car, which the C
# makes the host part of again after it (car_sync), as memset
memory.TYPED_ZERO_SLICES = True
# step 7, blocks: the tables of the program's data copied into an array of an object's family as memcpy
memory.TYPED_ARRAY_COPIES = True
# step 7, context: the colour a text cell keeps in its high byte while the code writes characters into its low one, a
# constant on every way there, written as the constant (0x6600u | now_testing[0])
memory.KEPT_CONSTANT_BITS = True
# step 7, ring, second round: player_car_drive's next segment, a result it does not take, handed back through its
# pointer (p_next_segment) as a pointer to the ring's segment (symbols.txt's handback line)
memory.RESULT_HANDBACKS = True
# the car's segment and the next proved inside the ring through the drive's walk of it: copies, the ring's wrap of
# itself, the offset masked within the ring and player_car_drive's parameter, which every call passes so proved
memory.STATE_RING_WALKS = True
# player_car_place_view moves the car's segment and the next back by the view's shift, (view_shift >> 2) & ~1F,
# view_shift = clamp(view_shift_rival + view_shift_lift, -C0, 30) + view_shift_intro + view_shift_nod: the intro
# starts at FA60 (-5A0) with view_pitch_intro F0 (player_car_update) and race_opening takes it up by 12 while it
# takes the pitch down by 3 to 3, 50 steps, to 0; player_car_nod keeps the nod in -100..18. So the shift is -1E0 to 0,
# 0 to 15 segments back, and the ring's own bits (| 2000, & AFFF of the low half) bring it back to the ring
memory.STATE_RING_SHIFTS = {"player_car_place_view": 0x200}
# player_car_update's start on the grid, the ring's first segment moved in its page by the offset it stores as the
# car's segment_offset (the evidence's: segments 10 to 17): that segment
memory.STATE_RING_EVIDENCE_PLACES = True
# step 7, cells (second round): the output test's list of outputs as native records, each one's cell the pointer to the
# text layer's cell the loader makes (memory.BOARD_LINK_MEMBERS; the 0 that ends the list: NULL)
memory.ROM_LINK_RECORDS |= frozenset(("output_test_output",))
memory.BOARD_LINK_MEMBERS = {"output_test_output.cell": "text_layer"}
# the bookkeeping histogram's times, digit by digit: each step to the next digit's cell a number of cells
# (memory.BOARD_STEP_MEMBERS: the table holds them in bytes, 2 or 4)
memory.ROM_LINK_RECORDS |= frozenset(("time_digit_step",))
memory.BOARD_STEP_MEMBERS = {"time_digit_step.cell_step": "text_layer"}
# step 7, views (round 2): a register that holds a number and then the place of the state's it picks (the points
# buffer's half, then its first point), or a field of the screen and then the values after it (the stretches' count,
# then their ends), a variable for each
memory.STATE_NUMBER_PLACES = True
# step 7, views (round 2): a fill of the race record's part through screen's race, the link the C keeps
memory.STATE_LINKED_COPIES = True
# step 7, blocks (second round): the moves of bytes along an array of bytes of the state's through the pointer the C
# keeps, and their ends as pointers of that kind
memory.STRING_END_POINTERS = True
# step 7, blocks (second round): the copies of halfwords into an array of the board's areas through a pointer the C
# keeps as the loop of their values
memory.KEPT_POINTER_COPIES = True
# step 7, context (second round): a remainder of a division by a constant is below the divisor (the test mode's digits
# a halfword, and the colours handed back with them)
memory.DIVISION_REMAINDERS = True
# step 7, context (second round): what a function puts in R12 or R14 and reads itself, a local of its own (the
# global gets the same value where it writes it)
memory.SCRATCH_OWN_WEBS = True
# step 7, ring, third round: scenery's segments by their number in the screen's list of projected segments (at
# screen + 3000 in both screens: the address & FFF is the record's offset in the list)
memory.STATE_RECORD_NUMBERS = True
# step 7, ring, third round: two race records compared as pointers (the screen's record and the one ahead or behind)
memory.STATE_POINTER_COMPARES = True
# step 7, cells (third round): a place of a device with its low byte replaced, in one page of one device, as the
# device's place at the new byte (the input test's ports: DEVICE_PLACE(IO_CHIP_1, item[0]))
memory.DEVICE_PAGE_PLACES = True
# step 7, cells (third round): the text layer's font in the video RAM (318000-31AFFF, 384 characters of 32 bytes), an
# array of the video RAM's 16-bit words as the text layer's cells are (load_text_font, the test mode's solid tiles)
memory.BOARD_BLOCKS += ((0x318000, "text_layer_font", "text_layer_font_words", 0x1800),)
# step 7, cells (third round): the text layer's texts as native records the loader makes, laid out one after another
# as the ROM has them (a cell, an attribute, the characters and their 0), so that the place past a text's 0 is the next
# text's record (print_text_layer's handback); FFFF in a cell closes a list of them, NULL
memory.ROM_LINK_RECORDS |= frozenset(("text_layer_record",))
memory.CLOSED_RECORDS = frozenset(("text_layer_record",))
memory.BOARD_LINK_MEMBERS["text_layer_record.cell"] = "text_layer"
memory.BOARD_LINK_CLOSINGS = {"text_layer_record.cell": 0xFFFF}
# step 7, views (round 3): init_mixer's copies of mixer_register_defaults over a screen's two mixer_register_sets, a
# memcpy of the structure (memory.TYPED_RECORD_COPIES)
memory.TYPED_RECORD_COPIES = True
# step 7, blocks (third round): the clears of the link's variables as the assignments of each, the host's and the
# state's by name
memory.HOST_CLEARS = True
# step 7, blocks (third round): the values of an array of the state's at a constant address by the array's name
memory.STATE_ARRAY_SLICES = True
# step 7, blocks (third round): the clears over members of the state's structures as the assignments of each
memory.MEMBER_CLEARS = True
# step 7, context (third round): the copies of the screen's mixer registers into the mixer, from the array the C
# names (int_vector_40's vblank_update_mixer: copy_values_at(mixer, &screen->mixer_values.registers[0], 0x1Fu))
memory.COPIES_INTO_DEVICES = True
# step 7, ring, fourth round: road_tiles_change_update's place in the road's page table through the road link the
# object holds, by the page table's name (&host_of(current_object)->road_tiles_change.road->road_surface.page_table[...])
memory.STATE_LINKED_FIELD_INDEXES = True
# step 7, ring, fourth round: player_car_update's stage count place ("inc.b 60[24[R25]]"), which the C reaches by the
# race's field and reads nowhere: its temporary's assignment is not written
memory.STATE_UNREAD_TEMPS = True
# step 7, ring, fourth round, group 1: links into the state kept as host pointers: the race record's wheel effect each
# of the race car's sprays shows, in the family's fields and in the spray's view of them (memory.STATE_VIEW_LINKS)
memory.RAM_FIELDS |= frozenset(("race_car_spray.effect",))
memory.STATE_VIEW_LINKS = True
# (and the address of the race record's wheel effect, in the record's state, by its path: &record->state.wheel_effect_2)
memory.STATE_NESTED_ELEMENTS = True
# step 7, cells (fourth round): the EEPROM's 64 words read and written by their number (the EEPROM's word), where the
# walks kept a pointer into the settings (memory.V70_ORDER_INDEXES)
memory.V70_ORDER_INDEXES = {"eeprom_read_settings": "word", "eeprom_write_settings": "word"}
# the video RAM by its 16-bit words below the registers (300000-31FEFF), one array of the two views of its memory: the
# bitmap layer the unused kanji text viewer draws on (kanji_text_viewer_draw_quarter: 100 bytes a row) where the
# tile pages, the text layer's font and the text layer are when the tilemaps are on (the members that share its bytes,
# a union: a place in one of them is that member's), which clear_video_ram clears whole
memory.BOARD_BLOCKS += ((0x300000, "ram_words", "video_ram_words", 0xFF80),)
# step 7, views (round 4): step_screen_fade's register at screen + 19F (a byte of colour_offset_select), moved on
# to the colour offsets after it: the offsets' place (memory.FOLDED_STEP_PLACES)
memory.FOLDED_STEP_PLACES = frozenset(("step_screen_fade",))
# step 7, views (round 4): the name entry's letters and time through name_entry_lcd's link, in the name_entry
# family's view (memory.LINKED_FAMILY_PLACES, memory.TYPED_SLICE_MOVES)
memory.LINKED_FAMILY_PLACES = True
memory.TYPED_SLICE_MOVES = True
# step 7, views (round 4): the vertical blank's copy of colour_offset_select and the colour offsets into the mixer,
# member by member (memory.MEMBER_DEVICE_COPIES)
memory.MEMBER_DEVICE_COPIES = True
# step 7, group 1 (views): the palette fade's upload record's colours, its own colours at 34, kept as a pointer as
# colour_place is (the record's bytes hold the address, as the projection puts it, for queue_palette_list)
memory.RAM_FIELDS |= frozenset(("object.palette_fade.upload_colours",))
# step 7, group 1 (views): the parent a background's object takes (race_background_start_objects: the objects of
# stage_background_object_lists, whose handlers come from the data), stored through host_set_parent
memory.STATE_OBJECT_SETTERS = frozenset(("parent",))
# step 7, blocks (fourth round): the loops that clear memory block after block as one clear of what they cover: the
# boot's walks over the ISDN races and the stacks, the screen's objects and its block at the boot (clear_screen_ram),
# the video RAM below its registers (clear_video_ram)
memory.LOOP_CLEARS = frozenset(("boot", "clear_screen_ram", "clear_video_ram"))
# step 7, blocks (fourth round): the race records copied whole on their own and in ISDN mode (link_receive_records), and
# filled from the link board's bytes by a reader of their first 0x70 bytes that is right whatever the host's order
# (link_copy_records_in: race_from_bytes)
memory.STATE_RECORD_COPIES = frozenset(("link_receive_records",))
memory.STATE_RECORD_BYTES = {"link_copy_records_in": ("race", 0x70)}
# step 7, context (fourth round): the registers that hold two halfwords as two variables: the song title's slide and
# its y (R3), road_row_pair_draw's two x places of a pair, swapped by "rot #16" (R6)
memory.REGISTER_HALVES = frozenset((("song_title_show", 3), ("road_row_pair_draw", 6)))
# step 7, context (fourth round): a long loaded and its low half written right after as one write of the two halves
# (player_car_check_rivals' position and gaps: segment << 16 | the fraction << 9)
memory.LOAD_HALF_MERGES = frozenset(("player_car_check_rivals",))
# the test mode's texts as native records: a line each (test_mode_text_line), its cell the pointer to the text
# layer's cell the loader makes, NULL for the 0 that ends the text, and its characters and colour changes with their 0
# right after the packed struct, the next line after them as in the data (memory.CLOSED_RECORDS)
memory.ROM_LINK_RECORDS |= frozenset(("test_mode_text_line",))
memory.CLOSED_RECORDS |= frozenset(("test_mode_text_line",))
memory.BOARD_LINK_MEMBERS["test_mode_text_line.cell"] = "text_layer"
memory.ROM_FOLLOWING["test_mode_text_line.characters"] = "test_mode_text_characters"
# step 7, cells (fifth round): each test mode text line's next line, which the loader makes, and test_mode_draw_texts'
# walk of a text as the walk of its lines: the line in its variable, its characters in one of their own, the next line
# through the member (memory.CLOSED_RECORD_NEXTS, CLOSED_RECORD_WALKS)
memory.CLOSED_RECORD_NEXTS = {"test_mode_text_line": "next"}
memory.CLOSED_RECORD_WALKS = {"test_mode_draw_texts": "test_mode_text_line"}
# step 7, context (fifth round): an interrupt neither takes R14 nor leaves it (no handler reads it where it starts): only
# the object handlers' ends hand it on
memory.SCRATCH_QUIET_INTERRUPTS = frozenset((14,))
# step 7, context (fifth round): partial_writes counts too a register's two halves the C keeps as one value (two
# variables joined, lo | (uint32_t)hi << 16, and a value's halves swapped in place, the rot #16), what
# memory.REGISTER_HALVES leaves where a split register is handed on whole and what no split took
# (noise_report.PARTIAL_WRITE_HALVES)
PARTIAL_WRITE_HALVES = True
# step 7, views (fifth round, group 1): the arrays of an object's links kept in its host part: the palette fades a
# background keeps (background_palette_fades' lists: 10 at most, count of them) and a sunset (8, and a ninth over
# fade_list once sunset_fade_wait has them: Hawaii's), and the car select's flag by car (8, no count)
memory.STATE_LINK_ARRAYS = {"object.race_background_fade_watch.fades": (0xA, "count", None),
                            "object.sunset_fade.fades": (9, "count", ("fade_list", ("sunset_fade_wait",))),
                            "object.car_select_entries.car_flags": (8, None, None)}
# step 7, group 3 (views): the texts an object keeps in its own bytes (the lap timer's, the goal's, the name entry's
# time and name), drawn with draw_text, which takes the program ROM's sprite_text_record: the same first members
memory.ROM_STRUCT_KIN = {"sprite_text_record": ("time_text", "name_text")}
# step 7, views (fifth round, item 2): previous_place, which every family has (draw_object_smoothed's sprite place of
# the frame before), in a slot of union object_host common to them all: stored through host_set_previous_place,
# any other store into its bytes (turntable_scenery's number, road_row's previous_sprites) followed by its sync
memory.STATE_OBJECT_SETTERS |= frozenset(("previous_place",))
memory.STATE_OBJECT_SLOTS = frozenset(("previous_place",))
# step 7, blocks (fifth round, group 2): the seats' records as blocks of the state: their credits, coin units and
# bookkeeping bytes (seat_credits, 20E0A0 and 20E0A8: add_service_credit, check_game_start and the coin chutes reach
# them by the record), and the inputs the VBLANK packs for each (seat_1_inputs at 20E121, seat_2_inputs at 20E126:
# queue_screen_inputs reads them by the record), taken back from world into the state
memory.STATE_BLOCKS += ((0x20E0A0, "seat_credits", "seat_credits", 2), (0x20E121, "seat_1_inputs", "seat_inputs", 1),
                        (0x20E126, "seat_2_inputs", "seat_inputs", 1))
memory.HOST_VARIABLES -= frozenset(("seat1_coin_units", "seat2_coin_units", "seat_1_wheel", "seat_1_gas",
                                    "seat_1_brake", "seat_2_wheel", "seat_2_gas", "seat_2_brake"))
# step 7, blocks (fifth round, group 1): the program's tables of the addresses of places of the state (the seats'
# credits, the analog inputs' calibration bytes, the screens' VBLANK counts and the mixer registers the ranking's
# background sets) as arrays of pointers into the state the loader makes (memory.STATE_LINK_TABLES)
memory.STATE_LINK_TABLES = frozenset(("seat_credits_addresses", "analog_calibration_addresses",
                                      "screen_vblank_counters", "ranking_mixer_addresses"))
# step 7, blocks (fifth round, group 2): check_game_start's way to taking a credit with free play, which takes it only
# without free play (memory.REPEATED_TESTS; symbols.txt: unread check_game_start R2)
memory.REPEATED_TESTS = frozenset(("check_game_start",))
# step 7, blocks (fifth round, group 5): the second task's start as the frame boot and the test mode's end copy for
# it says (task_start(second_task_start): screen 1's screen and car, then second_task), and the wait for a frame
# polling frame_ready by its place (memory.TASK_START_FRAMES, FRAME_WAIT_PLACES)
memory.TASK_START_FRAMES = {"second_task_start_frame": "second_task_start"}
memory.FRAME_WAIT_PLACES = True
# step 7, ring (fifth round): the tilemaps' line tables in the video RAM (31C000-31DFFF: four pages of a line scroll
# and a line select table each) as one array of its words, which the road and the car select write through pointers
# into it: the set-ups' whole addresses the loader's pointers (memory.BOARD_LINK_ADDRESSES), the objects' fields host
# pointers (memory.OBJECT_BOARD_FIELDS)
memory.BOARD_BLOCKS += ((0x31C000, "line_tables", "line_table_values", 0x1000),)
memory.BOARD_LINK_ADDRESSES = True
memory.BOARD_LINK_MEMBERS.update({"road_surface_layer_setup.line_scroll_table": "line_tables",
                                  "road_surface_layer_setup.line_select_table": "line_tables",
                                  "car_select_tilemap_setup.rowscroll_address": "line_tables",
                                  "car_select_tilemap_setup.rowselect_address": "line_tables"})
memory.BOARD_MOVED_POINTERS = True
memory.OBJECT_BOARD_FIELDS = True
memory.RAM_FIELDS |= frozenset(("object.road_surface.line_scroll_table", "object.road_surface.line_select_table",
                                "object.road_surface.skipped_scroll_place",
                                "object.car_select.rowscroll_address", "object.car_select.rowselect_address"))
# step 7, ring (fifth round, item 2): the video registers (31FF00-31FFFF, after the video RAM's words) as one array of
# their halfwords, by the names symbols.txt gives them (the control register, the line control register, the tile
# layers' scrolls 8 bytes a layer): init_video copies video_register_defaults into them from 31FF02, the vertical
# blank the scrolls of the screen's layer
memory.BOARD_BLOCKS += ((0x31FF00, "registers", "video_register_values", 0x80),)
memory.ARRAY_NAMES |= {"registers"}
memory.BOARD_BYTE_STORES = True
memory.BOARD_INDEXED_VALUES = True
memory.BOARD_SLICE_MOVES = True
# step 7, ring (fifth round, item 4): what the screen's car hit (player_car hit_other), the low half of the hit
# object's address in the car's own page after a hit of kind 1, the other car's player after one of kind 2: the object
# a pointer of the host part's, the player the bytes' number by a name of its own (hit_player)
memory.STATE_LOW_LINKS |= {"object.player_car.hit_other"}
memory.RAM_FIELDS |= {"object.player_car.hit_other"}
memory.ROM_MIXED["object.player_car.hit_other"] = "hit_player"
memory.STATE_LOW_MIXED = True
# step 7, context (sixth round): the output test's output byte (output_test_output.variable, the low byte of a place from
# 20E000) as the pointer to it the loader makes, ram(0x20E000 | byte): the draw and the toggle read it as the output's
# bytes, not PORT_OUTPUT_BITS(output_bits) after output_bits += 0x20E000u
memory.STATE_BYTE_MEMBERS = {"output_test_output.variable": ("port_output_bits", 0x20E000)}

# step 7, views (sixth round, item 1): the road rows' sprite places of the frame before (road_row_draw and
# road_row_pair_draw's previous_sprites) as the index of a halfword in the program's blank places or in the screen's
# ring of places seen as halfwords (sprite_place_words), the row's first place kept in previous_place's slot, which
# road_row's field 50 is (memory.ROW_PLACES)
memory.ROW_PLACES = {"previous_sprites": ("previous_base", ("road_row_draw", "road_row_pair_draw"), "screen.sprite_places",
                                          "sprite_place_words", "blank_sprite_places", "previous_place")}
# step 7, blocks (sixth round): the object area's two lists, each entry a struct object * in the lists' host part
# (memory.STATE_LOW_LINK_ARRAYS: run_objects walks them, start_object and run_objects add to them, clear_objects and
# run_objects clear them); start_object's clear of the object it takes as one memset (LOOP_CLEARS' loop of repeats);
# init_screen's screen index as which of the two screens it is (memory.STATE_WHICH_BLOCKS)
memory.STATE_LOW_LINK_ARRAYS = frozenset(("object_list.objects",))
memory.LOOP_CLEARS |= {"start_object"}
memory.STATE_WHICH_BLOCKS = frozenset(("screen",))
# step 7, ring (sixth round, item 2): the road's line scroll place moved back over the lines a stretch skipped, by
# line_count, twice the lines (bytes): the pointer moved back by the lines
memory.BOARD_SCALED_MOVES = frozenset(("road_surface_lines", "road_surface_halfway_lines"))
# step 7, ring (sixth round, item 1): race_car_draw's riders and sprays, places of current_object (R20, an object of
# 0x100 bytes at a multiple of 0x100), swapped and copied by their low halves: whole pointers
memory.PAGE_LOCAL_POINTERS = {"race_car_draw": (20, 0x100)}
# step 7, cells (sixth round, item 1): the input test's cells and switches as three tables (symbols.txt), which
# test_mode_input_test_draw walks with one register: the switches native records, their cells and the tables' cells
# pointers to the text layer's cells the loader makes, and the walk a variable for each table
# (memory.TABLE_WALK_SPLITS)
memory.ROM_LINK_RECORDS |= frozenset(("input_test_switch",))
memory.BOARD_LINK_MEMBERS.update({"input_test_switch.cell_a": "text_layer", "input_test_switch.cell_b": "text_layer"})
memory.BOARD_LINK_TABLES.update({name: "text_layer" for name in ("input_test_number_cells",
                                                                  "input_test_service_test_cells")})
memory.TABLE_WALK_SPLITS = {"test_mode_input_test_draw": ("input_test_number_cells", "input_test_switches",
                                                          "input_test_service_test_cells")}
# step 7, cells (sixth round, item 5): the record the unused print_text_layer_halfwords takes, a native record as
# text_layer_record is (its cell a pointer to the text layer's cell); no text of the program's is one
memory.ROM_LINK_RECORDS |= frozenset(("text_layer_halfword_record",))
memory.BOARD_LINK_MEMBERS["text_layer_halfword_record.cell"] = "text_layer"
# step 7, cells (sixth round, item 4): a read of R20 where every value that reaches it is the settings' place
# (current.settings = &game->eeprom) through the settings' view (the game assignments' time difficulties)
memory.CONTEXT_VIEW_READS = True
memory.CLOSED_RECORDS |= frozenset(("text_layer_halfword_record",))
# step 9: a value of an array of the state's by the number the code works out (the analog inputs by the converter's bank)
memory.STATE_ARRAY_COUNTS = True
memory.STATE_ELEMENT_PARAMS |= {"analog_values"}
# step 9: the road's line select places as pointers into the line tables, the kept one too (road_surface_lines and the
# three it fills with; R12 hands them on as the number the next handler's takes)
memory.RAM_FIELDS |= {"object.road_surface.skipped_select_place"}
# step 9: the race records of every player (game->race_copies, 20FC00, 8 of 80 bytes), walked by player_count rounds:
# player_count is 2 alone (network_check_stand_alone) and twice machine_count on the link (network_check_join), which
# the board gives as 1 to 4 (four cabinets of two seats: the array's 8)
memory.STATE_RECORD_WALKS = {"link_take_master_settings": ("race", 0x20FC00, 8), "race_entries_update": ("race", 0x20FC00, 8)}
# step 9: the ten courses' records as an array of them, by the course's number times 6 (record_course, built_stage - 15
# and ranking_record's course: the ten goals, 0 to 9)
memory.STATE_BLOCKS += ((0x20E300, "course_records", "kept_course_record", 10),)
memory.STATE_COUNTED_RECORDS = frozenset(("course_records",))
# step 9: the record whose model load_course_records cuts to its low bits, kept for the read and the write
memory.ROM_TEMPS |= {("load_course_records", "kept_course_record")}
# step 9: the settings pages' EXIT compares each setting of the page with its copy in the backup, by its place in the
# settings' page (test_mode_setting_places), in R20
memory.STATE_PAGE_WALKS = {"test_mode_game_assignments_exit": (20, 0x20E600, None),
                           "test_mode_coin_assignments_exit": (20, 0x20E600, "test_mode_coin_assignments_run"),
                           "test_mode_network_assignments_exit": (20, 0x20E600, "test_mode_network_assignments_run")}
# step 9: the times' texts the lap timer and the checkpoint board hand to time_to_text
memory.STATE_PASSED_ELEMENTS = True
# step 9: R12 a register like the rest (signatures.CONTEXT), so what it holds keeps its kind: a record of the traffic's
# lines that only goes on to the object (traffic_car_start_convoy), and the car race_cars_start hands its riders' gestures
memory.ROM_PASSED_RECORDS = True
memory.PAGE_KEPT_WRITES = frozenset((("race_cars_start", 12),))
# step 9: the race car's riders and sprays, handed to what draws them, and race_car_draw's swaps of two of them
memory.STATE_PASSED_RECORDS = frozenset(("race_car_rider", "race_car_spray"))
memory.ROM_TEMPS |= {("race_car_draw", "race_car_rider"), ("race_car_draw", "race_car_spray")}
# step 9: the network check keeps the link board's address in R12 from network_check and network_check_again on, and its
# parts read it: wait_for_frame calls unpack_queued_step, which sets R12, only while the screen unpacks tiles (screen
# unpack_state), none of which is under way at the check
memory.HELD_NUMBERS = {12: (0x800000, ("network_check", "network_check_again", "network_check_isdn", "network_check_join",
                                       "network_check_greeting", "network_check_five_ics", "network_check_four_ics"))}

# step 9, z9: the sound program's C with nothing of the Z80 left. Its routines of each screen, which the original has
# twice (screen 1's and screen 2's, the same code with each screen's variables and a few constants), as one function
# that takes the screen's number, and each screen's variables of the MIDI as its record (z80/screens.py)
SOUND_SCREEN_TWINS = ("_screen_1", "_screen_2")
SOUND_SCREEN_MEMBERS = (("screen_1_", "screen_2_"), "midi_screen", "midi_screens")
# (CC 20's sample set: each screen's in three bits of sets_by_screen, screen 1's 0-2 and screen 2's 3-5)
SOUND_SCREEN_LINES = {"play_midi_message": [
    ("new_sets = (sound->sets_by_screen & 0x38u) | sound_set[80];",
     "new_sets = (sound->sets_by_screen & 7u) | ((((uint32_t)sound_set[80] << 1) << 1) << 1);",
     "new_sets = (sound->sets_by_screen & (0x38u >> 3u * screen)) | sound_set[80] << 3u * screen;")]}
SOUND_SCREEN_COMMENTS = {
    "cut_open_hi_hat":
        "A closed or pedal hi-hat (notes 2A and 2C on channel 15) stops the screen's open hi-hat: each sampled "
        "voice of the screen (flags bit 6, bit 3 the screen) on channel 15 playing note code CA gets the stop "
        "flag (bit 0); then take_voice for the new note.",
    "handle_midi_message":
        "Takes one message off the screen's MIDI queue each main loop pass, while the screen's midi_count is not "
        "0: its first byte (read_midi_byte) is a new midi_status, or a data byte under the last one; every part "
        "of the screen (the 13 from midi_parts[13 x screen]) that plays (flags bit 7) on the message's channel "
        "gets it (play_midi_message), each reading from the same place (midi_read is put back after each); then "
        "skip_midi_data moves past the message.",
    "play_midi_message":
        "Plays one MIDI message of the screen's queue for part, by midi_status: 90 note on (velocity 0: note "
        "off): note_number (+ transpose) and its note_code, note_level from the velocity; a drum kit (program F0 "
        "on, drum_kits) gives drum_pitch, the drum_timeout and the sample (FF: no sound), and on channel 15 notes"
        " 2A and 2C (closed and pedal hi-hat) stop the screen's open hi-hat (note code CA); a synthesizer "
        "instrument (instruments' flags bit 1) takes a free synthesizer voice for start_synth_note, on the "
        "screen's sides (voice_modulation 40 << screen); else the instrument's key split for note_number gives "
        "sample_or_patch, split_tune and split_octave; the sampled voice is the next free one from next_voice, or"
        " the oldest (allocation_order 0) taken over; its record (flags 40 + 8 x screen, + 10 for a drum note), "
        "then the pitch, the sample, the level (x the part's effective_volume), on the screen's side "
        "(sampled_note_on's screen). 80 note off: drum notes ignore it; the sounding voice of the note on the "
        "channel gets the stop flag (a synthesizer one is freed and stopped), or is held (flags bit 1) while the "
        "sustain pedal is down. E0 pitch bend: through bend_range_tables[bend_range] into pitch_bend and the "
        "screen's pitch_bends, the channel's sounding voices retuned. B0 control change: 1 modulation "
        "(set_voice_modulation), 7 the part's volume, 10 the screen's music_volume for the 8 music parts, 40 "
        "sustain pedal, 7B all notes off, 50 stops all of the screen's sampled voices (7E: all but drum notes on "
        "channels other than 15) and clears its channels' controls and half of their pitch bends, 20 a sound set "
        "(part_templates: the 8 music parts and the screen's set of the samples), 51 stops one note; a new volume"
        " reaches the sounding voices at once. C0 program change. A0 and D0 skipped. Each voice keeps its screen "
        "in flags bit 3: the walks over the voices take the screen's alone.",
    "read_midi_byte":
        "Moves the screen's midi_read on by one and hands back the byte of the screen's MIDI queue "
        "(midi_queues[screen]) there.",
    "release_note":
        "Releases a note of the screen (note off, or a note on at velocity 0: play_midi_message goes on to it): "
        "drum notes (program F0 on) ignore it; the voice playing the note on its channel (a synthesizer voice for"
        " a synthesizer instrument, else a sampled one; the screen's, sounding, not held) is held (flags bit 1) "
        "while the channel's sustain pedal is down, else the sampled voice gets the stop flag (bit 0) and the "
        "synthesizer voice is freed and stopped.",
    "retune_voice":
        "Retunes a sounding voice after a pitch bend: a synthesizer voice through retune_synth_voice; a sampled "
        "voice gets its note's pitch again from sample_pitch_tables[semitone] at pitch_bend + its tune, its "
        "octave + octave_shift. The same code for both screens.",
    "set_voice_modulation":
        "CC 1 of the screen for a sounding voice of the channel: a sampled voice gets the vibrato "
        "voice_modulation | the part's lfo_frequency. For a synthesizer voice the program means the screen's side"
        " (40 << screen) | the depth, but takes the channel from voices_left, the caller's count of voices left, "
        "instead of the voice's layer_voice, and leaves that value where the count was, so the caller's walk goes"
        " on past the 30 voices.",
    "skip_midi_data":
        "Moves the screen's midi_read to the last byte of the message that starts with first_byte: past a status "
        "byte, then past one data byte for C0 and D0 (program change, channel pressure) and two for the others. "
        "play_midi_message does the same for A0 and D0, which play nothing (handle_midi_message puts the place "
        "back and skips the message itself).",
    "take_voice":
        "A sampled voice for a note of the screen (play_midi_message and cut_open_hi_hat go on to it): the next "
        "free one from next_voice (reset_next_voice past the last), or else the oldest (allocation_order 0) taken"
        " over, the others' orders one down (none: no note); its record (flags 40 + 8 x screen, + 10 and the "
        "drum_timeout for a drum note), then the pitch (an instrument's through sample_pitch_tables, with its "
        "channel's pitch bend, split_tune and split_octave; a drum's drum_pitch), the sample, the level (x the "
        "part's effective_volume), on the screen's side (sampled_note_on's screen).",
    "update_engine":
        "The screen's engine (engine_start and the events after it), each main loop pass while the screen's "
        "engine_requests is set: revs 0 stop it (when the screen's engine_state bit 7 says it is on) and clear "
        "the requests; else it is started first (start_engine), then the requests are done and cleared: bit 6 "
        "nothing for screen 0, and for screen 1 the attenuation, its engine_loudness x 2, bit 7 the sample "
        "(set_engine_sample with the screen's engine_sample), bit 5 the pitch and level for the screen's "
        "engine_revs (set_engine_pitch with the screen's engine_loudness).",
    "update_tyre_noise":
        "The screen's tyre noise (tyre_noise_start, tyre_noise_stop), each main loop pass: a request (the "
        "screen's tyre_noise, 1-8) is taken and cleared: the screen's tyre_noise_time = the noise's duration and,"
        " unless its sample plays already (the screen's tyre_noise_sample), start_tyre_noise; without one, unless"
        " the noise is off (the screen's tyre_noise_off), the time counts down by one a pass and at 0 the noise "
        "stops.",
}
# ... and the runs of shifts and rotations through the carry that are the shifts of a 16-bit value (the pitch bend's 14
# bits, the delta time's) or bits taken apart (the modulation wheel's depth), written as those shifts (z80/carries.py)
SOUND_CARRY_RUNS = {"play_midi_message": 2, "step_player": 1}
# ... and multiply_bytes, the Z80's multiplication by shifts and adds, as the product of two bytes it works out
# (z80/products.py)
SOUND_PRODUCTS = {"multiply_bytes": "Hands back value times factor, two bytes; the callers keep the product's high byte: "
                                    "a level or a volume scaled by another."}
# ... and the copies the Z80 keeps of a register across code that needs it (PUSH and POP), read as the locals they keep
# (z80/copies.py)
SOUND_KEPT_COPIES = {
    "drum_timeout_tick": ("saved_flags",),
    "handle_midi_message": ("saved_parts_left", "saved_channel_and_index", "saved_message_byte"),
    "init_parts": ("pushed_sound_set",),
    "init_voice_channels": ("saved_voices_left",),
    "play_midi_message": ("saved_channel", "kept_channel", "pushed_voice_field", "pushed_music_voice",
                          "saved_parts_left", "velocity_then_timeout_2", "velocity_copy"),
    "playlist_command": ("pushed_player",),
    "set_engine_pitch": ("random_amount", "event_pitch"),
    "set_voice_modulation": ("event_voice", "event_voice_2"),
    "start_song": ("swapped_player", "player_2"),
    "start_sound": ("swapped_player",),
    "start_tyre_noise": ("event_sample",),
    "step_player": ("pushed_player",),
    "stop_flagged_voices": ("pushed_voice",),
    "take_voice": ("pushed_voice",),
}
# ... and read_midi_byte, which hands the queue's byte back in L and in A, as a function that returns it
# (z80/handbacks.py)
SOUND_BYTE_HANDBACKS = {"read_midi_byte": ("p_midi_byte_copy", "p_midi_byte")}
# ... and the pointers that hand back what the caller gave (set_voice_modulation's voice and count, in this C, whose
# walk of the voices ends at the last one: SOUND_OWN_LINES; select_channel_player's header) or the one value that
# changes (select_channel_player's player, which it returns)
SOUND_POINTER_HANDBACKS = {"select_channel_player": (("p_effect_header", "p_player"), (
    "Hands back the player of the effect's channel: the first channel player moved on as many as the low nibble of the "
    "header's first event (its status byte, channel A-E) less 0A.")),
                           "set_voice_modulation": (("p_voices_left", "p_voice"), (
    "CC 1 of the screen for a sounding voice of the channel: a sampled voice gets the vibrato voice_modulation | the "
    "part's lfo_frequency, a synthesizer voice the screen's side (40 << screen) | the depth on channel count_left, the "
    "caller's count of voices left, instead of the voice's layer_voice. (The original also leaves that value where the "
    "count was, so its walk goes on past the 30 voices; this C's walk ends at the last one.)"))}
# ... and the sums on a pitch's high byte (its octave), the bytes taken through a high byte and back, and init_parts'
# count in B of BC and set_engine_pitch's random amount with its sign, as what they are on the 16-bit value or the
# byte (z80/high_bytes.py)
SOUND_HIGH_BYTES = {"apply_synth_channel_volume": 1, "apply_synth_music_volume": 1, "init_parts": 1,
                    "play_midi_message": 3, "retune_synth_voice": 1, "retune_voice": 2, "set_engine_pitch": 1,
                    "start_synth_note": 1, "take_voice": 1}
# ... and the pairs that hold two bytes: handle_midi_message's channel and its place in the queue, set_engine_pitch's revs
# and loudness (z80/high_bytes.py)
SOUND_PAIR_SPLITS = {
    "handle_midi_message": ("channel_and_index", "channel", "midi_read", None),
    "set_engine_pitch": ("revs_and_loudness", "revs", "loudness",
                         "The engine's sound for revs: the pitch engine_pitches[revs], with a random amount (sound_random) "
                         "added where its octave is negative (revs below A2); the level engine_levels[revs] - loudness."),
}
# ... and the leftovers of the Z80's code: casts of a value to its own type, locals only ever given numbers, empty
# then-branches, an if whose only statement is an if (z80/leftovers.py)
SOUND_LEFTOVERS = frozenset({"same_type_casts", "unread_locals", "empty_branches", "nested_ifs"})
# ... the drum kits' notes as records (drum_note in sound_symbols.txt), so the kits' moves are of that kind
SOUND_LINK_MOVES = {(function, "drum_note" if kind == "drum_kit_bytes" else kind): way
                    for (function, kind), way in SOUND_LINK_MOVES.items()}
# ... the instruments' key splits as the records that follow an instrument (instrument->splits[n], z80/emit.py's
# record_arrays), and the walk over them as a pointer of its own to them (z80/record_walks.py)
SOUND_RECORD_ARRAYS = True
SOUND_RECORD_WALKS = {"play_midi_message_screen_1": ("instrument", "split"),
                      "play_midi_message_screen_2": ("instrument", "split")}
# ... and stop_flagged_voices' count of the voices kept across the loop that renumbers them (its B now orders_left in
# sound_symbols.txt) and the flags it keeps, read as the locals they keep (z80/copies.py)
SOUND_KEPT_COPIES["stop_flagged_voices"] += ("saved_voices_left", "voice_flags")
# step 9, v9: the video with no board (build/p2r9/par/notes_v9.md)
# (1) the sprite list's entries as the layer's records, struct sprite_entry (symbols.txt): the sprite RAM a block of
# them, the C keeping pointers to them and walking the list by entries (sprite_entry->x)
memory.BOARD_BLOCKS = tuple((0x400000, "entries", "sprite_entry", 0x2000) if block[1] == "words" else block
                            for block in memory.BOARD_BLOCKS)
memory.ARRAY_INDEXES = {name: rule for name, rule in memory.ARRAY_INDEXES.items() if name != "words"}
memory.BOARD_RECORD_ARRAYS = frozenset(("entries",))
memory.ARRAY_INDEXES["entries"] = sprite_entry_name
memory.BOARD_RECORD_DISTANCES = {"sprite_entry": {0x300: "SPRITE_HALFWAY"}}    # (game/support.h)
# (5) the boundary: the game's areas video and sprites are the video layer's memories (video/layer.h), no more the
# board's; the PC's back-end (runtime/src/video_layer.c) copies them into the board's where its devices read them
memory.BOARD_AREAS = dict(memory.BOARD_AREAS, VIDEO=("video", "video_ram", "video_layer.video_ram"),
                          SPRITE_RAM=("sprites", "sprite_ram", "video_layer.sprite_ram"))
# (2) the devices as the layer's calls (step 9, v9b): the game hands the video layer its colours, its mixers' settings
# and the sprite chip's mode (video/layer.h), and the PC's back-end (runtime/src/video_devices.c) writes the board's
# register at the call, as the original did
_palette_calls = {"write16": "video_background", "write16_at": "video_colour", "write32_at": "video_colours",
                  "set_halfwords_at": "video_colour_fill", "copy_table_at": "video_colour_copy"}
_mixer_calls = {"write32": "video_mixer_pair", "write16_at": "video_mixer", "copy_values_at": "video_mixer_copy",
                "copy_table_backward_at": "video_mixer_table_down"}
memory.DEVICE_CALLS = {"PALETTE_1": _palette_calls, "PALETTE_2": _palette_calls, "MIXER_1": _mixer_calls,
                       "MIXER_2": _mixer_calls,
                       "SPRITE_CONTROLLER": {"write16": "video_sprite_chip", "write16_at": "video_sprite_chip_at"}}
memory.DEVICE_CALL_FIELDS = {"screen.palette_ram": ("PALETTE_1", "PALETTE_2"), "screen.mixer": ("MIXER_1", "MIXER_2"),
                             "object.route_map.sea_colour_address": ("PALETTE_1", "PALETTE_2")}
# (4) the sprite list's links as the layer's calls (step 9, v9b): a group's jump on to the group before it in its depth
# layer, the halfway copy's jump, and the link the depth layer keeps (video/layer.h); the PC's back-end writes the
# sprite chip's words (a jump is 0x8000 and the entry's number)
memory.RECORD_LINKS = {"sprite_entry": {"field": "depth_list.head", "jump": "video_sprite_jump",
                                        "copy_jump": "video_sprite_copy_jump", "link": "video_sprite_link"}}
# (3) the video's registers as the layer's calls (step 9, v9c): the scrolls, the control and the page selects the game
# keeps itself (game->video_registers, its own copy) handed to the layer by the register's number (video/layer.h); the
# PC's back-end writes them into the layer's memory, which the board's video chip reads (5)
memory.BLOCK_CALLS = {"video_register_values": {"write16": "video_register", "or16": "video_register_or",
                                                "and16": "video_register_and", "write32": "video_register_pair",
                                                "write8_high": "video_register_high_byte",
                                                "copy": "video_registers_send"}}
memory.BOARD_BYTE_STORES = False    # (its only byte, the line control's high byte, is video_register_high_byte's now)
# (6) the sprite lists' switches as native records (step 9, v9c): the list just finished, the next list and its limit
# the pointers to their first entries the loader puts there, not the sprite RAM's addresses (finish_sprite_list)
memory.ROM_LINK_RECORDS |= frozenset(("sprite_list_switch",))
memory.BOARD_RECORD_ADDRESSES = True
# and the loader's descriptors name those arrays by number, as all its links into the board's arrays (table.c): their
# addresses are projection.c's, the board's side (game_board_arrays)
memory.BOARD_ARRAY_NUMBERS = True
memory.BOARD_LINK_MEMBERS = dict(memory.BOARD_LINK_MEMBERS, **{"sprite_list_switch.list": "entries",
                                                              "sprite_list_switch.next_list": "entries",
                                                              "sprite_list_switch.next_limit": "entries"})
# (7) the sprites the game draws as the layer's calls (step 9, v9d): a sprite written whole in one block is one call,
# video_sprite(entry, flags, height, width, y, x, image, palette, screen's bit), with the height and the width on the
# screen without the image's place bits, the image as the program's record of it (sprite_size_step) and the screen's
# bit apart; the PC's back-end packs the chip's 8 words (runtime/src/video_devices.c)
memory.DRAW_CALLS = {"sprite_entry": {"call": "video_sprite",
                                      "functions": ("put_object_sprites", "draw_object_one_piece",
                                                    "draw_object_smoothed", "race_car_put_sprite",
                                                    "race_car_put_flat_sprite"),
                                      "image": {"field": "image", "member": "sprite_size_step.rom_offset"},
                                      "taken": {"source_size": "source_size", "height": "height_bits",
                                                "width": "width_bits"},
                                      "or_ed": {"width": "screen.sprite_screen_bit"}}}
# (8) the sprite lists' ends as the layer's call (step 9, v9d): the end of a list, the chip's word 0xFFFF in an entry's
# first field (init_sprite_lists' eight buffers), is video_sprite_end(entry); the PC's back-end writes the word
memory.RECORD_LINKS = {kind: dict(entry, end=("video_sprite_end", 0xFFFF))
                       for kind, entry in memory.RECORD_LINKS.items()}
# step 9, v9e: the video with no board, the fifth part (build/p2r9/par/notes_v9.md, "## v9e")
# (9) the road rows' sprites as the layer's calls: each entry is written before a branch (its first two fields as one
# 32-bit pair), in both arms (height, width, y, x) and after the join (image and palette as one pair), so it is one
# call in each arm; the size step they draw is loaded where it changes, and the first pass always loads it: the
# object's size_step starts at 0xFF and road_row_size_step_lists' four lists of 0x80 sizes (size_index is 0 to 0x7F)
# hold 0 to 4 (draw_branches.py checks the lists)
memory.DRAW_CALLS["sprite_entry"]["functions"] += "road_row_draw", "road_row_pair_draw"
memory.DRAW_CALLS["sprite_entry"]["branches"] = "road_row_draw", "road_row_pair_draw"
memory.DRAW_CALLS["sprite_entry"]["first_pass"] = {"road_row_draw": ("object.size_step", 0xFF, (0x1598CC, 4, 0x80)),
                                                   "road_row_pair_draw": ("object.size_step", 0xFF, (0x1598CC, 4, 0x80))}
# step 9, v9f: the video with no board, the sixth part (build/p2r9/par/notes_v9.md, "## v9f")
# (10) the text's sprites as the layer's call: draw_text_sprites writes each character's entry and its halfway copy
# whole, the font's two command words (R1, text_sprite_words_0_1), its size with the screen's bit or-ed into the high
# half (R2, text_sprite_size) and its place (R4's low half, text_sprite_font) as draw_text and draw_text_at load them,
# the place (R3: y, x), the image (the font's place + 8 * the character, R0) and the palette (R5), into the entries at
# R10 and R11; each entry is video_text_sprite(entry, y, x, character, palette, screen's bit), and the PC's back-end
# packs the chip's 8 words from the font's tables (runtime/src/video_devices.c); text_sprites.py checks the callers
memory.TEXT_SPRITE_CALLS = {"draw_text_sprites": {"call": "video_text_sprite", "words": (1, 0x122B5C),
                                                  "size": (2, 0x122B60), "font": (4, 0x122B64), "place": 3,
                                                  "palette": 5, "character": 0, "entries": (10, 11)}}
# (11) the sprite lists' jumps of the program's as the layer's call: finish_sprite_list copies three jump words of its
# sprite_list_switch record (8003, 8004: on to sprite entry 3, screen 2's list, or 4, the end; 8400 ...: the lists
# entries 2 and 3 jump to) into entries' first fields; the loader puts the pointers to those entries in the record
# (ROM_MEMBER_BOARD_JUMP), and each copy is video_sprite_jump_to(entry, to), whose PC back-end writes the chip's word
memory.BOARD_JUMP_MEMBERS = {"sprite_list_switch.end_entry": ("entries", "video_sprite_jump_to"),
                             "sprite_list_switch.entry_2_target": ("entries", "video_sprite_jump_to"),
                             "sprite_list_switch.entry_3_target": ("entries", "video_sprite_jump_to")}
# step 9, r9: the program's tables no C reads (the jump tables a switch replaced, the tables of code no one runs, the
# tables the decompile reads itself, the chips' sums the runtime's tests do without) stay named in symbols.txt, and
# neither ram.h declares them nor table.c loads them; the runtime's and the ports' C count as readers
memory.READ_TABLES_ONLY = ("runtime", "ports")

# step 9, r9: the coin chutes' entries are native records, and their two variants native records inside them: their
# links into the state the host's pointers (insert_coin); the coin meter's pulses owed, which the variant leads to
# through inc.b [4[R19]], the pointer insert_coin's temporary holds.
memory.ROM_LINK_RECORDS |= frozenset(("coin_chute", "coin_chute_variant"))
memory.NESTED_LINK_RECORDS = frozenset(("coin_chute_variant",))
memory.STATE_LINK_TEMPS = frozenset((("insert_coin", "coin_chute_variant.pulses_owed"),))

# step 9, r9: the object area's first and last places of this frame's list (list_first, list_end), which nothing reads,
# as pointers into the lists' host parts (memory.STATE_LOW_LINK_CURSORS): the projection writes the entries' addresses;
# list_end lies in list_first's list (run_objects sets it to list_first + count), which tells one past list 0's last
# from list 1's first: the host parts touch, the V70's lists do not
memory.RAM_FIELDS |= {"object_area.list_first", "object_area.list_end"}
memory.STATE_LOW_LINK_CURSORS = {"object_area.list_first": "object_list.objects", "object_area.list_end": "object_area.list_first"}

# step 9, r9: R14, a scratch context register, carries one value from one object handler to the next: what
# player_car_project_road hands back (player_car_update and player_car_move keep it), which road_surface_update hands to
# road_surface_lines where it starts, and which keeps its top half in the stripe it puts in the state
# (road_surface.skipped_stripe). The object loop runs the screen's car right before its road surface; a copy of the C
# that noted the last writer of r14 found, in all 17 scenarios, no other where road_surface_update starts
# (build/p2r9/r9/inst_r14.py). Every other handler's end leaves R14 to nothing (memory.SCRATCH_CARRIERS)
memory.SCRATCH_CARRIERS = {14: (("player_car_project_road",), ("road_surface_update",))}
# which leaves the functions R14's own webs, its proved masks and its handed back values were for global users of it
# none: those options go off
memory.SCRATCH_OWN_WEBS = False
memory.SCRATCH_HANDED = False

# step 9, r9: a car hit box's record, the race_copy record of its car (car_hit_box.racer_record, at 02), a host
# pointer: car_hit_box's records live in the screen (its eight car_hit_boxes, its player_car_hit_box), their host
# parts in the screen's (memory.HELD_RECORDS); the link 2 bytes past a multiple of 4 (memory.RAM_FIELDS_HALFWORD_OFFSETS)
memory.RAM_FIELDS |= frozenset(("car_hit_box.racer_record",))
memory.HELD_RECORDS = {"car_hit_box": "screen"}
memory.RAM_FIELDS_HALFWORD_OFFSETS = frozenset(("car_hit_box.racer_record",))
# player_car_write_hit_box takes the race_copy record it stores there as a pointer (memory.STATE_LINK_PARAM_KINDS)
memory.STATE_LINK_PARAM_KINDS = frozenset(("race",))

# step 9, r9: a coin chute variant's counter, the address of its coin count in the bookkeeping (701F06-701F0C), as the
# loader's pointer into the bookkeeping's halfwords (memory.BOARD_LINK_MEMBERS, 32-bit whole addresses:
# BOARD_LINK_ADDRESSES): insert_coin hands bookkeeping_increment16 the pointer as it has it
memory.BOARD_LINK_MEMBERS.update({"coin_chute_variant.counter": "bookkeeping"})

# step 9, r9: the turntable scenery keeps its item's saved place on its stack across turntable_draw (a pointer into the
# item places' halfwords, memory.STATE_SLOTS)
memory.STATE_SLOTS |= frozenset((("turntable_scenery_show", "item_place_words"),))

# step 9, r9: car_radio_show_title keeps start_song_title's object to store it in the radio's title (a RAM field): a
# variable only set from a call that returns an object is that pointer (memory.STATE_RESULT_LOCALS)
memory.STATE_RESULT_LOCALS = frozenset((("car_radio_show_title", "object"),))

# step 9, v9g: the video with no board, the second round (build/p2r9/par/notes_v9g.md)
# (1) the road's branch as the layer's sprites: fork_branch_sprite makes the branch's piece's words for fork_branch_draw
# and hands them back in R12-R15 (R12 source_size << 16 | the piece's attributes, R13 1 | height_bits, R14 width_bits |
# the screen's bit, R15 the palette << 16 | rom_offset: 014082-0140BE); it hands back its size step instead, through a
# parameter of its own (p_sprite_image), and the words without the size step's members, and fork_branch_draw writes
# each piece as video_sprite and its halfway copy, whose first two words it clears, as video_sprite_none; the size step
# holds the source size whole, not passed (draw_handed.py)
memory.DRAW_HANDED = {"fork_branch_sprite": {"kind": "sprite_entry", "caller": "fork_branch_draw",
                                             "image": "sprite_image", "none": "video_sprite_none",
                                             "results": {12: ("command", "source_size"), 13: ("height", None),
                                                         14: ("width", None), 15: ("image", "palette")},
                                             "held": ("source_size",)}}
# (2) the text records: draw_text takes a text record's members (x, y, attribute, characters) instead of a pointer to
# it, so the race's lap timer and the name entry pass their own time and name texts without a cast
# (split_params.py)
memory.SPLIT_RECORD_PARAMS = {"draw_text": 19}
# (3) the sprite lists' start: init_sprite_lists' copy of the chip's five start commands (sprite_ram_start_entries)
# into the list's first records is the layer's video_sprite_lists_start, which the PC's back-end does (table_calls.py);
# (3b) and load_sprite_ram_tables' three copies of the chip's colour tables into sprite RAM, each the layer's call
memory.TABLE_CALLS = {"sprite_ram_start_entries": "video_sprite_lists_start",
                      "solid_colour_blocks": "video_sprite_solid_colours",
                      "indirect_colour_tables": "video_sprite_indirect_colours",
                      "last_colour_tables": "video_sprite_last_colours"}
# step 9, r9b: the link-up keeps the bookkeeping's ten course records (0x1E halfwords) in a race record's state while
# the cabinets link up (network_check_result, link_take_master_settings): the moves are race_state_from_halfwords and
# race_state_to_halfwords, projection.c's, each field from or into its halfwords whatever the host's order
# (memory.STATE_HALFWORD_COPIES), not move_halfwords by the addresses of the state and the board's backup memory
memory.STATE_HALFWORD_COPIES = {"race_state": 0x1E}
# step 9, r9b: what the memory model leaves out (noise_report's UNUSED_MODEL_ROUTINES): code nothing calls whose places
# are the original's own. reserve_object_slot (unused, symbols.txt "# unused" and its comment) makes its object's
# address from the slot byte's (its low half shifted 8 left into the page), where no object is: the C says that
# address as the original works it out, so its LINKED, address_of and set_halfwords are the original's bug, not a tie
# to the board a port must take out; refused if something calls it
UNUSED_MODEL_ROUTINES = {"reserve_object_slot": "unused: its object's address is made from the slot byte's, where no object is"}
# step 9, r9b: game_mode_play walks a race record's racer_count and then its race_order (the member right after it) as
# one run of bytes: the count read by its name and the walk started at race_order (memory.STATE_COUNT_HEADS)
memory.STATE_COUNT_HEADS = frozenset(("game_mode_play",))
# step 9, r9b: playlist_command returns the playlist it moves on (z9's L, first try; the hand-back through
# p_next_playlist was its last copy_back only by noise_report's misreading of a last return, which reads it right now).
# setdefault: a profile that names playlist_command already (z9's refusal case of its byte) keeps its own entry
SOUND_POINTER_HANDBACKS.setdefault("playlist_command", (("p_next_playlist",), None))
# step 9, r9b: playlist_command's saved_playlist, the playlist's copy across the switch (z9's place 3): case 0 moves the
# playlist on after reading the copy, the other cases give the copy back, which on their own paths is the playlist as
# it is (memory.STATE_KEPT_COPY_CASES: a switch's case bodies as paths of their own)
SOUND_KEPT_COPIES["playlist_command"] += ("saved_playlist",)
SOUND_KEPT_COPY_CASES = frozenset({("playlist_command", "saved_playlist")})
# step 9, v9h: (1) the tilemap pages as places of the layer's tile memory, not the video RAM's addresses: the
# unpacker's destination and its match's place, the requests' destination (DEVICE_PLACE(TILE_PAGES, offset): the page at
# 0x400 * page). The pages reach 0x317800 (page 5E) and a place's offset is 16 bits, so the tile memory is two devices
# of DEVICES, the second right after the first in their numbers: a place 0x400 * page past TILE_PAGES' start runs on
# into TILE_PAGES_HIGH, as the address runs on past 0x310000. The PC's back-end reads and writes the layer's memory at
# the place (video/layer.h); the bytes the unpacker writes, and the ones it copies a match from, as the layer's calls
memory.DEVICES += ((0x300000, 0x10000, "TILE_PAGES"), (0x310000, 0x8000, "TILE_PAGES_HIGH"))
memory.DEVICE_FIELDS |= frozenset(("screen.unpack_destination", "screen.unpack_copy_source", "unpack_request.destination"))
# (and the lists of packed blocks the unused unpack_list and queue_unpack_list take: native records, their
# destination the loader's place; the program has no such list)
memory.ROM_LINK_RECORDS |= frozenset(("packed_block_entry",))
memory.DEVICE_FIELDS |= frozenset(("packed_block_entry.destination",))
memory.DEVICE_CALLS = {**memory.DEVICE_CALLS, "TILE_PAGES": {"write8_at": "video_tile_byte",
                                                             "set_halfwords_at": "video_tile_halfwords_set"},
                       "TILE_PAGES_HIGH": {"write8_at": "video_tile_byte"}}
memory.DEVICE_CALL_FIELDS = {**memory.DEVICE_CALL_FIELDS,
                             **{field: ("TILE_PAGES", "TILE_PAGES_HIGH") for field in (
                                 "screen.unpack_destination", "screen.unpack_copy_source", "unpack_request.destination")}}
memory.DEVICE_READ_CALLS = {"TILE_PAGES": {"read8_at": "video_tile_byte_at"},
                            "TILE_PAGES_HIGH": {"read8_at": "video_tile_byte_at"}}
# (the match's place: its offset back moved by the destination, a variable of its own)
memory.DEVICE_OFFSET_PLACES = frozenset(("unpack", "unpack_queued_step"))
# (the tile pages are the video RAM's first 0x18000 bytes: 0x300000 is a tile page's place only where the pages are
# worked out from it, elsewhere the video RAM's start, clear_video_ram's; no code names an address of the second
# device; unpack's parameter holds the places its callers give it, the tile pages')
memory.DEVICE_SCOPES = {"TILE_PAGES": frozenset(("queue_tile_pages", "unpack_tile_pages", "clear_tile_page"))}
memory.DEVICE_PARAMETERS = {"unpack": ("TILE_PAGES", "TILE_PAGES_HIGH")}
# step 9, v9h: (5) video.c's code that only unused code reaches. clear_tile_page (only clear_tile_pages, unused, calls
# it) clears a tile page: 0x300000 | page is a place of TILE_PAGES (page a 16-bit offset, a multiple of 0x400; in
# DEVICE_SCOPES above), its fill the layer's (video_tile_halfwords_set, in DEVICE_CALLS above), so nothing of the
# board is left in it and it needs no UNUSED_MODEL_ROUTINES. unrolled_copy is the original's own unused code: nothing
# calls it (symbols.txt "# unused", its comment), and its jump into the run of moves is worked out for 128 moves where
# the run has 64, so what it copies from and to is no place the program has: its COPIED_WORDS are the original's bug,
# as reserve_object_slot's, not a tie to the board a port must take out; refused if something calls it
UNUSED_MODEL_ROUTINES = {**UNUSED_MODEL_ROUTINES,
                         "unrolled_copy": "unused: its jump into the run of moves is worked out for 128 moves, the run has 64"}
# step 9, v9h: (3) road_surface_lines keeps the line scroll table's place it starts from (scroll_place, the host's
# uint16_t * into the object's line_scroll_table) in a stack slot, scroll_bottom, and at its end reads the value right
# before it into near_scroll: the slot is that pointer (memory.SLOT_ELEMENT_POINTERS), scroll_bottom[-1], not
# LINE_TABLE_VALUES(scroll_bottom - 2)[0] over the address
memory.SLOT_ELEMENT_POINTERS = frozenset({("road_surface_lines", "scroll_bottom")})
# step 9, t9: the text layer's cells (notes_t9.md). (1) A cell the game writes is the layer's video_text(cell, character,
# colour): the character and the colour apart, the PC's back-end writing the chip's halfword (character + colour << 9);
# in these functions every cell's value has a constant colour (a constant, a character plus a coloured base, a byte
# or-ed into a colour, or a variable of those), and a variable that held the packed value holds the character
# (text_cells.py)
memory.TEXT_CELL_CALLS = {"text_layer_cells": {"call": "video_text", "shift": 9, "functions": frozenset((
    "network_check_clear_status_line", "network_check_result", "erase_text_layer_to_blank_character",
    "erase_text_layer_to_blank_cell", "kanji_text_viewer_update", "kanji_text_viewer_draw_number",
    "test_mode_volume_adjustment_draw", "test_mode_crt_test_draw_bars",
    "test_mode_coin_assignments_manual_draw", "test_mode_draw_two_digits", "test_mode_bookkeeping_draw_histogram",
    "test_mode_blink_prompt", "test_mode_clear_cursor"))}}
# (2) the cursor's blink (blink_cell[0] ^ 0x6A7Fu written back, then tested against 0) is the layer's
# video_text_flip(cell, 0x7Fu, 0x35u), which says whether the cell shows something; a cell given another colour with its
# character kept ((cell[0] & 0x1FFu) | 0x6400u) is video_text_colour(cell, 0x32u)
memory.TEXT_CELL_CALLS["text_layer_cells"].update(flip="video_text_flip", colour="video_text_colour", functions=(
    memory.TEXT_CELL_CALLS["text_layer_cells"]["functions"] | frozenset((
        "test_mode_menu_run", "test_mode_volume_adjustment_select", "test_mode_output_test_run",
        "test_mode_sound_test_run", "test_mode_game_assignments_run", "test_mode_coin_assignments_run",
        "test_mode_coin_assignments_manual_run", "test_mode_network_assignments_run", "test_mode_backup_data_clear_run",
        "test_mode_game_assignments_draw"))))
# step 9, r9c: turntable_scenery keeps, for each item of its ring, the low half of the sprite place it drew the item at
# the frame before (0 before it drew it) and the item's flags bit 5, a pair of halfwords an item: the C keeps the
# places as pointers in the object's host part, previous_places, and gives them to previous_place and takes them back
# by host_set_item_previous_place and host_of(object)->previous_place (memory.STATE_PAIR_LINKS), not as
# LINKED(address_of(screen), place) and (uint16_t)previous_place
memory.STATE_PAIR_LINKS = {"object.turntable_scenery.item_places": ("previous_places", "sprite_place", "previous_place",
                                                                   "host_set_item_previous_place", "item_previous_place")}
# step 9, r9c: a segment of the road with no projection of its own (projected 0) takes the one before's whole, its
# x and y through one 32-bit value and its depth layer and width code with the bytes after them (two AS32): the
# sixteen bytes of a projected segment, one assignment (memory.STATE_WHOLE_RECORD_COPIES)
memory.STATE_WHOLE_RECORD_COPIES = frozenset(("player_car_project_road",))
# step 9, r9c: test_mode_coin_assignments_step_value steps a coin setting given as its offset in the EEPROM's
# contents (10 coins_per_credit, 11 first_chute_multiplier): it takes a pointer to the setting, its callers the
# setting's address (memory.STATE_OFFSET_PARAMETERS), not AT8(game->eeprom, setting_offset)
memory.STATE_OFFSET_PARAMETERS = {"test_mode_coin_assignments_step_value": ("setting_offset", "eeprom", "setting")}
# step 9, v9i: (1) the road tiles (road_tiles_change_update): the four tile pages it copies from and to, source_pages
# and target_pages, are arrays of places of the layer's tile memory (DEVICE_PLACE(TILE_PAGES, 0u) + 0x400 * page), as
# the unpacker's destination is, walked through pointers of tile_page_places (memory.DEVICE_FIELD_ARRAYS), and its
# copies of a page, or of 16 halfwords of each page a frame, are the layer's moves between two places of it,
# video_tile_halfwords_move(to, from, count), each end it reads the place on by the count (memory.DEVICE_MOVES), not
# move_halfwords and move_string over the video RAM's addresses
memory.DEVICE_FIELD_ARRAYS = {"object.road_tiles_change.source_pages": "tile_page_places",
                              "object.road_tiles_change.target_pages": "tile_page_places"}
memory.DEVICE_CALL_FIELDS = {**memory.DEVICE_CALL_FIELDS,
                             **{entry: ("TILE_PAGES", "TILE_PAGES_HIGH") for entry in memory.DEVICE_FIELD_ARRAYS}}
if "TILE_PAGES" in memory.DEVICE_SCOPES:    # (with no scope the tile pages' constants are their places everywhere)
    memory.DEVICE_SCOPES = {**memory.DEVICE_SCOPES,
                            "TILE_PAGES": memory.DEVICE_SCOPES["TILE_PAGES"] | frozenset(("road_tiles_change_update",))}
memory.DEVICE_MOVES = {"road_tiles_change_update": "video_tile_halfwords_move"}
# step 9, v9i: (2) crest_clip keeps the clip command it has the sprite list take in its own fields (its clip, a
# sprite_clip_command, 7000 and the area's bottom, left and right), and its field 38 links to it: draw mode 6's
# draw_object_command copies the 8 words into the list and its halfway copy. The link is a pointer the C keeps in the
# object's host part (memory.RAM_FIELDS: host_of(object)->crest_clip.clip_entry = &object->crest_clip.clip), and each
# copy the layer's video_sprite_command(entry, clip) (memory.DRAW_RECORD_COPIES), not move_halfwords over the sprite
# RAM's address and the object's
memory.RAM_FIELDS |= frozenset(("object.crest_clip.clip_entry", "object.draw_object_command.entry"))
memory.DRAW_RECORD_COPIES = {"draw_object_command": "video_sprite_command"}
# step 9, v9i: (2) draw_object jumps by the object's draw mode, so every drawing family's handler calls draw mode
# 6's draw_object_command; only crest_clip sets mode 6 (crest_clip_start; no record of the ROM holds a draw mode of 6),
# and only its objects hold the link draw_object_command copies from (memory.FAMILY_CALLEES)
memory.FAMILY_CALLEES = {"draw_object_command": "crest_clip"}
# step 9, t9b: the text layer's cells t9 left (notes_t9b.md). (1) A text record's attribute byte (the cells' high
# byte: the colour above the character's ninth bit) is two members the loader makes of it, colour and character_high
# (ROM_MEMBER_BITS); print_text_layer and the network check's blinks write their cells with the colour apart: the C
# keeps the record's colour in a variable and the character as character_high << 8 | the text's byte, and a cell
# xor-ed in place is the layer's video_text_flip. (3) A fill of cells with a blank cell (fill_halfwords of the layer's
# array with a value of no colour) is the layer's video_text_fill(cell, count, character, colour): the test mode's
# clear and the coin assignments' lines past the description
memory.TEXT_CELL_CALLS["text_layer_cells"].update(
    attributes={"text_layer_record.attribute": ("colour", "character_high")},
    fill="video_text_fill", fill_functions=frozenset(("test_mode_clear_text", "test_mode_coin_assignments_draw")),
    functions=memory.TEXT_CELL_CALLS["text_layer_cells"]["functions"] | frozenset((
        "print_text_layer", "network_check_blink_text", "network_check_toggle_memory_text")))
# step 9, t9b: (4) the unused kanji_text_viewer_update keeps its cursor as a number of bytes into a row of the text
# layer in its object's x (0xA, 0xC, 0xE: always a whole number of cells), and its cursor's cell is that many bytes past
# the row's first: &video->text_layer[TEXT_CELL(0, 10) + current_object->x / 2u], not a pointer made from a number
# (memory.BOARD_ARRAY_FIELD_COUNTS)
memory.BOARD_ARRAY_FIELD_COUNTS = {"kanji_text_viewer_update": "object.x"}
# step 9, r9d: the work RAM's addresses the C wrote only for the V70's stacks (build/p2r9/par/notes_r9d.md, family 2):
# boot's LDPR of levels 1-3's stack pointers (210000; the program runs at level 0 and reads none of them back), and
# the second task's first frame and stack (21FF84, 21F800) boot and second_task write where the waiting task's stack
# pointers are kept, which the runtime does not read: it starts the new task from task_start; and R32, the stack
# pointer, a register the program shares that no C names (21F400 after boot, signatures.INITIAL)
memory.LEVEL_STACK_LOADS = frozenset((2, 3, 4))
memory.TASK_START_PLACES = frozenset(("waiting_task_frame", "waiting_task_stack"))
memory.CONTEXT_LEFT_OUT = frozenset((32,))
# step 9, r9d: the output test's outputs' byte, a place of the state in the page 20E000: the loader's row gives the page
# as the offset of waiting_task_frame, the state's variable there, not as its address (memory.STATE_BYTE_PAGES)
memory.STATE_BYTE_PAGES = {"output_test_output.variable": "waiting_task_frame"}
# step 9, r9d: play_midi_message's pitch bend tests its sign bit by shifting it into the carry (z9's place 1, midi.c
# 228-230): a named condition, bend_down, set where the sign is read and tested in both places (z80/carry_tests.py)
SOUND_CARRY_TESTS = {"play_midi_message": "bend_down"}
# step 9, 16-12-2026 (Sebas): the measures leave out the memory test of the board's RAM chips, arcade/ (symbols.txt's
# file line at 01C5DB: the arcade's own, not translated), and projection.c, the conversion of the state to the board's
# bytes for the comparison only, which went at phase 2's end (step 9, p9); what was left of it, world.c and board.c,
# is counted (memory.HOST_FILES) (noise_report's MEASURES_APART)
MEASURES_APART = {
    "arcade/": "the arcade's own code, kept as the original and not translated: the memory test of the board's RAM",
}
# step 9, r9e: the colour counters of the WEST BOUND / EAST BOUND panel and of the route map's sign are the low byte of a
# halfword of their objects (10), which inc.b steps alone and mov.h stores back with the high byte as it came, which
# nothing else reads: the byte members colour_count and colour_timer, loaded and stored as bytes (low_bytes.py)
memory.STATE_LOW_BYTES = {"west_east_panel_update": (20, 0x10), "route_map_direction_sign_show": (20, 0x10)}
# step 9, v9j: (1) the lists of tile pages (unpack_tile_pages, queue_tile_pages) as the loader's native records,
# struct tile_page_entry {packed, page}: the packed data's link and the page on top of it in one 32-bit value
# (symbols.txt), as radio_songs' entries; the names that said the elements kind say the record's
memory.ROM_LINK_RECORDS |= frozenset(("tile_page_entry",))
memory.ROM_PARAM_KINDS = (memory.ROM_PARAM_KINDS - {"tile_page_entries"}) | {"tile_page_entry"}
memory.ROM_KIN = {**{kind: kin for kind, kin in memory.ROM_KIN.items() if kind != "tile_page_entries"},
                  "tile_page_entry": memory.ROM_KIN["tile_page_entries"]}
memory.ROM_TEMPS = (memory.ROM_TEMPS - {("unpack_tile_pages", "tile_page_entries")}) | {("unpack_tile_pages", "tile_page_entry")}
# (unpack_tile_pages and queue_tile_pages take an entry apart by the value less its top byte and the top byte brought
# down: entry->packed, entry->page; the closing entry's sign is its page's)
memory.WORD_RECORD_READS = frozenset(("unpack_tile_pages", "queue_tile_pages"))
# (race_background.page_list and ranking_background.page_list: the lists the two objects put together in themselves,
# records of tile_page_entry in their host parts, the state keeping the original's words for the comparison;
# race_background_update puts the page number's bytes the other way round on top of each entry, byte_swap32(number):
# its numbers are page_half * 10 + 1 and on, page_half 0 or 1 (screen->index) or that xor 2, so below 40: a byte)
memory.WORD_RECORD_ARRAYS = {"object.race_background.page_list": ("tile_page_entry", "object_tile_pages",
                                                                   ("race_background_update",)),
                             "object.ranking_background.page_list": ("tile_page_entry", "object_tile_pages", ())}
# step 9, v9j: (3) draw_object's case 1, draw_object_entry (a ready 16-byte sprite entry from the address in the
# object's entry, moved by halfwords over the addresses), is never reached: nothing puts 1 into an object's draw_mode.
# The C's stores into it are constants (0, 4, 5, 6, 8, 9, A, B) and the draw_mode of the scenery's records, and those
# hold 0, 5 or 9 (census of the program's data, build/bin/assets/data/objects/scenery.txt: 18 moving, 13 crosser, 1
# helicopter, 4 start_gate, 1 sleigh and 8 parade records; v9i's, counted again by v9j): its body is the original's
# own unreached code, not a tie to the board a port must take out (noise_report's UNREACHED_CASE_ROUTINES: refused
# where anything else names it or a store into draw_mode could give it 1)
UNREACHED_CASE_ROUTINES = {"draw_object_entry": ("draw_mode", 1, ("road_crosser_record", "moving_scenery_record",
                                                                  "swooping_helicopter_record", "start_gate_record",
                                                                  "santa_sleigh_record", "goal_parade_record"),
                                                 "draw mode 1: nothing puts 1 into draw_mode, no code nor record")}
# step 9, v9j: (2) upload_palette_list puts each colour block at its place in the screen's palette by replacing the
# low halfword of the palette's place (palette_address, a place of PALETTE_1 or PALETTE_2) with the entry's place:
# the same device at that offset, PLACE_AT(palette_address, entry->place), not LINKED's link into a page of work RAM
memory.DEVICE_LINKED_PLACES = True
# step 9, t9c: the test mode's texts start with a colour code each, so test_mode_draw_texts reads none of the R0 its
# callers leave (symbols.txt's unread line), and the chain of R0 the pages pass from one drawing to the next (the
# cleared cell count, the cursor's colour, the last cell drawn) is no parameter or result of anyone's now; what
# test_mode_draw_minutes_seconds hands back is then the next line's cell alone, which it returns as the pointer it
# takes (memory.HANDBACK_RETURNS)
memory.HANDBACK_RETURNS = frozenset(("test_mode_draw_minutes_seconds",))
# ... and test_mode_draw_count's R1 high half, which it shifts out (R1 << 8, the S's cell, then << 8 again before
# the byte swap that hands the digits' colour on in the low byte): its callers write only R1's low half before
# calling it (mov.h #646A, R1), so the half an earlier test_mode_draw_number left there is handed down to nothing
memory.DROPPED_HIGH_HALVES = {"test_mode_draw_count": (1,)}
# step 9, v9k: (1) the lists of colour blocks (upload_palette_list) as the loader's native records: struct
# palette_block_list {length, length_high, entries}, its entries after it as struct palette_block_entry {colours,
# place, blocks}, the colours a link the loader makes
memory.ROM_LINK_RECORDS |= frozenset(("palette_block_list", "palette_block_entry"))
# (its entries are the records after it now, not an array read in place)
memory.ROM_FOLLOWING = {name: kind for name, kind in memory.ROM_FOLLOWING.items() if name != "palette_block_list.entries"}
# (the queue of palette uploads: a link with bit 31 is a list, the native record at the address)
memory.QUEUE_FLAG_KINDS = {"palette_upload.colour_record": "palette_block_list"}
# (upload_palette_list reads a list's length and length_high as one 32-bit value: the two members)
memory.NATIVE_HALF_READS = frozenset(("palette_block_list.length",))
# (2) palette_fade's own list of colour blocks at 28 (its length, 8, and one entry: its own colours at 34, the
# palette offset and the blocks), written by start_palette_fade and queued by palette_fade_step: the native list and
# its entry in the family's host part, the projection writing the 12 bytes; its colours' link is the record's now
memory.RAM_FIELDS = memory.RAM_FIELDS - {"object.palette_fade.upload_colours"}
memory.HOST_RECORD_LISTS = {"object.palette_fade.upload_length": ("upload", "palette_block_list")}
# step 9, r9f: (1) the values the original builds a bit or a byte at a time, whose partial writes are its arithmetic and
# not a register's leftover (noise_report's BUILT_VALUE_ROUTINES: counted apart from partial_writes; refused where
# such a function has a partial write of another kind). For each, what the kept bits are (build/p2r9/par/notes_r9f.md,
# section 1, shows it statement by statement):
BUILT_VALUE_ROUTINES = {
    "read_switches_and_analog": (("reading",), "the A/D converter's serial bits: each read's bit 7 is shifted into "
                                 "the halfword above the byte the next read puts in, eight reads, then >> 7"),
    "crc16": (("crc",), "the CRC-16's register in the top half of a 32-bit value, the message entering under it a "
              "byte at a time and shifted into it with the polynomial's xor"),
    "eeprom_read_word": (("eeprom_word",), "the EEPROM's data out, one bit (bit 7 of the port) a clock pulse, "
                         "shifted up under the bits already read; >> 9 leaves the 16 data bits (what its caller "
                         "brings in reaches only bits 17-31, which no caller reads)"),
    "random_number": (("number", "state"), "the generator's state times 41 with its halves swapped and added: the "
                      "number's high half is the state's, its low half the sum"),
}
# step 9, r9f: (3) entry_traffic_car_drive's "and.b #7F, R1" takes the spin chance from the random number's swapped
# bytes, and the byte's zero flag tests it; after that only R1's sign is read ("tst.w R1; bge"): the byte the and.b
# writes back into R1 is read by nothing, so that write goes (memory.DEAD_WRITTEN_PARTS, dead_parts.py)
memory.DEAD_WRITTEN_PARTS = frozenset(("entry_traffic_car_drive",))
# step 9, t9d: (1) the colour a caller hands a function of the text layer's cells as the chip's attribute byte (the
# cells' high byte: the colour above the character's ninth bit, 0 in every caller's constant) is the colour itself:
# test_mode_draw_number and test_mode_draw_hex_number take it in R1's low byte and make '0' of it
# ((colour << 8) | 0x30), test_mode_draw_count two in R1's two low bytes (the S's, which it writes, and the digits',
# which it hands on); the callers' constants halved (0x64: 0x32, 0x646A: 0x3235), the cells the layer's calls
# (memory.CELL_PARAMETERS); test_mode_draw_texts makes the attribute byte of a colour code in R0 (~code: its colour
# and the character's ninth bit apart); test_mode_colour_line takes it in R0 (0x60 grey: 0x30) and keeps each cell's
# character and the colour's high bits (the layer's mask call, which says whether the cell shows something) before
# it ors the colour in; test_mode_crt_test_draw_grid's cells are constants of one colour (0x36) and steps of 1
for _cells in memory.TEXT_CELL_CALLS.values():    # (the one entry, text_layer_cells: by its value, so that t9's case
    #                                                 600, which renames the kind, still finds its two lines once)
    _cells.update(functions=_cells["functions"] | frozenset((
        "test_mode_draw_number", "test_mode_draw_hex_number", "test_mode_draw_count", "test_mode_coin_assignments_draw",
        "test_mode_draw_texts", "test_mode_colour_line", "test_mode_crt_test_draw_grid")), mask="video_text_mask", colour_or="video_text_colour_or")
memory.CELL_PARAMETERS = {"test_mode_draw_number": {1: "colour"}, "test_mode_draw_hex_number": {1: "colour"},
                          "test_mode_draw_count": {1: "colours"}, "test_mode_draw_texts": {0: "attribute"},
                          "test_mode_colour_line": {0: "colour"}}
# step 9, t9e: (1) the input and output tests show each state as two cells, On or Off, moved whole from a table of
# such pairs by the state's bit (input_test_on_off_cells, output_test_on_off_cells): the pairs are the loader's native
# records (struct text_cell_pair), their cells' characters and colours apart (memory.CELL_RECORDS), and each move the
# layer's call for each cell
memory.ROM_LINK_RECORDS |= frozenset(("text_cell_pair",))
memory.CELL_RECORDS = {"text_cell_pair.cells": ("characters", "colours")}
for _cells in memory.TEXT_CELL_CALLS.values():    # (the one entry, text_layer_cells)
    _cells.update(functions=_cells["functions"] | frozenset(("test_mode_input_test_draw", "test_mode_output_test_draw")))
# step 9, t9f: (1) the text layer's loops that make a cell's character a byte at a time in a register that keeps more:
# print_text_layer's and network_check_blink_text's over the character's ninth bit (character_high << 8),
# test_mode_draw_texts' over the ninth bit its colour codes give, print_hex_digits' over the cell its callers hand it:
# the character's byte is a variable of its own, or-ed with what the register keeps where the cell is written
# (character_high | character); test_mode_draw_hex_number's 'A'-'F' step ("add.b #7" on '0' plus a digit, a remainder
# of a division by 16: at most 0x3F) is the add of the whole value; print_hex_digits' clearing of the cells before its
# digits stores 0, the number it has shifted down to 0 there (memory.CELL_CHARACTER_BYTES)
memory.CELL_CHARACTER_BYTES = {"print_text_layer": 9, "network_check_blink_text": 18, "test_mode_draw_texts": 0,
                               "print_hex_digits": 1, "test_mode_draw_hex_number": 1}
# ... and print_hex_digits' R1, the cell of character 0 its callers hand it (isdn_status_update's 0x6000), is the colour
# (0x30) the layer's video_text takes apart from the character; print_hex_byte, print_hex_halfword, print_hex_24_bits
# and print_hex_word only hand theirs on (memory.CELL_PARAMETERS' kind "cell")
for _cells in memory.TEXT_CELL_CALLS.values():
    _cells.update(functions=_cells["functions"] | frozenset(("print_hex_digits",)))
memory.CELL_PARAMETERS = {**memory.CELL_PARAMETERS, **{name: {1: "cell"} for name in (
    "print_hex_digits", "print_hex_byte", "print_hex_halfword", "print_hex_24_bits", "print_hex_word")}}
# step 9, t9f: (2) test_mode_crt_test_draw_bar takes a whole cell in R0 (test_mode_crt_test_draw_bars' 0x8001-0x8004:
# characters 1-4 in colour 0x40) and steps its copy + 0x200 a column: the character in R0 and the colour in R2, its
# loop's step the colour's (memory.CELL_PAIR_PARAMETERS)
memory.CELL_PAIR_PARAMETERS = {"test_mode_crt_test_draw_bar": (0, 2)}
for _cells in memory.TEXT_CELL_CALLS.values():
    _cells.update(functions=_cells["functions"] | frozenset(("test_mode_crt_test_draw_bar",)))
# step 9, r9g: (1) the facts about members' values (memory.FIELD_VALUES, field_values.py: each checked at every store
# and move of the program). G: the branch of the road a car takes is 0 or 1: screen stage_background_branch is the
# constant 0 or 1 (road_surface_update); race_state pass_branch is bit 15 of the passing car's road_x (the side of the
# road it passed the checkpoint on: race_progress_update), or the same member taken back from outside the state
# (FIELD_VALUE_SOURCES): on the link another cabinet's race record, which its link_send_records sends
# (link_copy_records_in), and the course record the bookkeeping keeps, which link_take_master_settings put there
# (network_check_result: race_state_from_halfwords); race_progress route_branches
# is a pass_branch (race_progress_update); car branch a route_branches (player_car_extend_course). So the stage times
# two (its low bit clear) plus a branch cannot carry out of the byte: race_background_update's background and page
# words are the plain sums (FIELD_VALUE_FOLDS)
memory.FIELD_VALUES = {"car.branch": 0x1, "screen.stage_background_branch": 0x1, "race_progress.route_branches": 0x1,
                       "race_state.pass_branch": 0x1}
memory.FIELD_VALUE_SOURCES = {"race_state.pass_branch": frozenset(("link_copy_records_in", "network_check_result"))}
memory.FIELD_VALUE_FOLDS = frozenset(("race_background_update",))
# step 9, r9g: (2) the original's narrow arithmetic that carries out of the part it writes, for values the program
# reaches, and whose kept part is read whole after: a plain write would change what it computes (noise_report's
# NARROW_CARRY_ROUTINES: counted apart from partial_writes; build/p2r9/par/notes_r9g.md, section 2, gives a value
# each line reaches)
NARROW_CARRY_ROUTINES = {
    "draw_object_between_segments": (("next_x", "x", "next_y", "y"), "the projected segment's x or y added (add.h) "
                                     "into the low half of the object's projected offset, a signed value whose high "
                                     "half the multiplies after read: the carry the original drops is reached by "
                                     "every object drawn on the other side of the screen's centre from its side of "
                                     "the road"),
}
# step 9, t9g: draw_text's packed place. draw_text_sprites takes the text's place in R3, y in the low half and x in the
# high one ("add R6, R3", R6 = 0x80000: x 8 more each character), and draw_text_at in R3 too, x low and y high (a text
# record's order: "rot #16, R3" before it hands it on). Both take x in R3 and y in R22, which neither of them nor any
# caller of theirs uses, nor any function those callers call writes (R7, the first free one, draw_object writes: as an
# input of draw_text_at's it kept the R0 checkpoint_board_draw_row hands draw_object): draw_text_at's swap is the two
# read the other way (packed_places.py). song_title_show's R3 is the place's web whole (its slide and y kept in the song
# title's record, then plus x for draw_text_at): this rule's, not REGISTER_HALVES' any more
memory.PACKED_PLACE_PARAMS = {"draw_text_sprites": (3, 22, 3), "draw_text_at": (3, 3, 22)}
memory.REGISTER_HALVES = memory.REGISTER_HALVES - {("song_title_show", 3)}
# step 9, t9h: (2) the text cells the game still reads or writes as the chip's word (build/p2r9/par/notes_t9h.md, family
# 1's census). The prompt's blink reads its first cell whole and tests it against 0, and blanks its cells until one is
# 0 (test_mode_blink_prompt; the unused erase_text_layer_to_blank_cell the same); the unused
# erase_text_layer_to_blank_character reads the cell's low byte, the character's: the layer's read calls
# video_text_shows(cell) and video_text_character(cell) (memory.CELL_WORD_READS). clear_text_layer blanks the layer's
# first 30 rows by fill_halfwords with 0, which it sets once before its loop (the C writes the constant: no definition
# reaches the fill): TEXT_CELL_CALLS' fill, video_text_fill (memory.CONSTANT_CELL_FILLS)
memory.CELL_WORD_READS = {"text_layer_cells": {"shows": "video_text_shows", "character": "video_text_character"}}
memory.TEXT_CELL_CALLS["text_layer_cells"].update(
    fill_functions=memory.TEXT_CELL_CALLS["text_layer_cells"]["fill_functions"] | frozenset(("clear_text_layer",)))
memory.CONSTANT_CELL_FILLS = frozenset(("clear_text_layer",))
# (and the unused print_text_layer_halfwords, whose characters are halfwords or-ed with the attribute byte << 8: a
# character past 255 meets the attribute's low bit, and no record of the program's is one, so no value tells the
# character and the colour apart; it hands the board's word to the layer, video_text_word (memory.TEXT_CELL_WORDS),
# left out of the census by its reason)
memory.TEXT_CELL_WORDS = {"text_layer_cells": {"call": "video_text_word", "functions": {
    "print_text_layer_halfwords": "unused: its halfword characters or-ed with the attribute byte << 8 share the "
                                  "character's ninth bit, and no record of the program's is one",
    "test_mode_memory_test_draw": "the arcade's own memory test, kept as the original (src/arcade/): its words are the "
                                  "board's"}}}    # (family 3, below)
# step 9, t9h: (3) nothing of the game but the arcade's memory test (src/arcade/) is on a cell's word any more, so the
# layer keeps its cells as its own records, struct text_cell (the character and the colour, runtime/include/video/
# layer.h): the back-end packs the chip's halfword where it shows the layer to the board (memory.TEXT_CELL_STORAGE).
# The memory test, the arcade's own and kept as the original, works out the board's word of each result cell and
# hands it whole to the layer (video_text_word, memory.TEXT_CELL_WORDS above), which keeps it as its two parts
memory.TEXT_CELL_STORAGE = {"text_layer_cells": "text_cell"}
# step 9, r9h: (1) the car's model is a car of the eight (0 to 7): every store takes it from the program's tables of
# models (FIELD_VALUE_DATA: car_select_default_cars by the player's place, attract_demo_races' model by the demo's car)
# or from the turntable's angle in eighths; with it and the slide's range after its sign branch (VALUE_RANGE_FOLDS),
# player_car_animate's frame of the wheel is the plain sum of the model's frames and the slide's
memory.FIELD_VALUES = {**memory.FIELD_VALUES, "car.model": 0x7}
memory.FIELD_VALUE_DATA = frozenset(("car_select_default_cars", "attract_demo_races"))
memory.VALUE_RANGE_FOLDS = frozenset(("player_car_animate",))
# step 9, r9h: (2) partial writes whose kept part the game's values never reach, counted apart from partial_writes
# (UNREACHED_PART_ROUTINES; build/p2r9/par/notes_r9h.md, sections 1-4, gives each bound and what a rule taking it
# would need)
UNREACHED_PART_ROUTINES = {
    "player_car_drive": (("road_x",), "the car's road x clamped to the road's edges: the half width is 0x108 to 0x1B8 "
                         "(the courses' width codes 3 to 5 and the ramp toward them), so the edge's 16 bits have the "
                         "sign the 16-bit road x has on that side and the high half kept is its sign extension"),
    "road_surface_halfway_lines": (("stripe_count",), "the segment counter handed in the low half: the window's "
                                   "segment plus the projected ones stays below 0x10000 (the longest route with the "
                                   "goal's run is 27391 segments), so the high half kept is 0 and the 16-bit +1 never "
                                   "carries"),
    "race_car_draw_behind": (("scale",), "the distance behind times 3, shifted in its low half: the distance is the "
                             "segment gap of two cars of a race, which the route's length (under 0x5456 segments "
                             "apart) keeps below what would carry into the high half"),
    "test_mode_coin_assignments_manual_draw": (("credits",), "the credits a chute's coins give, set to 9 in the low "
                                               "byte: with the settings' choices (1-9 coins per credit and per chute, "
                                               "bonus 0, 2-9 or free play) the credits are at most 234, so the high "
                                               "bytes kept are 0"),
}

# step 9, p9: the state compared as the C keeps it (the runtime's native hash of struct game, the board's memories the
# layers write and struct world, by its description: memory.NATIVE_STATE_HASH), against references made from the
# game's own state, not the board's bytes
memory.NATIVE_STATE_HASH = True
# the scenarios' state references are the game's own (tools/state_references.py), made from the build checked
# against MAME through the projection for the last time; check_scenarios.py and check_sound.py compare them whole
STATE_REFERENCE = "state_hashes.txt"

# step 9, p9: the C writes the host's alone (memory.HOST_WRITES): no setter writes an address into the bytes, a clear
# of the bytes clears the host's of the same range (host_clear), and unrolled_copy, unused, copies by address with
# no host part following it
memory.HOST_WRITES = True
memory.HOST_WRITES_UNFOLLOWED = frozenset(("unrolled_copy",))

# step 9, p9: turntable_scenery_show's leftover, what turntable_draw hands back with the object's flags put in its low
# byte, goes into each item's second halfword of item_places, where only flags bit 5 is read back: the original reads
# the halfword whole (00582A or.h) but stores only its low byte into the flags (00582D mov.b), so the high byte reaches
# nothing (and start_object clears an object's 100 bytes before another family has the slot); it was there only for
# the board's bytes, and with the projection gone the C keeps the byte alone (memory.DROPPED_HIGH_BYTES)
memory.DROPPED_HIGH_BYTES = {"turntable_scenery_show": "leftover"}
# step 9, p9: host.c is not kept apart from the measures (Sebas, 18-12: "si es como proyection, afuera"): what the C
# needs as it runs is world.c, counted; what only the runtime's bus and asset loader asked in the board's addresses
# went with round b9 (ASSET_LINKS and REGISTER_PLACES below), so nothing of host.c is left for a board.c
memory.HOST_FILES = {
    "world.c": "what the C keeps in the host's memory beside the game's state: struct world's host parts, their "
               "accessors and clears, and the records' halfwords as the program reads them",
}

# step 9, b9a: the links of the program's data are the extractor's, not the C's (memory.ASSET_LINKS): asset_links.txt
# says the functions' numbers, what each object starts with and the arrays, the assets hold each link as what it is,
# and game_code, function_number, function_families, object_link and game_board_arrays are gone
memory.ASSET_LINKS = True
# step 9, b9b: the runtime reaches the devices with no bus address (runtime/include/devices/layer.h): each register is
# its place, a device's number and the offset in it (enum device_register's values), the extractor writes such places in
# the assets where the program's data has a device's address (screen_hardware_records, route_map_sea_colour_addresses),
# and what each device is, with its size, is the layer's back-end's (runtime/src/devices.c)
memory.REGISTER_PLACES = True
memory.DEVICE_ENUM, memory.DEVICE_PLACE_ENUM = "device_register", "device"
# ... and the four areas are the layers' own memories, whose pointers the runtime has (runtime/src/layer_memories.c):
# the video layer's two, the link's and the sound's
memory.BOARD_AREAS = {area: (pointer, struct, None) for area, (pointer, struct, _bytes) in memory.BOARD_AREAS.items()}
memory.NOTES["hardware"] = [
    "/* the devices' registers, each its place in its device: device_read8(NAME), device_write8(NAME, value)..., and",
    "   register_place(NAME) where the code works a place out from one */"]
memory.NOTES["areas"] = [
    "/* the layers' memories the game draws and keeps into: the video layer's two (the tiles, the text and the video's",
    "   registers; the sprites' list), the sound's and the link's, each a structure with its variables at their places;",
    "   the runtime has them (runtime/src/layer_memories.c) */"]
