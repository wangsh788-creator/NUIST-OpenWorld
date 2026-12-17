"""Original field audio, game effects, ambient bridges and the shutter cut."""

import json
from pathlib import Path

import numpy as np
import trailer_mix as mx
from acoustics import bandnoise, curve, smooth, times
from scipy.io import wavfile
from scipy.signal import resample_poly

ROOT = Path(__file__).resolve().parents[2]
SR = 48000
FRAME = 1600


def mix(dest, shots, sources, ff):
    rng = np.random.default_rng(713)
    music = mx.audio(dest / "score.wav")
    game = mx.lift_events(mx.audio(sources["A"] / "mix.wav"))
    bus = np.zeros_like(music)

    def at(t, x, g=1.0, fade=0.01, pan=0):
        i = round(t * SR)
        x = x.copy()[: len(bus) - i]
        if x.ndim == 1:
            x = x[:, None]
        if not len(x):
            return
        n = min(round(SR * fade), len(x) // 2)
        if n:
            contour = np.sin(np.linspace(0, np.pi / 2, n)) ** 2
            x[:n] *= contour[:, None]
            x[-n:] *= contour[::-1, None]
        bus[i : i + len(x)] += x * g * np.array([1 - pan, 1 + pan])

    def fx(name):
        return mx.audio(ROOT / f"Play/sound/{name}.wav")

    def clip(name, a, b):
        return fx(name)[round(a * SR) : round(b * SR)]

    for shot in shots:
        if shot.source != "A":
            continue
        n = shot.length * FRAME
        start = shot.first * FRAME
        gain = 2.6 if shot.first in (300, 1590) else 1.37
        if shot.first == 600:
            n += 6 * FRAME
        at(shot.start / 30, game[start : start + n], gain, 0.024)
    # The two-tone chime and the station name from the S8 announcement.
    at(0.0, clip("next", 0, 0.699), 0.55, 0.012)
    at(0.45, clip("next", 3.03, 6.15), 0.53, 0.012)
    at(0.502, clip("next", 3.03, 6.15), 0.041, 0.02)
    at(0.76, clip("train", 1.0, 4.22), 0.21, 0.32)
    for t in (5.47, 14.21, 40.92):
        at(t, fx("message"), 0.61, 0.004)
    for t, a, n, g in [
        (4.9, 0, 6, 0.19),
        (10, 9, 5, 0.15),
        (16.87, 3, 4.9, 0.22),
        (21.99, 9, 3.2, 0.19),
        (26.9, 15, 6.2, 0.23),
        (40.6, 8, 8.5, 0.22),
        (55.45, 14, 4.4, 0.14),
    ]:
        at(t, clip("campus", a, a + n), g, 0.54)
    at(10.28, clip("bike", 0.2, 4.08), 0.39, 0.25)
    # Footfalls for the new in-engine tracking shots. Alternate heel sounds and stereo position.
    for time, count, spacing, gain in [
        (17.59, 7, 0.438, 0.35),
        (24.65, 6, 0.469, 0.31),
        (30.06, 6, 0.412, 0.33),
        (43.05, 13, 0.277, 0.42),
    ]:
        for j in range(count):
            foot = fx("step" if j % 2 == 0 else "step_alt")
            at(
                time + j * spacing + 0.006 * rng.normal(),
                resample_poly(foot, 100, 99 + j % 4, axis=0),
                gain * (0.94 + 0.1 * rng.random()),
                0.002,
                0.12 * (-1) ** j,
            )
    # The rustle appears first at the reader desk and returns at the issue reveal.
    for when, g in [(16.78, 0.047), (26.95, 0.026), (51.47, 0.067), (52.74, 0.047), (53.56, 0.049)]:
        t = times(0.56)
        x = (0.42 * bandnoise(rng, t, 490, 2200) + 0.52 * bandnoise(rng, t, 2900, 7300)) * (
            1 + curve(rng, t, 73) * 0.57
        )
        x *= smooth(t, 0, 0.11) * (1 - smooth(t, 0.13, 0.54)) * (0.44 + 0.56 * np.cos(t * 18.2) ** 2)
        at(when, x, g, 0.01, 0.2)
    # The photograph and image 713 are synchronized to native frame 712.
    at(47 + 112 / 30, fx("shutter"), 0.37, 0.001)
    for t, d, dip in [
        (3.66, 0.6, 0.34),
        (5.49, 0.43, 0.25),
        (14.23, 0.55, 0.29),
        (34.77, 0.45, 0.33),
        (37.43, 0.43, 0.32),
        (40.98, 0.46, 0.29),
    ]:
        j = round((t - 0.07) * SR)
        n = round((d + 0.26) * SR)
        music[j : j + n] *= (1 - dip * np.sin(np.linspace(0, np.pi, n)) ** 0.71)[:, None]
    x = music + bus
    x[-SR:] *= np.linspace(1, 0, SR)[:, None]
    pre = mx.loudness(x, ff)
    master = mx.limit(x * mx.amp(-15.6 - pre["i"]))
    post = mx.loudness(master, ff)
    print("Integrated loudness and true peak", pre, post, flush=True)
    wavfile.write(dest / "master.wav", SR, master.astype("f4"))
    (dest / "master.json").write_text(json.dumps(post, indent=2), encoding="utf8")
