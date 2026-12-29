#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make docs/demos/*.mp3: the firmware (firmware/src/faltwerk.c) played on this computer (tests/host.c), as the FM-1 sends it
over USB. No effects, only a level and a fade at the end. Needs cc and ffmpeg (with libmp3lame).

    python3 tools/faltwerk_demos.py [name ...]
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT, TMP = ROOT / "docs" / "demos", ROOT / "build" / "demos"
PLAY = 12                                       # the PLAY button
CC = {"wave": 15, "timbre": 16, "symm": 17, "modfreq": 18, "fm": 19, "modtimb": 21, "offset": 23, "resp": 24, "reso": 25, "decay": 27}


class Demo:
    def __init__(self):
        self.ev, self.slot, self.t = [], 1, 100

    def add(self, t, what):
        self.ev.append((int(t), len(self.ev), what))

    def tempo(self, bpm):                       # (GLOBAL, KNOB 3, a detent at a time, from the 110 at power-on)
        self.add(self.t, "btn 7")
        for i in range(abs(bpm - 110)):
            self.add(self.t + 5 + 3 * i, f"enc 4 {1 if bpm > 110 else -1}")
        self.t += 20 + 3 * abs(bpm - 110)
        return self

    def kit(self, n):                           # PRESETS, a detent at a time
        for i in range(abs(n - self.slot)):
            self.add(self.t - 70 + i, f"enc 6 {1 if n > self.slot else -1}")
        self.slot = n
        return self

    def play(self):
        self.add(self.t, f"btn {PLAY}")
        return self

    def turn(self, what, a, b, secs, wait=0.0):   # a control from a to b in this time, from here on
        t0, n = self.t + wait * 1000, max(1, abs(b - a))
        for i in range(n + 1):
            self.add(t0 + secs * 1000 * i / n, f"midi 0xB0 {CC[what]} {a + (b - a) * i // n}")
        return self

    def keys(self, notes, beat):                # (note, beats, velocity) one after the other; None = a rest
        for note, beats, vel in notes:
            if note is not None:
                self.add(self.t, f"midi 0x90 {note} {vel}")
                self.add(self.t + beats * beat * 900, f"midi 0x80 {note} 0")
            self.t += beats * beat * 1000
        return self

    def wait(self, secs):
        self.t += secs * 1000
        return self


def tour(kits, secs, bpm=110):
    d = Demo().tempo(bpm).wait(0.1).kit(kits[0]).play().wait(secs)
    for k in kits[1:]:
        d.kit(k).wait(secs)
    return d


LEAD = [(57, 1, 100), (60, 1, 90), (64, 1.5, 120), (62, .5, 80), (60, 1, 100), (55, 1, 90), (57, 2, 120),
        (69, 1, 110), (67, .5, 90), (64, .5, 90), (67, 1.5, 120), (60, .5, 80), (62, 1, 100), (59, 1, 90), (57, 3, 120)]
DEMOS = {
    "01-bongo": Demo().play().wait(4).turn("timbre", 20, 90, 4).wait(4).turn("resp", 40, 92, 4).wait(5).turn("timbre", 90, 10, 3).wait(4),
    "02-wavefolder": Demo().tempo(120).kit(26).play().wait(3).turn("timbre", 30, 110, 5).wait(5).turn("symm", 64, 110, 3).wait(3)
        .turn("symm", 110, 64, 2).turn("timbre", 110, 20, 4).wait(5),
    "03-lead": Demo().wait(.1).kit(48).keys(LEAD, .42),
    "04-bells": tour([4, 42, 45, 39], 5),
    "05-drums": tour([9, 11, 15, 20, 22, 18, 24], 3.2, 116),
    "06-bass": tour([3, 28, 27, 30, 31], 4, 112),
    "07-plucks": tour([33, 34, 36, 38, 40], 4, 104),
    "08-self-playing": Demo().wait(.1).kit(57).play().wait(20),
    "09-drone": Demo().tempo(80).wait(.1).kit(53).play().turn("timbre", 60, 110, 8, 3).turn("symm", 64, 100, 6, 10).wait(20),
    "10-effects": tour([59, 60, 61, 63, 64], 3.6),
}


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    TMP.mkdir(parents=True, exist_ok=True)
    exe = TMP / "faltwerk"
    subprocess.run(["cc", "-O2", "-w", "-DDINGHY_HOST", "-Ifirmware/hal", "-Ifirmware/src", "-Ifirmware/gen", "-o", exe,
                    "firmware/src/faltwerk.c"], cwd=ROOT, check=True)
    for name in sys.argv[1:] or DEMOS:
        d, script, end = DEMOS[name], TMP / f"{name}.txt", DEMOS[name].t + 600
        script.write_text("".join(f"{t} {w}\n" for t, _, w in sorted(d.ev)) + f"{int(end)} end\n")
        subprocess.run([exe, TMP / name, script], check=True, stdout=subprocess.DEVNULL)
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", TMP / f"{name}.wav", "-af",
                        f"volume=2.5dB,alimiter=limit=0.95:level=0,afade=t=out:st={end / 1000 - 1.2:.2f}:d=1.2", "-map_metadata", "-1",
                        "-c:a", "libmp3lame", "-b:a", "160k", OUT / f"{name}.mp3"], check=True)
        print(OUT / f"{name}.mp3", f"{end / 1000:.1f} s")


main()
