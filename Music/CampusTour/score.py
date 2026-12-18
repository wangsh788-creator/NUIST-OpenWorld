"""Original instrumental for the two-minute walk. No samples or network."""

import math
import wave
from pathlib import Path

import numpy as np
from scipy.signal import butter, sosfilt

RATE = 48000
# Chapter boundaries are cuts in a 30 fps gameplay take. Vary the tempo a
# little to put the first kick of each part on the corresponding cut.
BARS = (11, 3, 16, 10, 9, 6, 13)
CHORDS = {
    "D": (38, (54, 57, 61, 64)),
    "E": (40, (55, 59, 62, 66)),
    "F": (42, (54, 57, 61, 64)),
    "G": (43, (55, 59, 62, 66)),
    "A": (45, (55, 59, 62, 64)),
    "B": (35, (54, 57, 62, 66)),
    "C": (36, (55, 59, 62, 64)),
}
HARMONY = (
    "DGAGAFBGEEA",
    "BGF",
    "GDFAEABAGDFBEAAG",
    "DEGBGABFEA",
    "BGDAEGFBA",
    "BFBGEE",
    "BGADEAFBGAGDD",
)
THEME = (
    ((0, 69, 0.8), (1.5, 73, 0.38), (2, 76, 1.3), (3.5, 74, 0.47)),
    ((0, 71, 1.1), (1.5, 69, 0.58), (2.5, 66, 0.7)),
    ((0.5, 69, 0.5), (1, 74, 0.6), (2, 78, 0.58), (2.75, 76, 0.3), (3.25, 73, 0.5)),
    ((0, 71, 0.86), (1.5, 69, 1.7)),
)


def freq(midi):
    return 440 * 2 ** ((midi - 69) / 12)


