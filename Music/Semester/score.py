"""The Last Bell, a one-minute 120 bpm cue for the v1.4 gameplay edit.

All of the instruments below are synthesized. The first 17 bars use a
keyboard trio, the sandbox switches to a broken beat, and the four friends
share the last cadence. The game supplies its own unmodified effects.
"""

import math

import numpy as np
from scipy.signal import butter, sosfilt

RATE = 48000
BEAT = 0.5
# Root, compact voicing (C4 is 60). The high two notes double as the bell.
VOICES = {
    "F": (41, (57, 60, 64, 67)),
    "G": (43, (55, 59, 64, 69)),
    "E": (40, (55, 59, 62, 67)),
    "A": (33, (55, 60, 64, 71)),
    "D": (38, (53, 57, 60, 64)),
    "C": (36, (55, 59, 64, 67)),
    "B": (35, (56, 59, 62, 65)),
}
PROGRESSION = "FGEADGCAFGEADGFGC" + "AFAEDGABEAFG" + "C"
PHRASES = (
    ((0, 76, 0.9), (1.5, 72, 0.4), (2, 74, 0.5), (2.75, 76, 1.1)),
    ((0.5, 79, 0.9), (1.5, 76, 0.6), (2.5, 74, 1.2)),
    ((0, 71, 0.8), (1, 74, 0.6), (1.75, 76, 0.5), (2.5, 79, 1.0)),
    ((0, 76, 1.25), (2.5, 72, 0.42), (3, 71, 0.8)),
)


def hz(note):
    return 440 * 2 ** ((note - 69) / 12)


def synth():
    rng = np.random.default_rng(219140)
    stem = np.zeros((RATE * 60, 2), np.float64)
    if len(PROGRESSION) != 30:
        raise ValueError("Expected thirty bars")

    def time(seconds):
        return np.arange(round(RATE * seconds)) / RATE

    def play(at, wave, gain, pan=0):
        i = round(at * RATE)
        size = min(len(wave), len(stem) - i)
        if size <= 0:
            return
        angle = (1 + pan) * math.pi / 4
        stem[i : i + size] += gain * wave[:size, None] * np.array([math.cos(angle), math.sin(angle)])

    def note(at, pitch, length, gain, pan, sound="keys"):
        t = time(length + 0.12)
        phase = math.tau * hz(pitch) * t
        attack = 0.005
        if sound == "bass":
            wave = np.tanh(1.12 * np.sin(phase) + 0.32 * np.sin(2 * phase)) * np.exp(-2.8 * t)
        elif sound == "bell":
            wave = np.sin(phase + 0.46 * np.sin(phase * 2.005) * np.exp(-8 * t))
            wave += 0.24 * np.sin(2 * phase) + 0.07 * np.sin(3.01 * phase)
            wave *= np.exp(-3.8 * t)
        else:
            wave = np.sin(phase + 0.46 * np.sin(phase) * np.exp(-6 * t)) + 0.28 * np.sin(1.002 * phase)
            wave *= np.exp(-3.1 * t)
            attack = 0.012
        env = np.minimum(t / attack, 1) * np.clip((length + 0.12 - t) / 0.12, 0, 1) ** 2
        play(at, wave * env, gain, pan)

    def noise(length, lo, hi):
        spec = butter(2, [lo, hi], fs=RATE, btype="band", output="sos")
        return sosfilt(spec, rng.normal(size=round(length * RATE)))

    t = time(0.46)
    kick = np.sin(math.tau * (52 * t + 2.8 * (1 - np.exp(-41 * t)))) * np.exp(-14 * t)
    t = time(0.23)
    rim = 0.45 * np.sin(189 * math.tau * t) * np.exp(-34 * t)
    rim += noise(0.23, 1400, 8600) * np.exp(-23 * t)
    ts = time(0.16)
    for bar, chord in enumerate(PROGRESSION):
        at = 2 * bar
        heavy = 17 <= bar < 29
        root, keys = VOICES[chord]
        if bar in (0, 16, 29):
            rhythm = ((0, 1.75, 1),)
        elif heavy:
            rhythm = ((0, 0.44, 1), (1.75, 0.28, 0.68), (3, 0.40, 0.85))
        else:
            rhythm = ((0, 0.61, 1), (1.52, 0.42, 0.84), (2.5, 0.45, 0.75))
        for beat, duration, velocity in rhythm:
            for j, pitch in enumerate(keys):
                note(at + BEAT * beat + 0.012 * j, pitch, duration, 0.097 * velocity, (j - 1.5) * 0.36)
        note(at, root, 0.84, 0.226, 0.0, "bass")
        if bar == 29:
            for j, p in enumerate((72, 76, 79, 83, 84)):
                note(at + j * 0.081, p, 1.39, 0.091, 0.22 * (j - 2), "bell")
            break
        if bar not in (0, 16):
            note(at + 1, root + 7, 0.31, 0.123, 0, "bass")
            note(at + 1.52, root + 12, 0.33, 0.132, 0, "bass")
        if bar < 4 or 8 <= bar < 12 or 25 <= bar < 29:
            for beat, pitch, dur in PHRASES[bar % 4]:
                note(at + beat * BEAT, pitch, dur * BEAT, 0.126, 0.14, "bell")
                note(at + (beat + 0.75) * BEAT, pitch, dur * BEAT, 0.027, -0.53, "bell")
        elif bar in (6, 12, 16, 17, 20, 22):
            note(at, keys[1] + 12, 0.9, 0.093, -0.25, "bell")
            note(at + BEAT * 0.5, keys[2] + 12, 1.13, 0.10, 0.29, "bell")

        if bar in (0, 16):
            continue
        for beat in (0, 1.5, 2.75, 3.5) if heavy else (0, 2.5):
            play(at + BEAT * beat, kick, 0.37 if heavy else 0.29)
        for beat in (2,) if heavy else (1, 3):
            play(at + BEAT * beat + 0.008, rim, 0.21, -0.11)
            play(at + BEAT * beat + 0.025, rim, 0.09, 0.35)
        for tick in range(8):
            offset = tick * 0.25 + (0.012 if tick % 2 else 0)
            hat = noise(0.16, 6100, 13700) * np.exp(-(34 if tick % 2 else 61) * ts)
            play(at + offset, hat, 0.064 if tick % 2 else 0.037, 0.32 if tick % 2 else -0.4)
    for boundary in (2, 6.5, 12, 15.25, 21.25, 27.75, 33.25, 44, 49.5, 53, 58):
        t = time(0.42)
        sweep = np.sin(t / 0.42 * math.pi) ** 2 * noise(0.42, 740, 6800)
        play(boundary - 0.32, sweep, 0.067, -0.32)
        play(boundary - 0.29, sweep, 0.067, 0.35)
    for delay, gain in ((0.087, 0.103), (0.192, 0.062), (0.31, 0.048)):
        size = round(delay * RATE)
        stem[size:] += stem[:-size, ::-1] * gain
    stem[-RATE:] *= np.linspace(1, 0, RATE)[:, None]
    return stem
