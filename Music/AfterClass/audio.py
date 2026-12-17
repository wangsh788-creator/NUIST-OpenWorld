"""Overlay the native game take and the new score without stretching either."""

import json
from pathlib import Path

import numpy as np
import trailer_mix as mx
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[2]


def mix(dest, FF, recording, shots):
    SR = 48000
    master = mx.audio(dest / "score.wav")
    game = mx.lift_events(mx.audio(recording))
    amb = np.zeros_like(master)

    def ramp(x, n):
        n = min(n, len(x) // 2)
        a = np.sin(np.linspace(0, np.pi / 2, n)) ** 2
        x[:n] *= a[:, None]
        x[-n:] *= a[::-1, None]
        return x

    def at(t, clip, gain=1):
        i = round(t * SR)
        amb[i : i + len(clip)] += clip * gain

    for shot in shots:
        i, n, first = shot.start, shot.count, shot.sound
        if first is not None:
            x = game[first * 1600 : (first + n) * 1600].copy()
            g = 2.8 if 20 <= i / 30 < 28 else 1.9
            at(i / 30, ramp(x, 1600), g)

    # Station PA, shutter and room tone are separate effects from the game.
    def fx(name, a, b):
        x = mx.audio(ROOT / f"Play/sound/{name}.wav")
        return x[round(a * SR) : round(b * SR)]

    at(0, ramp(fx("next", 0, 0.698), 650), 0.48)
    at(0.59, ramp(fx("next", 3.03, 6.15), 1100), 0.48)
    at(0.64, ramp(fx("next", 3.03, 6.15), 1100), 0.035)
    at(0, ramp(fx("train", 1, 3.17), 6700), 0.25)
    at(39.64, ramp(fx("shutter", 0, 0.38), 125), 0.42)
    for t in (7, 15, 29, 36):
        x = ramp(fx("campus", 0, 6.4), 40000)
        at(t, x, 0.24)
    print(
        "Score",
        np.max(abs(master)),
        np.sqrt((master**2).mean()),
        "game",
        np.max(abs(amb)),
        np.sqrt((amb**2).mean()),
    )
    # Duck the score around the fare, sprint, kick, basket and shutter.
    for t in (4.17, 20.36, 22.5, 26.93, 39.64):
        j = int((t - 0.06) * SR)
        m = int(0.48 * SR)
        master[j : j + m] *= (1 - 0.32 * np.sin(np.linspace(0, np.pi, m)) ** 0.62)[:, None]
    x = master + amb
    x[-36000:] *= np.linspace(1, 0, 36000)[:, None]
    pre = mx.loudness(x, str(FF))
    x = mx.limit(x * mx.amp(-15.1 - pre["i"]))
    final = mx.loudness(x, str(FF))
    print(pre, final)
    wavfile.write(dest / "master.wav", SR, x.astype("f4"))
    (dest / "master.json").write_text(json.dumps(final))
