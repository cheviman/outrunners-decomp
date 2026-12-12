"""
Name:        sound_events.py
Description: writes the sound layer's events of each scenario: what a port's own layer has to play
Version:     0.1.0
Created:     12-12-2026
Modified:    12-12-2026
Author:      Sebastian Toyos

license:BSD-3-Clause

Runs the decompiled game over the scenarios of tests/controls (all of them, or those named) and writes
build/scenarios/NAME/sound_events.txt, a line for each event of runtime/include/sound/layer.h in its order:

    TICK CYCLES FRAME EVENT ARGUMENTS...

the tick it is in (0 before the first), the V70's cycles since that tick started, the frame, the event's name and its
arguments in hexadecimal. A run whose sound the events log changed would not be worth anything: the game's hashes of
every frame are compared with the reference's, as check_scenarios.py does.

Usage: py tools/sound_events.py [NAME ...] [--jobs N]
"""
import argparse
import os
import subprocess
import sys
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT / "build" / "bin" / ("orunners_game_headless" + (".exe" if os.name == "nt" else ""))


def write_events(name):
    """(the scenario's events by name, the problem or None)"""
    out = ROOT / "build" / "scenarios" / name
    log, hashes = out / "sound_events.txt", out / "events_sound_hashes.txt"
    log.unlink(missing_ok=True)
    run = subprocess.run([str(GAME), "--script", str(ROOT / "tests" / "controls" / f"{name}.txt"),
                          "--eeprom", str(out / "events_eeprom.bin"), "--sound-hashes", str(hashes)],
                         env={**os.environ, "ORUNNERS_SOUND_EVENTS": str(log)}, capture_output=True, text=True)
    if run.returncode or not log.exists():
        return Counter(), (run.stderr.strip().splitlines() or ["no events written"])[-1]
    same = hashes.read_text(encoding="ascii").split() == (out / "sound_hashes.txt").read_text(encoding="ascii").split()
    for left in (hashes, out / "events_eeprom.bin"):
        left.unlink(missing_ok=True)
    with log.open(encoding="ascii") as lines:
        return Counter(line.split()[3] for line in lines), None if same else "its sound is not the reference's"


def main():
    parser = argparse.ArgumentParser(description="Writes the sound layer's events of each scenario.")
    parser.add_argument("names", nargs="*", help="scenarios of tests/controls (all of them by default)")
    parser.add_argument("--jobs", type=int, default=4, help="runs at once")
    arguments = parser.parse_args()
    names = arguments.names or sorted(path.stem for path in (ROOT / "tests" / "controls").glob("*.txt"))
    failed = 0
    with ThreadPoolExecutor(max_workers=arguments.jobs) as pool:
        for name, (found, problem) in zip(names, pool.map(write_events, names)):
            failed += problem is not None
            print(f"{name:18} {sum(found.values()):7} events  {problem or 'its sound identical'}", flush=True)
            for event, count in found.most_common():
                print(f"    {event:20} {count:7}")
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
