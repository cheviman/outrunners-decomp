#!/usr/bin/env python3
"""
Name:        extract_assets.py
Description: extracts the game's assets from the user's own ROM set, driven by assets.json (as in
             n64decomp/sm64)
Version:     0.1.2
Created:     25-10-2026
Modified:    18-12-2026
Author:      Sebastian Toyos

Usage:
  python extract_assets.py [rom folder or .zip]   extract what is missing or out of date (default ROM: rom/)
  python extract_assets.py --force [rom]          extract everything again
  python extract_assets.py --clean                delete every extracted asset
  python extract_assets.py --check [rom]          build back what can go into the ROM and compare the bytes
  --only TYPE[,TYPE]                               with any of them: only the assets of those types
  --into FOLDER                                    with any of them: the assets' folder instead of assets/
                                                   (the build's: beside the executables, build/bin/assets)

assets.json holds positions only: every byte comes from the user's own ROM set when the assets are
extracted, into assets/ (which, like the ROM, stays out of the repository). Each asset is in a format the
usual tools open (indexed PNG, WAV, text), and --check builds the board's regions back from the files and
compares them with the set, chip by chip.

An asset is out of date when a file its last extraction read has changed since (symbols.txt, the formats,
the tools: assets/.inputs.json keeps each one's digest), and is extracted again: the assets always match
the symbols and the tools they are run with.

Nothing outside assets/ is written or deleted (outrunners-port's issue 24): an asset's path that is not
inside it stops the tool where assets.json gives it, and is left alone, and said, where the state of the
last extraction does (assets/.extracted, a file anything may have written).
"""
import hashlib
import json
import os
import re
import shutil
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "core"))
import asset_formats  # noqa: E402
import data_formats  # noqa: E402
from formats import typed  # noqa: E402
import orunners_rom  # noqa: E402
import pcm_samples  # noqa: E402
import tilesets  # noqa: E402

MANIFEST = ROOT / "assets.json"
ASSETS = ROOT / "assets"          # (--into: another folder; an asset's path, assets/..., is then in it)
STATE = ASSETS / ".extracted"     # manifest version, then the path of every asset extracted
INPUTS = ASSETS / ".inputs.json"  # by asset path: its manifest entry and the digest of every file it read

REGION_BUILDERS = {
    "program": orunners_rom.build_program,
    "tiles": orunners_rom.build_tiles,
    "sprites": orunners_rom.build_sprites,
    "sound": orunners_rom.build_sound,
    "pcm": orunners_rom.build_pcm,
}


def set_folder(folder):
    """The assets' folder (--into), and the state's files in it"""
    global ASSETS, STATE, INPUTS
    ASSETS = Path(folder).resolve()
    STATE = ASSETS / ".extracted"
    INPUTS = ASSETS / ".inputs.json"


def place(relative_path):
    """Where an asset's path (assets/..., as assets.json and the state give it) is: in the assets' folder;
    ValueError for a path that does not start at assets/"""
    return ASSETS / Path(relative_path).relative_to("assets")


def inside_assets(relative_path):
    """Whether an asset's path, as assets.json or the last extraction's state gives it, is inside assets/ as
    the file system has it (its dots and the links out of it followed); assets/ itself is not. Nothing else
    is written or deleted."""
    try:
        return ASSETS.resolve() in place(relative_path).resolve().parents
    except (OSError, RuntimeError, ValueError):    # (a path the system cannot follow: a loop of links, a NUL)
        return False


# ---- what an extraction reads ----
_opened = None    # while an asset is extracted, the paths of the files it opens (the audit hook adds them)


def _audit(event, arguments):
    if event == "open" and _opened is not None and arguments and isinstance(arguments[0], (str, bytes, os.PathLike)):
        _opened.add(arguments[0])


sys.addaudithook(_audit)


