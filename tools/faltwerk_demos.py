#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Make docs/demos/*.mp3: the firmware (firmware/src/faltwerk.c) played on this computer (tests/host.c), as the FM-1 sends it
over USB, in stereo and with its own effects; only a level and a fade at the end are added. Needs cc and ffmpeg (with libmp3lame).

    python3 tools/faltwerk_demos.py [name ...]
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
OUT, TMP = ROOT / "docs" / "demos", ROOT / "build" / "demos"
PLAY = 12                                       # the PLAY button
CC = {"wave": 15, "timbre": 16, "symm": 17, "modfreq": 18, "fm": 19, "modtimb": 21, "offset": 23, "resp": 24, "reso": 25, "decay": 27,
      "delay": 94, "chorus": 93, "reverb": 91, "drive": 92, "feedback": 76}

FB, DMIX, CMIX, RMIX, DRIVE = 76, 94, 93, 91, 92
T16, T8T, T16D, T8, T8D, T4 = 2, 3, 4, 5, 6, 7     # the delay's TIME
LOUD = -15                                      # LUFS, or as near as a peak of -1 dBFS allows


def drive(db):
    return [(DRIVE, db * 4)]


def chorus(mix, rate=40, depth=64):
    return [(79, rate), (95, depth), (CMIX, mix)]


def delay(time, mix, fb=56, tone=70, ping=1):
    return [(75, time * 16 + 8), (FB, fb), (77, tone), (78, ping * 127), (DMIX, mix)]


def reverb(mix, size=70, damp=51):
    return [(12, size), (13, damp), (RMIX, mix)]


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

    def kit(self, n, fx=()):                    # PRESETS, a detent at a time, and its effects
        for i in range(abs(n - self.slot)):
            self.add(self.t - 70 + i, f"enc 6 {1 if n > self.slot else -1}")
            for cc, v in fx:                    # (a kit comes with its effects off: the MIXes up again at each kit passed,
                if cc in (DMIX, CMIX, RMIX):    #  so the echoes of the last one ring on)
                    self.add(self.t - 70 + i, f"midi 0xB0 {cc} {v}")
        self.slot = n
        return self.fx(fx, -5)

    def fx(self, fx, ms=0):
        for cc, v in fx:
            self.add(self.t + ms, f"midi 0xB0 {cc} {v}")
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


def tour(kits, secs, bpm=110):                  # kits: {kit: effects}
    d = Demo().tempo(bpm).wait(0.1)
    for i, (k, fx) in enumerate(kits.items()):
        d.kit(k, fx)
        if not i:
            d.play()
        d.wait(secs)
    return d.play()                             # (stop: the echoes ring out)


LEAD = [(57, 1, 100), (60, 1, 90), (64, 1.5, 120), (62, .5, 80), (60, 1, 100), (55, 1, 90), (57, 2, 120),
        (69, 1, 110), (67, .5, 90), (64, .5, 90), (67, 1.5, 120), (60, .5, 80), (62, 1, 100), (59, 1, 90), (57, 3, 120)]
