"""
Name:        sound_tables.py
Description: the sound driver's tables in the typed format: the voices' numbers, the pitch tables, the note codes, the velocity curve, the bend ranges, the
             MIDI part templates, the instruments, the drum kits, the engine and tyre noises
Version:     0.1.0
Created:     27-10-2026
Modified:    12-12-2026
Author:      Sebastian Toyos

The tables the sound driver (src/sound/*.c) reads, little endian,
written in the core's typed format (tools/core/formats/typed.py), which one reader reads back for every
piece: 'layout TYPE' and rows of values, 'layout NAME SIZE column:type ...' and a record a row, 'record
KEYWORD SIZE column:type ...' and rows that start with the keyword, a column:type:N cell written HIGH:LOW
in hex (split at bit N), names for places (sound_names: NAME or NAME+0xNN, names.txt gives their offsets)
and 'bytes XX ...' for what no row explains. Comments ('#') say what the values are: which indices point
at a record. Every format's from_text is typed.from_text: to_text(data) gives the very
bytes back for any data.

Where a table is pointers and records (part_templates, instruments, synth_patches, drum_kits, the pitch
tables, bend_range_tables), the pointers come first, by index, as the places they point at (the piece's
own name and +0xNN for its records); then the records in the order they lie, each under a comment that
starts with its place (+0xNN) and says which indices point at it. A record ends where the next one starts.

The formats (FORMATS is one dictionary for every module, so their names start with sound_):
- sound_voice_numbers: the number each of the 30 voices has in the sound layer (layer_voices).
- sound_semitone_pointers: 12 pointers by semitone alone (the pitch pointer tables nothing reads).
- sound_synth_pitch_tables: by semitone, the run of the synthesizer's pitches (one a pitch bend step, 1/16 semitone)
  start_synth_note reads at the run + 2 x the bend; the runs run on below and above the octave. A value is
  OCTAVE:STEP split at bit 11: the octave's offset in 5 bits (1F is -1, 1 is +1) and the frequency.
- sound_sample_pitch_tables: the same for the samples, split at bit 12: OCTAVE:STEP, the octave's offset in 4
  bits (F is -1) and the step, in quarters of 1/1024 octave rate (sound/sampler.h).
- sound_note_codes: by MIDI note number (+ the part's transpose), the note code: octave << 4 | semitone.
- sound_velocity_levels: by note-on velocity, the note's level.
- sound_bend_range_tables: by the part's bend_range, the run of pitch steps by the pitch bend's distance
  from the centre.
- sound_part_templates: by sound set (CC 20), the parts' settings.
- sound_instruments: by program 00-7F, the instrument: its samples by key, or the synthesizer's patch.
- sound_drum_kits: by program F0-FF, the kit's notes: pitch, time-out and sample.
- sound_revs_levels, sound_revs_pitches, sound_revs_list: the engine's level and pitch by revs, the revs of
  the engine sweep.
- sound_tyre_noises: the 8 tyre noises: sample, pitch, level, duration.
"""
import struct

from formats import sound_names
from formats import typed

SEMITONES = ("C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B")
RUN_STEPS = 16                      # pitch table steps a semitone (1/16 semitone)
ROW = 16                            # values a row in the long lists


# ---- helpers ----

def read(text):
    """Every format's from_text: the typed format, its names the sound program's."""
    return typed.from_text(text, resolve=sound_names.resolve)


def _hex(value, digits=2):
    return f"0x{value:0{digits}X}"


def _signed(value, bits):
    """A field of 'bits' bits as a signed number: +3, -1, 0."""
    if value & 1 << (bits - 1):
        value -= 1 << bits
    return f"{value:+d}" if value else "0"


def _u16(data, at):
    return data[at] | data[at + 1] << 8


def _base(name):
    """Where the piece 'name' is (its pointers into itself are places of it)."""
    return sound_names.place_of(name)


def _header(writer, text):
    """A comment of several lines, wrapped at 110 columns."""
    line = ""
    for word in text.split():
        if line and len(line) + len(word) + 3 > 110:
            writer.comment(line)
            line = ""
        line = f"{line} {word}" if line else word
    if line:
        writer.comment(line)