def _input_of(path):
    """A file an extraction read, as its path from ROOT with '/', when it decides what the extraction writes;
    else None: only the repository's files, not the ROM set (manifest_version and the ROM's own bytes say what
    it holds), not the assets, not Python's caches, and of the C's files only src/table.c (the tables the C
    reads, where pieces start: rom_tables; the rest of the C only picks the file a piece's section is written
    in, subjects_of, never its bytes or its layout: a new C alone does not make the data out of date)"""
    try:
        full = Path(os.fsdecode(path)).resolve()
        relative = full.relative_to(ROOT)
    except (OSError, RuntimeError, ValueError):
        return None
    if full == ASSETS or ASSETS in full.parents or not full.is_file() or "__pycache__" in relative.parts \
            or relative.parts[0] in ("rom", "build", ".git"):
        return None
    if relative.parts[0] == "src" and relative.as_posix() != "src/table.c":
        return None
    return relative.as_posix()


def _digest(path):
    return hashlib.sha1(path.read_bytes()).hexdigest()


def _loaded_modules():
    """The repository's Python files loaded before any asset is extracted (this tool and the modules it
    imports at its start): an input of every asset"""
    files = (getattr(module, "__file__", None) for module in list(sys.modules.values()))
    return {found for found in (_input_of(file) for file in files if file) if found}


def entry_text(asset):
    """An asset's manifest entry as the inputs keep it: another entry, another extraction"""
    return json.dumps(asset, sort_keys=True)


def read_inputs():
    try:
        recorded = json.loads(INPUTS.read_text(encoding="utf-8"))
    except (OSError, ValueError):
        return {}
    return recorded if isinstance(recorded, dict) else {}


def out_of_date(asset, recorded):
    """Whether the asset's last extraction read a file that has changed since, was made from another manifest
    entry, or left no record of what it read (an extraction before 0.1.2)"""
    record = recorded.get(asset["path"])
    if not isinstance(record, dict) or record.get("entry") != entry_text(asset) \
            or not isinstance(record.get("files"), dict):
        return True
    for relative, digest in record["files"].items():
        path = ROOT / relative
        if not path.is_file() or _digest(path) != digest:
            return True
    return False


def write_inputs(recorded, listed):
    """What each asset read, for the next run (the assets the state no longer lists go from it)"""
    INPUTS.parent.mkdir(parents=True, exist_ok=True)
    kept = {path: record for path, record in recorded.items() if path in listed}
    INPUTS.write_text(json.dumps(kept, indent=1, sort_keys=True) + "\n", encoding="utf-8")


def extract_recorded(asset, data, region_of, recorded):
    """extract() with the files it reads recorded under the asset's path: the modules loaded at the start, and
    every file it opens"""
    global _opened
    _opened = set()
    try:
        files = extract(asset, data, region_of)
        read = _loaded_modules() | {found for found in (_input_of(path) for path in _opened) if found}
    finally:
        _opened = None
    recorded[asset["path"]] = {"entry": entry_text(asset),
                               "files": {relative: _digest(ROOT / relative) for relative in sorted(read)}}
    return files


def load_manifest():
    manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
    for asset in manifest["assets"]:
        asset["offset"] = int(asset["offset"], 0)
        asset["size"] = int(asset["size"], 0)
        if asset["region"] not in REGION_BUILDERS:
            raise SystemExit(f"assets.json: unknown region '{asset['region']}' for {asset['path']}")
        if not inside_assets(asset["path"]):
            raise SystemExit(f"assets.json: the path '{asset['path']}' is not inside assets/")
    return manifest


def palette_colors(program, offset, count, alternate):
    """'count' palette entries at 'offset' of the program ROM as (red, green, blue): in the palette window's
    alternate format (the low bit of blue, green and red in bits 14-12), or as palette RAM holds them."""
    colors = []
    for index in range(count):
        value = int.from_bytes(program[offset + index * 2:offset + index * 2 + 2], "little")
        if alternate:
            red = ((value >> 12) & 1) | ((value << 1) & 0x1E)
            green = ((value >> 13) & 1) | ((value >> 3) & 0x1E)
            blue = ((value >> 14) & 1) | ((value >> 7) & 0x1E)
            value = blue << 10 | green << 5 | red
        colors.append(asset_formats.rgb555(value & 0x7FFF))
    return colors