def score(lengths, file):
    rng = np.random.default_rng(219)
    total = sum(lengths) * 1600
    mix = np.zeros((total, 2), np.float32)
    source = np.zeros_like(mix)
    phase = np.arange(3 * RATE, dtype=float) / RATE

    def lay(when, tone, level, pan=0.0, send=0.0):
        start = max(0, round(when * RATE))
        stop = min(start + len(tone), total)
        if stop <= start:
            return
        gains = np.sqrt([1 - pan, 1 + pan]) * level
        data = tone[: stop - start, None] * gains
        mix[start:stop] += data
        if send:
            source[start:stop] += send * data

    def play(when, midi, sustain, level, kind, pan=0.0):
        t = phase[: round((sustain + 0.57) * RATE)]
        p = math.tau * t * freq(midi)
        if kind == "bass":
            signal = (0.94 * np.sin(p) + 0.24 * np.sin(2 * p) + 0.11 * np.sin(3 * p)) * np.exp(-2.2 * t)
            release = 30.0
        elif kind == "bell":
            ring = 1.12 * np.exp(-8 * t) * np.sin(2.005 * p)
            signal = (np.sin(p + ring) + 0.28 * np.sin(p * 1.996)) * np.exp(-3.1 * t)
            release = 7.0
        elif kind == "pluck":
            signal = (
                np.sin(p) + 0.48 * np.sin(2 * p) + 0.22 * np.sin(3 * p) + 0.16 * np.sin(4 * p)
            ) * np.exp(-9 * t)
            release = 17.0
        else:
            ring = 0.43 * np.sin(2 * p) * np.exp(-4 * t)
            signal = (0.67 * np.sin(p + ring) + 0.33 * np.sin(p * 1.002)) * np.exp(-1.48 * t)
            release = 11.0
        signal *= (1 - np.exp(-t * 285)) * np.exp(-release * np.maximum(t - sustain, 0))
        lay(when, signal, level, pan, 0.0 if kind == "bass" else 0.34)

    t = phase[: int(0.52 * RATE)]
    kick = (
        np.sin(math.tau * (49 * t + 2.9 * (1 - np.exp(-45 * t))))
        * np.exp(-11 * t)
        * (1 - np.exp(-t * 960))
    )
    hat = sosfilt(butter(2, 8100, "highpass", fs=RATE, output="sos"), rng.normal(size=len(t)))
    rim = sosfilt(butter(2, [1150, 5600], "bandpass", fs=RATE, output="sos"), rng.normal(size=len(t)))
    clap = rim * np.exp(-26 * t) + 0.41 * np.sin(2 * math.pi * 192 * t) * np.exp(-22 * t)
    cursor = 0.0
    for part, (frames, bars, changes) in enumerate(zip(lengths, BARS, HARMONY, strict=True)):
        if len(changes) != bars:
            raise ValueError("Chord count does not match the film")
        pulse = frames / (30 * 4 * bars)
        for bar, chord in enumerate(changes):
            root, harmony = CHORDS[chord]
            base = cursor + bar * 4 * pulse
            quiet = (part == 0 and bar < 2) or (part == 2 and bar < 4)
            ending = part == 6 and bar >= 11
            tense = part in (1, 5)
            dance = part in (3, 4, 6)
            accents = (0, 2.5) if quiet or ending else (0, 1.5, 3) if dance else (0, 2.5)
            if ending and bar == 12:
                accents = (0,)
            for k in accents:
                for i, note in enumerate(harmony):
                    play(
                        base + k * pulse + i * 0.008,
                        note,
                        (0.54 if dance else 1.15) * pulse,
                        (0.037 if k == 0 else 0.026) * rng.uniform(0.89, 1.07),
                        "keys",
                        -0.44 + i * 0.27,
                    )
            if not ending:
                for k in (0, 2.5) if quiet else (0, 1.75, 2.5, 3.5):
                    pitch = root + (7 if k == 3.5 else 12 if k == 1.75 else 0)
                    play(
                        base + k * pulse,
                        pitch,
                        pulse * (1.26 if k == 0 else 0.46),
                        0.119 if k == 0 else 0.082,
                        "bass",
                    )
            if not quiet and not ending:
                for k in (0, 1.5, 2, 3.5) if dance else (0, 2.5):
                    lay(base + k * pulse, kick, 0.185 if k == 0 else 0.135)
                for k in (1, 3):
                    lay(base + k * pulse + 0.011, clap, 0.083, -0.08, 0.29)
                    lay(base + k * pulse + 0.018, clap, 0.048, 0.18, 0.1)
                for k in range(8):
                    off = k % 2
                    release = 22 if k == 7 and bar % 4 == 3 else 65
                    lay(
                        base + 0.5 * k * pulse + 0.018 * off,
                        hat * np.exp(-release * t),
                        (0.035 if off else 0.02) * rng.uniform(0.78, 1.09),
                        0.42 - 0.76 * off,
                    )
            if tense or (dance and bar % 4 >= 2):
                for index, k in enumerate((0.5, 1.25, 1.75, 2.5, 3.25)):
                    pitch = harmony[(index + bar) % 4] + (12 if not tense else 0)
                    play(base + k * pulse, pitch, 0.18, 0.037, "pluck", 0.4 if index % 2 else -0.48)
            if not tense and not ending and (bar % 8 < 4 or part == 6 and bar >= 7):
                for k, note, duration in THEME[bar % 4]:
                    play(base + k * pulse + 0.012, note, duration * pulse, 0.048, "bell", 0.16)
            if ending:
                for i, note in enumerate((66, 69, 73, 76) if bar == 11 else (74,)):
                    play(base + i * 0.18, note, 0.84, 0.047, "bell", 0.16)
        cursor += frames / 30

    for delay, strength in ((0.051, 0.34), (0.103, 0.21), (0.195, 0.24), (0.362, 0.32), (0.711, 0.18)):
        samples = round(RATE * delay)
        mix[samples:] += strength * source[:-samples, ::-1]
    mix = sosfilt(butter(2, 34, "highpass", fs=RATE, output="sos"), mix, axis=0)
    mix = np.tanh(mix * 1.75)
    mix[-RATE:] *= np.linspace(1, 0, RATE)[:, None]
    mix[:1200] *= np.linspace(0, 1, 1200)[:, None]
    gain = 0.075 / np.sqrt(np.mean(mix * mix))
    with wave.open(str(Path(file)), "wb") as output:
        output.setparams((2, 2, RATE, 0, "NONE", "not compressed"))
        output.writeframes((np.clip(mix * gain, -0.98, 0.98) * 32767).astype("<i2").tobytes())