DEMOS = {
    "01-bongo": Demo().fx(delay(T8D, 0, 60) + reverb(0, 80)).play().wait(4).turn("timbre", 20, 90, 4).turn("reverb", 0, 64, 2).wait(4)
        .turn("resp", 40, 92, 4).turn("delay", 0, 56, 2).wait(5).turn("timbre", 90, 10, 3).wait(4).play(),
    "02-wavefolder": Demo().tempo(120).kit(26, drive(8) + delay(T8D, 52, 62, 74) + reverb(44, 76)).play().wait(3).turn("timbre", 30, 110, 5).wait(5)
        .turn("symm", 64, 110, 3).wait(3).turn("symm", 110, 64, 2).turn("timbre", 110, 20, 4).wait(5).play(),
    "03-lead": Demo().tempo(143).wait(.1).kit(48, chorus(70) + delay(T8D, 48, 54) + reverb(48, 90)).keys(LEAD, .42),
    "04-bells": tour({4: delay(T8D, 40) + reverb(46, 96, 35), 42: chorus(60) + reverb(50, 104, 40), 45: delay(T8T, 46, 60) + reverb(42, 90),
                      39: delay(T4, 40, 50) + reverb(50, 100, 30)}, 5),
    "05-drums": tour({9: drive(8) + reverb(44, 40, 70), 11: reverb(66, 70), 15: delay(T8D, 54), 20: reverb(74, 90, 40), 22: delay(T16D, 56, 60) + reverb(44),
                      18: delay(T8T, 50, 50, 90) + reverb(40, 50), 24: delay(T8D, 56, 64) + reverb(56, 84)}, 3.2, 116),
    "06-bass": tour({3: drive(8) + reverb(30, 50), 28: chorus(80), 27: delay(T8D, 46, 50, 56), 30: drive(12) + chorus(60), 31: delay(T8, 46) + reverb(44, 70)}, 4, 112),
    "07-plucks": tour({33: delay(T8D, 54, 60) + reverb(42), 34: reverb(74, 84), 36: chorus(80) + delay(T8, 56, 60), 38: delay(T16D, 52) + reverb(68, 96),
                       40: delay(T8D, 58, 60) + reverb(60, 88)}, 4, 104),
    "08-self-playing": Demo().wait(.1).kit(57, delay(T8D, 58, 66) + reverb(66, 96)).play().wait(20).play(),
    "09-drone": Demo().tempo(80).wait(.1).kit(53, chorus(80, 30, 84) + reverb(58, 110, 45)).play().turn("timbre", 60, 110, 8, 3)
        .turn("symm", 64, 100, 6, 10).wait(20).play(),
    "10-effects": tour({59: delay(T16D, 54, 62) + reverb(74, 100, 30), 60: delay(T8D, 50) + reverb(76, 104, 30), 61: delay(T8T, 60, 70),
                        63: chorus(90, 60) + reverb(50), 64: delay(T8D, 54, 68) + reverb(64, 96)}, 3.6),
    # one kit, one effect after the other, then all four; the pulser rests a moment for the echoes and the hall
    "11-effects-tour": Demo().tempo(104).wait(.1).kit(36).play().wait(4.6).fx(drive(16)).wait(4.6).fx(drive(0) + chorus(110, 45, 80)).wait(4.6)
        .fx(chorus(0) + delay(T8D, 54, 60)).wait(3.4).play().wait(1.2).play().fx(delay(T8D, 0, 60) + reverb(64, 96, 40)).wait(3.4).play().wait(1.2).play()
        .fx(drive(9) + chorus(80) + delay(T8D, 42, 56) + reverb(48, 90, 45)).wait(6.9).play(),
}


def levels(cut):
    """the loudness (LUFS) and the peak (dBFS) of an ffmpeg input"""
    r = subprocess.run(["ffmpeg", "-hide_banner", *cut, "-af", "volumedetect,ebur128", "-f", "null", "-"], capture_output=True, text=True, check=True)
    return float(r.stderr.rsplit("I:", 1)[1].split("LUFS")[0]), float(r.stderr.split("max_volume: ")[1].split(" dB")[0])


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    TMP.mkdir(parents=True, exist_ok=True)
    exe = TMP / "faltwerk"
    subprocess.run(["cc", "-O2", "-w", "-DDINGHY_HOST", "-Ifirmware/hal", "-Ifirmware/src", "-Ifirmware/gen", "-o", exe,
                    "firmware/src/faltwerk.c"], cwd=ROOT, check=True)
    for name in sys.argv[1:] or DEMOS:
        d, script, end = DEMOS[name], TMP / f"{name}.txt", DEMOS[name].t + 3000
        script.write_text("".join(f"{t} {w}\n" for t, _, w in sorted(d.ev)) + f"{int(end)} end\n")
        subprocess.run([exe, TMP / name, script], check=True, stdout=subprocess.DEVNULL)
        lufs, peak = levels(["-i", str(TMP / f"{name}.wav")])
        gain = min(-1 - peak, LOUD - lufs)
        subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", TMP / f"{name}.wav", "-af",
                        f"volume={gain}dB,afade=t=out:st={end / 1000 - 2.5:.2f}:d=2.5", "-map_metadata", "-1",
                        "-c:a", "libmp3lame", "-b:a", "192k", OUT / f"{name}.mp3"], check=True)
        print(OUT / f"{name}.mp3", f"{end / 1000:.1f} s, {lufs} LUFS, peak {peak} dB, {gain:+.1f} dB")


main()
