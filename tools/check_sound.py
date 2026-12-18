"""
Name:        check_sound.py
Description: the game's sound against the original's, in two links: the sound program's C with the original's time in it
             is the reference's sound, sample for sample; and the game's own (no time, no chips) is what that C plays at
             the game's rates
Version:     0.1.0
Created:     12-12-2026
Modified:    12-12-2026
Author:      Sebastian Toyos

license:BSD-3-Clause

For each scenario of tests/controls, with the reference's hashes in build/scenarios/NAME (tools/check_scenarios.py):
    1. orunners_sound_reference (tools/sound_reference: the chips) at the original's cycles: its sound and its state, every
       frame, are the reference's (sound_hashes.txt);
    2. the same executable at the game's rates (ORUNNERS_SOUND_RATE=fixed) and the game (orunners_game_headless: its
       sampler): the same samples and the same events, every one at the same time.
The program's C with its time has to be in build/sound_timed (py tools/decompile_sound.py --timed --out
build/sound_timed) when the executables are built.

The game's own state is compared in both steps too: the test mode's RAM test leaves a copy of the sound program's RAM in
the sprite RAM, whose counters are where the sound's rate has them, so there the game's state is not the original's but
what that C gives at the game's rates.

Usage: py tools/check_sound.py [NAME ...] [--jobs N]
"""
import argparse
import os
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

sys.path[:0] = [str(Path(__file__).resolve().parent / "core"), str(Path(__file__).resolve().parent)]
import game_profile  # noqa: E402

ROOT = Path(__file__).resolve().parents[1]
EXE = ".exe" if os.name == "nt" else ""
GAME = ROOT / "build" / "bin" / f"orunners_game_headless{EXE}"
REFERENCE = ROOT / "build" / "bin" / f"orunners_sound_reference{EXE}"
TIME_EVENTS = {"sound_layer_open", "sound_tick_start"}    # the original's alone (game_profile.SOUND_TIME_EVENTS)
# (step 9, p9) the game's state is compared with the reference tools/state_references.py made from the game's own
# state (game_profile.STATE_REFERENCE), whole; without one, with MAME's (hashes.txt) up to the board's test
STATE_REFERENCE = getattr(game_profile, "STATE_REFERENCE", None)


def lines_of(path):
    return [line.split() for line in path.read_text(encoding="ascii").splitlines()]


def run(executable, name, folder, rate=None):
    """(the sound's and its state's hashes by frame, the game's state's, the events), or the run's problem."""
    hashes, state, log = folder / "hashes.txt", folder / "state.txt", folder / "events.txt"
    environment = {**os.environ, "ORUNNERS_SOUND_EVENTS": str(log)}
    if rate:
        environment["ORUNNERS_SOUND_RATE"] = rate
    done = subprocess.run([str(executable), "--script", str(ROOT / "tests" / "controls" / f"{name}.txt"), "--eeprom",
                           str(folder / "eeprom.bin"), "--sound-hashes", str(hashes), "--hashes", str(state)], env=environment, cwd=ROOT,
                          capture_output=True, text=True)
    if done.returncode or not hashes.exists():
        raise RuntimeError(f"{executable.name}: {(done.stderr.strip().splitlines() or ['it stopped'])[-1]}")
    events = []
    with log.open(encoding="ascii") as lines:
        for line in lines:
            parts = line.split()
            if parts[1] not in TIME_EVENTS:
                events.append(parts)
    return lines_of(hashes), lines_of(state), events


def difference(one, other, what):
    """Where two lists part, or None."""
    for index, (left, right) in enumerate(zip(one, other)):
        if left != right:
            return f"{what} {index}: {' '.join(left)} / {' '.join(right)}"
    return None if len(one) == len(other) else f"{len(one)} {what}s / {len(other)}"


def state_until(name, one, other):
    """The two lists of the state's hashes up to the scenario's frame of the board's test, when both run whole."""
    until = None if STATE_REFERENCE else game_profile.BOARD_TEST_FRAMES.get(name)
    return (one, other) if until is None or len(one) != len(other) else (one[:until], other[:until])


def check(name):
    with tempfile.TemporaryDirectory(prefix=f"sound_{name}_") as folder:
        folder = Path(folder)
        try:
            exact, exact_state, _ = run(REFERENCE, name, folder)
            stored = ROOT / "build" / "scenarios" / name
            # (the state up to the board's test of its chips, game_profile.BOARD_TEST_FRAMES, against MAME's: the
            # game has its own; whole against the game's own references)
            problem = difference(lines_of(stored / "sound_hashes.txt"), exact, "frame") \
                or difference(*state_until(name, lines_of(stored / (STATE_REFERENCE or "hashes.txt")), exact_state),
                              "the game's state, frame")
            if problem:
                return f"not the reference's at its cycles, {problem}"
            fixed, fixed_state, fixed_events = run(REFERENCE, name, folder, "fixed")
            game, game_state, game_events = run(GAME, name, folder)
        except (RuntimeError, OSError) as error:
            return str(error)
    fixed = [line[:2] for line in fixed]    # (the program's state is in each one's own layout: the sound alone)
    problem = difference(fixed_events, game_events, "event") or difference(fixed, game, "frame") \
        or difference(fixed_state, game_state, "the game's state, frame")
    return f"the game's is not the chips' at its rates, {problem}" if problem else (len(game), len(game_events))


def main():
    parser = argparse.ArgumentParser(description="Checks the game's sound against the original's.")
    parser.add_argument("names", nargs="*", help="scenarios of tests/controls (all of them by default)")
    parser.add_argument("--jobs", type=int, default=4, help="scenarios at once")
    arguments = parser.parse_args()
    names = arguments.names or sorted(path.stem for path in (ROOT / "tests" / "controls").glob("*.txt"))
    failed = 0
    with ThreadPoolExecutor(max_workers=arguments.jobs) as pool:
        for name, found in zip(names, pool.map(check, names)):
            failed += isinstance(found, str)
            print(f"{name:18} {found}" if isinstance(found, str) else
                  f"{name:18} identical: {found[0]} frames, {found[1]} events", flush=True)
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