def _values(writer, data, kind, per_row, comment=lambda first, count: None):
    """Rows of plain values (writer.layout(kind) before): '[FIRST]' then up to per_row values; what is left
    of a value as bytes."""
    size = typed.SIZES[kind]
    count = len(data) // size
    for first in range(0, count, per_row):
        values = [int.from_bytes(data[at * size:at * size + size], "little") for at in range(first, min(count, first + per_row))]
        writer.row([f"[{first}]"] + [_hex(value, size * 2) for value in values], comment(first, len(values)))
    if len(data) % size:
        writer.raw(data[count * size:])


def _pointer_table(writer, data, base, count, label):
    """The table's pointers as the places they point at, by index (label(index) after '#'); returns
    (count, the record starts: offsets in the piece the pointers give after the pointers, sorted)."""
    count = min(count, len(data) // 2)
    writer.layout("u16")
    for index in range(count):
        writer.row([f"[{index}]", sound_names.pointer_text(_u16(data, index * 2))], label(index))
    starts = sorted({_u16(data, index * 2) - base for index in range(count)} & set(range(count * 2, len(data))))
    return count, starts


def _records(writer, data, count, base, starts, label):
    """[(start, end, comment)] of the records after the pointers; writes the bytes before the first record
    as bytes. The comment: the record's place and the indices that point at it (label(index))."""
    first = starts[0] if starts else len(data)
    if first > count * 2:
        writer.comment("bytes no pointer reaches")
        writer.raw(data[count * 2:first])
    spans = []
    for start, end in zip(starts, starts[1:] + [len(data)]):
        users = [label(index) for index in range(count) if _u16(data, index * 2) == base + start]
        spans.append((start, end, f"+0x{start:X}" + (f": {', '.join(users)}" if users else "")))
    return spans


# ---- the voices' numbers ----

def voice_numbers_to_text(data):
    writer = typed.Writer()
    writer.comment("layer_voices: by voice (the 30 voice records, init_voice_channels), the number the sound layer knows it")
    writer.comment("by: 00-1A a voice of the sampler's, 80 and up one of the synthesizer's")
    writer.layout("u8")
    for voice, number in enumerate(data):
        writer.row([f"[{voice}]", _hex(number)], f"voice {voice}: " + ("sampled" if number < 0x80 else "synthesizer"))
    return writer.text()


# ---- pitch tables ----

def semitone_pointers_to_text(data):
    writer = typed.Writer()
    writer.comment("12 pointers by semitone (C..B) in the shape of a pitch table's: nothing reads them (the driver")
    writer.comment("reads the table after them by the note's semitone)")
    count = len(data) // 2
    writer.layout("u16")
    for index in range(count):
        writer.row([f"[{index}]", sound_names.pointer_text(_u16(data, index * 2))],
                   SEMITONES[index] if index < 12 else None)
    if len(data) % 2:
        writer.raw(data[-1:])
    return writer.text()


def _pitch_tables(name, header, split):
    """A pitch table: 12 pointers by semitone into its runs, then the runs, a row of 16 values (32 bytes)
    split at bit 'split', each with its place and the semitones that point at it after '#'."""
    def to_text(data):
        writer = typed.Writer()
        _header(writer, header)
        count = min(12, len(data) // 2)
        writer.layout("u16")
        for index in range(count):
            writer.row([f"[{index}]", sound_names.pointer_text(_u16(data, index * 2))], SEMITONES[index])
        base = _base(name)
        pointers = {_u16(data, index * 2) - base: SEMITONES[index] for index in range(count)}
        runs = (len(data) - count * 2) // (RUN_STEPS * 2)
        writer.layout(None, "pitch_run", RUN_STEPS * 2, [typed.column(f"step_{step}", "u16", split) for step in range(RUN_STEPS)])
        for run in range(runs):
            at = count * 2 + run * RUN_STEPS * 2
            words = [_u16(data, at + step * 2) for step in range(RUN_STEPS)]
            writer.row([f"[{run}]"] + [typed.split_text(word, split) for word in words],
                       f"+0x{at:X}" + (f": {pointers[at]}" if at in pointers else ""))
        writer.raw(data[count * 2 + runs * RUN_STEPS * 2:])
        return writer.text()
    return to_text


SYNTH_PITCH_HEADER = ("synth_pitch_tables (start_synth_note 12E0, retune_synth_voice 13D8): by the note's semitone, a pointer to its "
               "run of the synthesizer's pitches, one a pitch bend step (1/16 semitone), read at the run + 2 x the bend: the runs "
               "go on below and above, so a bend reaches the neighbouring semitones. A pitch is OCTAVE:STEP: the octave's "
               "offset in 5 bits (1F is -1, 1 is +1; the note's octave is added to it) and the frequency, hex. A row "
               "is a run of 16 steps; after '#' its place and the semitone that points at it.")
SAMPLE_PITCH_HEADER = ("sample_pitch_tables (play_midi_message 0599, retune_voice 0705): by the note's semitone, a pointer to "
                    "its run of the samples' pitches, one a pitch bend step (1/16 semitone), read at the run + 2 x (the bend "
                    "+ the split's tune): the runs go on below and above. A pitch is OCTAVE:STEP: the octave's offset in "
                    "4 bits (F is -1; the note's octave and the split's are added) and 4 x the step (the rate is "
                    "2^octave x (1024 + step) / 1024), hex. A row is a run of 16 steps; after '#' its place and the semitone that points at it.")


# ---- note codes, the velocity curve, the lists by revs ----

def note_codes_to_text(data):
    writer = typed.Writer()
    writer.comment("note_codes (play_midi_message 0410): by MIDI note number (+ the part's transpose), the note code")
    writer.comment("the voices keep: its octave (signed, high nibble) << 4 | its semitone (C = 0 .. B = B); 12 a row")
    writer.layout("u8")

    def octave(first, count):
        octaves = {byte >> 4 for byte in data[first:first + count]}
        return f"notes 0x{first:02X}-0x{first + count - 1:02X}" + (f": octave {_signed(data[first] >> 4, 4)}"
                                                                    if len(octaves) == 1 else "")
    _values(writer, data, "u8", 12, octave)
    return writer.text()


def _value_list(kind, header, index_name):
    def to_text(data):
        writer = typed.Writer()
        _header(writer, header)
        writer.layout(kind)
        _values(writer, data, kind, ROW, lambda first, count: f"{index_name} 0x{first:02X}-0x{first + count - 1:02X}")
        return writer.text()
    return to_text


VELOCITY_HEADER = "velocity_levels (play_midi_message 0425): by note-on velocity 00-7F, the note's level (00-FF), 16 a row."
ENGINE_LEVELS_HEADER = ("engine_levels (set_engine_pitch 376D): by revs 00-FF, the engine's level before the loudness is "
                        "taken off (0 loudest), 16 a row.")
SWEEP_HEADER = ("engine_sweep_revs (engine_sweep_tick 3AF3): the revs the engine sweep plays one after another every 65 "
                "ticks, up the list and back down; 0 at its ends turns it. 16 a row.")


def engine_pitches_to_text(data):
    writer = typed.Writer()
    _header(writer, "engine_pitches (set_engine_pitch 376D): by revs 00-FF, the engine sample's pitch, OCTAVE:STEP "
                    "(the octave in 4 bits, F is -1, E is -2; the step times 4), hex; a random "
                    "amount is added where the octave is negative. 16 a row.")
    rows = len(data) // (ROW * 2)
    writer.layout(None, "pitch_row", ROW * 2, [typed.column(f"revs_{step:X}", "u16", 12) for step in range(ROW)])
    for row in range(rows):
        words = [_u16(data, (row * ROW + step) * 2) for step in range(ROW)]
        writer.row([f"[{row}]"] + [typed.split_text(word, 12) for word in words],
                   f"revs 0x{row * ROW:02X}-0x{row * ROW + ROW - 1:02X}")
    writer.raw(data[rows * ROW * 2:])
    return writer.text()


# ---- bend ranges ----

BEND_HEADER = ("bend_range_tables (play_midi_message 0692): by the part's bend_range, a pointer to its table: by the "
               "pitch bend's distance from the centre (bits 5-12 of the 14-bit bend, negated below the centre), the "
               "pitch steps (1/16 semitone) the voices move; a table is 256 steps, 16 a row, after its place.")


def bend_tables_to_text(data):
    writer = typed.Writer()
    _header(writer, BEND_HEADER)
    base = _base("bend_range_tables")
    count, starts = _pointer_table(writer, data, base, 12, lambda index: f"bend_range {index}")
    spans = _records(writer, data, count, base, starts, lambda index: f"bend_range {index}")
    for start, end, comment in spans:
        writer.comment(comment)
        writer.layout("u8")
        _values(writer, data[start:end], "u8", ROW)
    return writer.text()


# ---- part templates ----

PART_COLUMNS = [typed.column(name, kind) for name, kind in (
    ("flags", "u8"), ("midi_channel", "u8"), ("volume", "u8"), ("program", "u8"), ("transpose", "s8"), ("at_05", "u8"),
    ("lfo_frequency", "u8"), ("at_07", "u8"), ("effective_volume", "u8"), ("bend_range", "u8"))]
PART_SIZE = 10
MUSIC_PARTS = 8
TEMPLATES_HEADER = ("part_templates (CC 20, select_sound_set 098C; init_parts 0316 for sound set 0): by sound set, a "
                    "pointer to its template: the 8 music parts (midi_part: flags (bit 7 plays, bit 0 at full volume), "
                    "MIDI channel, volume, program (F0-FF: drum kit 0-F), transpose (added to the note), at_05 "
                    "(unread), lfo_frequency (its vibrato: the speed in bits 3-5), at_07 (unread), effective_volume (worked out "
                    "again), bend_range), then the sound set's group of samples (samples/sounds.txt), then for sound set 0 "
                    "the 5 parts of channels A-E (the effects'), which no CC 20 changes.")


def part_templates_to_text(data):
    writer = typed.Writer()
    _header(writer, TEMPLATES_HEADER)
    base = _base("part_templates")
    count, starts = _pointer_table(writer, data, base, 15, lambda index: f"sound set {index:X}")
    writer.layout(None, "midi_part", PART_SIZE, PART_COLUMNS)
    writer.record("samples", 1, [typed.column("group", "u8")])
    for start, end, comment in _records(writer, data, count, base, starts, lambda index: f"sound set {index:X}"):
        writer.comment(comment)
        at = start

        def part(at):
            cells = [_hex(byte) for byte in data[at:at + PART_SIZE]]
            cells[4] = str(struct.unpack("b", data[at + 4:at + 5])[0])
            writer.row(cells, f"channel {data[at + 1]:X}")
        if end - at >= MUSIC_PARTS * PART_SIZE + 1:
            for _ in range(MUSIC_PARTS):
                part(at)
                at += PART_SIZE
            writer.row(["samples", _hex(data[at])])
            at += 1
        while end - at >= PART_SIZE:
            part(at)
            at += PART_SIZE
        if at < end:
            writer.comment("after the parts: nothing reads it")
            writer.raw(data[at:end])
    return writer.text()


# ---- instruments ----

INSTRUMENTS_HEADER = ("instruments (play_midi_message 03D3): by program 00-7F, a pointer to its instrument: its flags "
                      "(sampled 01, synth 02: bit 1), then key splits of 4 bytes, the last one for the highest notes: top "
                      "(the split takes the notes up to it, after the transpose), then for a sampled instrument the "
                      "sample (samples/sounds.txt), tune (pitch steps added to the bend) and octave (its high nibble added to "
                      "the note's octave); for a synth one the note on reads only the patch "
                      "(apply_synth_*_volume read the top byte as the patch).")
SPLIT_COLUMNS = {"sampled": ("top", "sample", "tune", "octave"), "synth": ("top", "patch", "at_2", "at_3")}


def instruments_to_text(data):
    writer = typed.Writer()
    _header(writer, INSTRUMENTS_HEADER)
    base = _base("instruments")
    count, starts = _pointer_table(writer, data, base, 128, lambda index: f"program 0x{index:02X}")
    writer.record("sampled", 1, [typed.column("flags", "u8", fixed=0x01)])
    writer.record("synth", 1, [typed.column("flags", "u8", fixed=0x02)])
    writer.record("flags", 1, [typed.column("flags", "u8")])
    shape = None
    for start, end, comment in _records(writer, data, count, base, starts, lambda index: f"program 0x{index:02X}"):
        flags = data[start]
        kind = {0x01: "sampled", 0x02: "synth"}.get(flags)
        if (kind or "sampled") != shape and end - start >= 5:
            shape = kind or "sampled"
            writer.layout(None, f"{shape}_split", 4, [typed.column(name, "u8") for name in SPLIT_COLUMNS[shape]])
        writer.comment(comment)
        writer.row([kind] if kind else ["flags", _hex(flags)])
        at = start + 1
        while end - at >= 4:
            top, sample, tune, octave = data[at:at + 4]
            note = f"octave {_signed(octave >> 4, 4)}" if shape == "sampled" and octave and not octave & 0x0F else None
            writer.row([_hex(top), _hex(sample), _hex(tune), _hex(octave)], note)
            at += 4
        if at < end:
            writer.raw(data[at:end])
    return writer.text()


# ---- drum kits ----

KITS_HEADER = ("drum_kits (play_midi_message 0372): by program F0-FF (kit 0-F), a pointer to its notes, 3 bytes a "
               "MIDI note from 0 (the row's [N]): the pitch (its octave, and the step's top "
               "bits), the time-out (drum_timeout: drum_timeout_tick stops the note when it runs "
               "out) and the sample (FF: the note plays nothing). A kit ends where the next one starts: "
               "one shorter than 128 notes reads its last ones from the next.")


def drum_kits_to_text(data):
    writer = typed.Writer()
    _header(writer, KITS_HEADER)
    base = _base("drum_kits")
    count, starts = _pointer_table(writer, data, base, 16, lambda index: f"kit {index:X} (program F{index:X})")
    writer.layout(None, "drum_note", 3, [typed.column("pitch", "u8"), typed.column("timeout", "u8"),
                                          typed.column("sample", "u8")])
    for start, end, comment in _records(writer, data, count, base, starts, lambda index: f"kit {index:X}"):
        writer.comment(comment)
        notes = (end - start) // 3
        for note in range(notes):
            pitch, timeout, sample = data[start + note * 3:start + note * 3 + 3]
            writer.row([f"[{note}]", _hex(pitch), _hex(timeout), _hex(sample)], "no sound" if sample == 0xFF else None)
        if start + notes * 3 < end:
            writer.raw(data[start + notes * 3:end])
    return writer.text()


# ---- tyre noises ----

def tyre_noises_to_text(data):
    writer = typed.Writer()
    writer.comment("tyre_noises (update_tyre_noise 3DE6, start_tyre_noise 3E86): by the game's request 1-8 (the screen")
    writer.comment("page's tyre_noise), the noise: its sample, pitch (the octave and the step's top bits), level (0 the loudest) and")
    writer.comment("duration (passes without a request before it stops)")
    writer.layout(None, "tyre_noise", 4, [typed.column(name, "u8") for name in ("sample", "pitch", "level", "duration")])
    count = len(data) // 4
    for index in range(count):
        writer.row([f"[{index}]"] + [_hex(byte) for byte in data[index * 4:index * 4 + 4]], f"request {index + 1}")
    writer.raw(data[count * 4:])
    return writer.text()


FORMATS = {name: (".txt", to_text, read) for name, to_text in (
    ("sound_voice_numbers", voice_numbers_to_text),
    ("sound_semitone_pointers", semitone_pointers_to_text),
    ("sound_synth_pitch_tables", _pitch_tables("synth_pitch_tables", SYNTH_PITCH_HEADER, 11)),
    ("sound_sample_pitch_tables", _pitch_tables("sample_pitch_tables", SAMPLE_PITCH_HEADER, 12)),
    ("sound_note_codes", note_codes_to_text),
    ("sound_velocity_levels", _value_list("u8", VELOCITY_HEADER, "velocity")),
    ("sound_bend_range_tables", bend_tables_to_text),
    ("sound_part_templates", part_templates_to_text),
    ("sound_instruments", instruments_to_text),
    ("sound_drum_kits", drum_kits_to_text),
    ("sound_revs_levels", _value_list("u8", ENGINE_LEVELS_HEADER, "revs")),
    ("sound_revs_pitches", engine_pitches_to_text),
    ("sound_revs_list", _value_list("u8", SWEEP_HEADER, "step")),
    ("sound_tyre_noises", tyre_noises_to_text),
)}