SHEET_NOTES = ["Each piece goes back into the sprite ROM at 'word' (32-bit words, bank << 20 | address), cut from "
               "the sheet at x, y (width, height in pixels); 'record' is its number among the piece records at "
               "0x122B74. 'rows' are the sheet's animations, by the index of their first piece.",
               "4-bit sheets: up to 8 palettes, 32 entries each ('palettes', by slot): a pixel is slot * 32 + its pen "
               "where the board draws it, slot * 32 + 16 + its pen where it does not, shown see-through: pen 0 and, "
               "unless the piece is 'opaque' (the game draws it so: the end code is a color), the end code 15 at a "
               "word's edges and what follows a word that ends with it. 8-bit sheets: the pixel is the pen; pen 0 "
               "is see-through, and so is pen 255 where the sheet's pieces are not opaque (it is their end code, "
               "which the board does not draw).",
               "'palettes' are where the colours are in the program ROM; a piece's 'palette_from' says how its "
               "palette was found: 'drawn' in the scenarios, 'nearby' (a piece no scenario draws, given its "
               "neighbour's) or 'chosen' by hand (sprite_palettes.json)."]


def sheet_parts(sheet_path, sheet, by_number, palettes, slots_most):
    """A sheet as parts that each fit a PNG: one kind of pieces (4 or 8 bits a pen) and at most 'slots_most'
    palettes for the 4-bit ones (1 for 8-bit): [(path, rows)], the first part keeping the sheet's path."""
    parts, current, slots, bits = [], [], [], None
    for name, numbers in sheet["rows"]:
        row = []
        for number in numbers:
            frame = by_number[number]
            palette = palettes.get(number, (None, "none"))[0]
            fits = bits in (None, frame["bits"]) and (palette in slots or len(slots) < (slots_most if frame["bits"] == 4 else 1))
            if not fits:
                if row:
                    current.append([name, row])
                parts.append(current)
                current, row, slots, bits = [], [], [], None
            bits = frame["bits"]
            if palette not in slots:
                slots.append(palette)
            row.append(number)
        if row:
            current.append([name, row])
    if current:
        parts.append(current)
    return [(sheet_path if index == 0 else f"{sheet_path}_{index + 1}", rows) for index, rows in enumerate(parts)]


def extract_sprites(asset, sprites, program, path):
    """The sprite ROM's pieces as sheets (sprite_sheets.txt): a PNG per family of objects or stretch of
    animations, in folders, each with a JSON beside it that says where each piece is in it and where it goes
    back in the sprite ROM; what no piece covers as small sheets of their own."""
    known = json.loads((ROOT / asset["palettes"]).read_text(encoding="ascii"))
    eight = {int(number, 16) for number in known.get("bits8", [])}
    frames = asset_formats.sprite_records(program, int(asset["records"], 0), asset["count"],
                                          lambda number: 8 if number in eight else 4)
    by_number = {frame["number"]: frame for frame in frames}
    formats = known.get("formats", {})
    palettes = {int(number, 16): (int(offset, 0), source)
                for source in ("drawn", "nearby", "chosen") for number, offset in known.get(source, {}).items()}
    opaque = {int(number, 16) for numbers in known.get("opaque", {}).values() for number in numbers}
    sheets, where = asset_formats.load_sprite_sheets(ROOT / asset["sheets"], list(by_number))
    left_out = [number for number in by_number if number not in where]
    if left_out:
        raise SystemExit(f"{asset['sheets']}: records in no sheet: "
                         + ", ".join(f"{number:04X}" for number in left_out[:12]) + (" ..." if len(left_out) > 12 else ""))

    def colors_at(offset, count):
        if offset is None:
            return [(level * 255 // (count - 1),) * 3 for level in range(count)]
        return palette_colors(program, offset, count, formats.get(f"0x{offset:06X}", "alternate") == "alternate")

    files = 0
    written, ends = [], []
    covered = bytearray(len(sprites) // 4)
    for whole_path, sheet in sheets.items():
        for sheet_path, rows_of_part in sheet_parts(whole_path, sheet, by_number, palettes, asset_formats.SHEET_SLOTS):
            members = [by_number[number] for _, numbers in rows_of_part for number in numbers]
            bits = members[0]["bits"]
            slots = list(dict.fromkeys(palettes.get(frame["number"], (None, "none"))[0] for frame in members))
            pens = {frame["number"]: asset_formats.sprite_pens(sprites, frame) for frame in members}
            sizes = {number: (len(rows[0]) if rows else 0, len(rows)) for number, rows in pens.items()}
            placed, (width, height) = asset_formats.sheet_layout(rows_of_part, sizes)
            see_through = asset_formats.NOT_DRAWN if bits == 4 else 0
            canvas = [[see_through] * width for _ in range(height)]
            listing = []
            end_code_drawn = set()      # an 8-bit sheet's pen 255: whether the board draws it
            for frame in members:
                number = frame["number"]
                offset, source = palettes.get(number, (None, "none"))
                slot = slots.index(offset)
                x, y = placed[number]
                rows = pens[number]
                drawn = asset_formats.sprite_drawn(rows, bits, number in opaque)
                if bits == 8:
                    end_code_drawn |= {shown for row, flags in zip(rows, drawn)
                                       for pen, shown in zip(row, flags) if pen == 255}
                for line, row in enumerate(rows):
                    if bits == 4:
                        canvas[y + line][x:x + len(row)] = [slot * 32 + pen + (0 if shown else asset_formats.NOT_DRAWN)
                                                            for pen, shown in zip(row, drawn[line])]
                    else:
                        canvas[y + line][x:x + len(row)] = row
                listing.append({"index": len(listing), "record": f"{number:04X}", "x": x, "y": y,
                                "width": sizes[number][0], "height": sizes[number][1], "word": f"{frame['word']:06X}",
                                "slot": slot, "palette_from": source, "opaque": number in opaque})
                covered[frame["word"]:frame["word"] + frame["words"]] = b"\x01" * frame["words"]
            if bits == 4:
                colors, alphas = [], []
                for offset in slots:
                    shades = colors_at(offset, 16)
                    colors += shades + shades
                    alphas += [255] * 16 + [0] * 16
                options = {"alphas": alphas}
            else:
                colors = colors_at(slots[0], 256)
                # (a sheet with pens 255 drawn and not drawn shows them all see-through: the bytes are the same)
                hidden = (0,) if end_code_drawn == {True} else (0, 255)
                options = {"alphas": [0 if index in hidden else 255 for index in range(256)]}
            target = path / f"{sheet_path}.png"
            target.parent.mkdir(parents=True, exist_ok=True)
            asset_formats.write_png_indexed(target, canvas, colors, 8, **options)
            firsts, index = [], 0
            for name, numbers in rows_of_part:
                firsts.append({"row": name, "first": index, "pieces": len(numbers)})
                index += len(numbers)
            target.with_suffix(".json").write_text(json.dumps({
                "sheet": sheet_path, "description": sheet["description"], "notes": SHEET_NOTES, "bits": bits,
                "palettes": [f"0x{offset:06X}" if offset is not None else None for offset in slots],
                "rows": firsts, "frames": listing}, indent=1) + "\n", encoding="ascii")
            files += 2
            written.append(sheet_path)
            ends += [(frame["word"] + frame["words"], sheet_path) for frame in members]
    # what no piece covers and is not empty (0xFF): sheets of 8-pixel-wide 4-bit strips in unused/, named
    # after the sheet whose graphics end before them
    ends.sort()
    word = 0
    while word < len(covered):
        if covered[word] or sprites[word * 4:word * 4 + 4] == b"\xff\xff\xff\xff":
            word += 1
            continue
        start = word
        while word < len(covered) and not covered[word] and sprites[word * 4:word * 4 + 4] != b"\xff\xff\xff\xff":
            word += 1
        strip = {"number": None, "width": 8, "height": word - start, "word": start, "bits": 4}
        rows = asset_formats.sprite_pens(sprites, strip)
        before = [sheet_path for end, sheet_path in ends if end <= start]
        name = "unused/after_" + (before[-1].replace("/", "_") if before else "start")
        name += "_zeros" if not any(any(row) for row in rows) else ""
        while name in written:
            name += "_more"
        target = path / f"{name}.png"
        target.parent.mkdir(parents=True, exist_ok=True)
        asset_formats.write_png_indexed(target, rows, [(level * 17,) * 3 for level in range(16)], 8)
        target.with_suffix(".json").write_text(json.dumps({
            "sheet": name, "description": "graphics no piece record points at",
            "notes": ["Pens of the sprite ROM no piece covers, 8 a row: they go back at 'word' (32-bit words)."],
            "bits": 4, "palettes": [None], "rows": [{"row": "strip", "first": 0, "pieces": 1}],
            "frames": [{"index": 0, "record": None, "x": 0, "y": 0, "width": 8, "height": word - start,
                        "word": f"{start:06X}", "slot": 0, "palette_from": "none"}]}, indent=1) + "\n", encoding="ascii")
        files += 2
        written.append(name)
    # the list of the sheets, which the game reads them by
    (path / "sheets.txt").write_text("# the sprite sheets: NAME.png and NAME.json beside this file\n"
                                     + "".join(f"{name}\n" for name in written), encoding="ascii")
    return files + 1


def rom_tables(start, end):
    """[(address, name)] of the program's tables the game loads (src/table.c's registry, { "name", 0xADDRESSu,
    &name_data }) in start..end: places where data pieces start, besides symbols.txt's data and table lines.
    src/ram.h has no address of theirs the C does not read."""
    registry = (ROOT / "src" / "table.c").read_text(encoding="ascii")
    found = [(int(address, 16), name)
             for name, address in re.findall(r'^\t\{ "(\w+)", 0x([0-9A-F]+)u, &\1_data \},', registry, re.M)]
    if not found:
        raise SystemExit("src/table.c: no table in its registry")
    return [(address, name) for address, name in found if start <= address < end]


def subjects_of(places, symbols_path, sources, folder, code_size):
    """The file of each data piece by its subject, as the C has the code (symbols_path's file lines): a
    piece the C names takes the subject of the C file that names it the most (the loaders' lists, src/table.c
    and src/sound/tables.c, name every table once and read none: they are not among 'sources'); another one
    inside the code's chip (below code_size), the subject of the stretch of code it lies in (the original's
    linker laid the tables out beside the code that reads them); the rest go with the piece before them
    (data_formats.export). 'folder' is the C's folder the subjects are in (src/, src/sound/). Returns an
    address -> file name function for export's default_group."""
    stretches = sorted((int(address, 16), path) for address, path in
                       re.findall(r"^([0-9A-F]{4,6})\s+file\s+(\S+)", symbols_path.read_text(encoding="utf-8"), re.M))
    names = {name for _, name in places}
    uses = {}
    for source in sources:
        text = source.read_text(encoding="ascii", errors="replace")
        subject = source.relative_to(folder).with_suffix("").as_posix()
        for name, count in Counter(re.findall(r"\b(\w+?)(?:_ADDRESS)?\b", text)).items():
            if name in names:
                uses.setdefault(name, Counter())[subject] += count
    by_address = {address: uses[name].most_common(1)[0][0] for address, name in places if name in uses}

    def subject(address):
        if address in by_address:
            return by_address[address]
        inside = [path for start, path in stretches if start <= address]
        return inside[-1] if inside and address < code_size else None
    return subject


def write_names(folder):
    """names.txt beside the program's data: the address of every name symbols.txt gives (functions, code,
    data, variables), which a piece may give for an address; and functions.txt, the numbers of the functions the
    game calls by number, which a piece gives as name(). The game reads them to read those pieces."""
    from formats import common, links
    lines = ["# NAME ADDRESS: the names a piece of assets/data may give for an address (symbols.txt)"]
    lines += [f"{name} {address:06X}" for name, address in sorted(common._names()["name"].items())]
    # (and the devices, whose places the data holds: each device's number over 16 bits, src/ram.h's enum device)
    places = common.device_places()
    if set(places) & set(common._names()["name"]):
        raise SystemExit("write_names: a device of DEVICES has a name of symbols.txt's")
    lines += [f"{name} {place:06X}" for name, (_start, place) in sorted(places.items())]
    (folder / "names.txt").write_text("\n".join(lines) + "\n", encoding="ascii")
    lines = ["# NAME NUMBER: the game's number (hex) of each function a piece of assets/data may give, name() (asset_links.txt)"]
    lines += [f"{name} {number:X}" for name, number in sorted(links.numbers().items())]
    (folder / "functions.txt").write_text("\n".join(lines) + "\n", encoding="ascii")
    return 2


def walked_records(places, data, start, kept):
    """The records the formats that walk their pieces (tools/formats' program_ formats: the road objects'
    streams, the stages' background objects...) read in them: (address, structure), for the typed pointers'
    walk to follow theirs"""
    from formats import program_walk
    chosen, _, _ = data_formats.load_formats(ROOT / "data_formats.json")
    bounds = sorted({address for address, _ in places} | {begin for begin, _ in kept} | {start + len(data)})
    program_walk.RECORDS.clear()
    for address, name in places:
        kind = chosen.get(name)
        if kind not in data_formats.FORMATS or not kind.startswith("program_"):
            continue
        end = next(bound for bound in bounds if bound > address)
        data_formats.FORMATS[kind][1](data[address - start:end - start])
    return list(program_walk.RECORDS)


def extract(asset, data, region_of):
    path = place(asset["path"])
    kind = asset["type"]
    if kind == "program_data":
        start, end = asset["offset"], asset["offset"] + asset["size"]
        places = data_formats.pieces(ROOT / "symbols.txt", start, end) + rom_tables(start, end)
        # a name inside a table is no piece of its own: the table holds it (the game reads both, and reads the
        # table across it; read_crossings.txt, tools/read_crossings.py, says where the original does)
        crossings = [(int(address, 16), name) for address, name in
                     (line.split() for line in (ROOT / "read_crossings.txt").read_text(encoding="ascii").splitlines()
                      if line and not line.startswith("#"))]
        inner = typed.inner_places(places, crossings)
        places = [place for place in places if place not in inner]
        code = data_formats.v60_code(region_of("program"), ROOT / "symbols.txt", start, end)
        # the chips' mirrors are no data of their own: kept, as the code is
        mirrors = [tuple(int(value, 0) for value in pair) for pair in asset.get("mirrors", [])]
        # what the typed pointers point at, laid out in its piece as its structure, as the code reads it
        segments = typed.pointed_segments(places, data, start, sorted(code + mirrors),
                                          walked_records(places, data, start, sorted(code + mirrors)))
        game_c = sorted(source for source in (ROOT / "src").rglob("*.c")
                        if "sound" not in source.parts and source.name != "table.c")
        files = data_formats.export(data, start, places, ROOT / asset["formats"], path, sorted(code + mirrors),
                                    default_group=subjects_of(places, ROOT / "symbols.txt", game_c, ROOT / "src",
                                                              0x40000),
                                    choose=typed.format_for, segments=segments)
        # the layout says which names are inside another piece, and where
        layout = json.loads((path / "layout.json").read_text(encoding="ascii"))
        layout["inside"] = [{"address": f"{address:06X}", "name": name} for address, name in sorted(inner)]
        (path / "layout.json").write_text(json.dumps(layout, indent=1) + "\n", encoding="ascii")
        return files + write_names(path)
    if kind == "sound_data":
        symbols = ROOT / asset["symbols"]
        places = data_formats.sound_pieces(symbols, asset["size"])
        sound_c = sorted(source for source in (ROOT / "src" / "sound").glob("*.c") if source.name != "tables.c")
        files = data_formats.export(data, asset["offset"], places, ROOT / asset["formats"], path,
                                    sorted(data_formats.z80_code(data, symbols) + data_formats.kept_pieces(
                                        ROOT / asset["formats"], places, asset["size"])),
                                    default_group=subjects_of(places, symbols, sound_c, ROOT / "src" / "sound",
                                                              0xA000))
        # the names the pieces give for places, and their offsets in the chip (the game reads the pieces by them)
        from formats import sound_names
        return files + sound_names.write_names(path)
    if kind == "sprite_records":
        return extract_sprites(asset, data, region_of("program"), path)
    if kind == "pcm_samples":
        return pcm_samples.extract(data, ROOT / asset["layout"], path, asset["rate"])
    if kind == "tilesets":
        return tilesets.extract(asset, data, region_of("program"), path, palette_colors)
    raise SystemExit(f"assets.json: unknown type '{kind}' for {asset['path']}")


def remove(relative_path):
    """An extracted asset, gone: its folder or its file, a picture's or a sound's .json beside it, and the
    folders it leaves empty. Inside assets/ alone, whoever asks."""
    if not inside_assets(relative_path):
        raise SystemExit(f"'{relative_path}' is not inside assets/: nothing removed")
    path = place(relative_path)
    if path.is_dir():
        shutil.rmtree(path)
    elif path.exists():
        path.unlink()
    side = path.with_suffix(".json")
    if path.suffix in (".png", ".wav") and side.exists():
        side.unlink()
    # drop the folders the asset leaves empty, up to assets/
    folder = path.parent
    while folder != ASSETS and ASSETS in folder.parents and folder.is_dir() and not any(folder.iterdir()):
        folder.rmdir()
        folder = folder.parent


def read_state():
    """Manifest version and asset paths of the last extraction"""
    if not STATE.exists():
        return None, []
    lines = STATE.read_text(encoding="utf-8").splitlines()
    return (lines[0].strip(), [line for line in lines[1:] if line]) if lines else (None, [])


def write_state(version, paths):
    STATE.parent.mkdir(parents=True, exist_ok=True)
    STATE.write_text("\n".join([version] + paths) + "\n", encoding="utf-8")


# each takes the asset and the bytes the ROM has where it goes (what the asset leaves out comes from there)
REBUILDERS = {
    "program_data": lambda asset, original: data_formats.build(place(asset["path"]), asset["size"], original),
    "sound_data": lambda asset, original: data_formats.build(place(asset["path"]), asset["size"], original),
    "sprite_records": lambda asset, original: asset_formats.build_sprite_rom(place(asset["path"]), asset["size"]),
    "pcm_samples": lambda asset, original: pcm_samples.build(place(asset["path"]), ROOT / asset["layout"],
                                                             asset["size"]),
    "tilesets": lambda asset, original: tilesets.build(dict(asset, path=str(place(asset["path"])))),
}


def assets_ready(manifest):
    """Whether assets/ holds this manifest's extraction, every asset of it."""
    version, _ = read_state()
    return version == str(manifest["manifest_version"]) and all((place(asset["path"])).exists()
                                                                 for asset in manifest["assets"])


def regions_from_assets(rom, manifest):
    """The board's regions with every asset built from its files over the ROM's bytes (the ROM's stay
    where no asset goes yet, and for what an asset leaves out): {region name: bytes}."""
    regions = {name: bytearray(builder(rom)) for name, builder in REGION_BUILDERS.items()}
    for asset in manifest["assets"]:
        start, end = asset["offset"], asset["offset"] + asset["size"]
        region = regions[asset["region"]]
        region[start:end] = REBUILDERS[asset["type"]](asset, bytes(region[start:end]))
    return {name: bytes(region) for name, region in regions.items()}


def check(manifest, rom):
    """Builds every asset from its extracted files and compares the bytes with the ROM's; then the whole
    set, chip by chip, as the regions built from the assets give it back."""
    regions = {}
    failed = 0
    for asset in manifest["assets"]:
        if asset["region"] not in regions:
            regions[asset["region"]] = REGION_BUILDERS[asset["region"]](rom)
        original = regions[asset["region"]][asset["offset"]:asset["offset"] + asset["size"]]
        built = REBUILDERS[asset["type"]](asset, original)
        if built == original:
            print(f"  {asset['path']}: identical ({len(built)} bytes)")
            continue
        failed += 1
        first = next(index for index, (a, b) in enumerate(zip(built, original)) if a != b)
        print(f"  {asset['path']}: differs from byte {first:#x} of the region")
    covered = Counter()
    for asset in manifest["assets"]:
        covered[asset["region"]] += asset["size"]
    sizes = {name: len(builder(rom)) for name, builder in REGION_BUILDERS.items()}
    print("  the regions the assets cover: " + ", ".join(
        f"{name} {covered[name] * 100 // sizes[name]}%" for name in REGION_BUILDERS))
    chips = orunners_rom.chips_from_regions(regions_from_assets(rom, manifest))
    differ = sorted(name for name in rom if chips[name] != rom[name])
    print(f"  the ROM set from the assets: {len(rom) - len(differ)} of {len(rom)} chips identical"
          + (f"; differ: {', '.join(differ)}" if differ else ""))
    return 1 if failed or differ else 0


def main():
    arguments = sys.argv[1:]
    if "--into" in arguments:
        at = arguments.index("--into")
        if at + 1 >= len(arguments):
            raise SystemExit("--into: no folder given")
        set_folder(arguments[at + 1])
        del arguments[at:at + 2]
    manifest = load_manifest()
    listed = [asset["path"] for asset in manifest["assets"]]
    saved_version, saved_paths = read_state()
    # the state is a file in assets/ that anything may have written: what it lists outside assets/ is never
    # touched, and goes from the state as it is written again
    foreign = [path for path in saved_paths if not inside_assets(path)]
    for path in foreign:
        print(f"  assets/.extracted lists '{path}', which is not inside assets/: left alone")
    saved_paths = [path for path in saved_paths if path not in foreign]
    if "--clean" in arguments:
        for path in dict.fromkeys(listed + saved_paths):
            remove(path)
        STATE.unlink(missing_ok=True)
        INPUTS.unlink(missing_ok=True)
        print("Extracted assets removed")
        return 0

    force = "--force" in arguments
    checking = "--check" in arguments
    only = None
    if "--only" in arguments:
        at = arguments.index("--only")
        if at + 1 >= len(arguments):
            raise SystemExit("--only: no type given")
        only = set(arguments[at + 1].split(","))
        unknown = only - {asset["type"] for asset in manifest["assets"]}
        if unknown:
            raise SystemExit(f"--only: no asset of type {', '.join(sorted(unknown))} in assets.json")
        del arguments[at:at + 2]
        # the other types' assets stay as they are, and so do their files
        manifest["assets"] = [asset for asset in manifest["assets"] if asset["type"] in only]
    arguments = [argument for argument in arguments if argument not in ("--force", "--check")]
    source = Path(arguments[0]) if arguments else ROOT / "rom"
    if checking:
        return check(manifest, orunners_rom.load_set(source))
    version = str(manifest["manifest_version"])
    up_to_date = saved_version == version
    # assets an earlier manifest listed and this one no longer does (with --only, of those types)
    stale = [path for path in saved_paths if path not in listed] if only is None else []
    for path in stale:
        remove(path)
        print(f"  removed {path}")
    recorded = read_inputs()
    todo = [asset for asset in manifest["assets"]
            if force or not up_to_date or not (place(asset["path"])).exists() or out_of_date(asset, recorded)]
    if only is not None:
        # the state keeps every type's paths: these types' as the manifest lists them now
        listed = [path for path in saved_paths if path not in listed] + listed
    if not todo:
        if stale or foreign:
            write_state(version, listed)
        print("Assets are up to date")
        return 0

    rom = orunners_rom.load_set(source)
    regions = {}

    def region_of(name):
        if name not in regions:
            regions[name] = REGION_BUILDERS[name](rom)
        return regions[name]
    files = 0
    for asset in todo:
        # (its record goes first: an extraction cut halfway leaves the asset out of date)
        recorded.pop(asset["path"], None)
        write_inputs(recorded, listed)
        remove(asset["path"])
        data = region_of(asset["region"])[asset["offset"]:asset["offset"] + asset["size"]]
        files += extract_recorded(asset, data, region_of, recorded)
        print(f"  {asset['path']}")
    write_state(version, listed)
    write_inputs(recorded, listed)
    print(f"{len(todo)} assets extracted ({files} files)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
