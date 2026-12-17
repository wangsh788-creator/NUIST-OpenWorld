"""Music for First Day. Thirty bars in 4/4, one beat every 15 frames."""

import functools

import numpy as np
from acoustics import (
    add,
    bandnoise,
    bass,
    bow,
    drums,
    guitar,
    piano,
    rms,
    smooth,
    stage,
    times,
    wind,
)
from scipy.io import wavfile

SR = 48000
# F major, with a brief minor subdominant before the shutter release.
FORM = [
    "F",
    "F",
    "C",
    "A",
    "D",
    "Bb",
    "C",
    "F",
    "A",
    "D",
    "Bb",
    "C",
    "F",
    "D",
    "G",
    "Bb",
    "C",
    "A",
    "D",
    "Bb",
    "F",
    "C",
    "D",
    "Bb",
    "Bm",
    "C",
    "F",
    "A",
    "Bb",
    "F",
]
CHORDS = {
    "F": (41, 48, 53, 57, 60, 67),
    "C": (36, 48, 55, 60, 64, 67),
    "A": (33, 45, 52, 55, 60, 64),
    "D": (38, 45, 53, 57, 60, 64),
    "Bb": (34, 46, 53, 57, 62, 65),
    "Bm": (34, 46, 53, 56, 61, 65),
    "G": (31, 43, 50, 53, 58, 62),
}
# Piano phrases. A dotted pair rises toward middle C then falls a third to A.
# The last chord quotes the same phrase on a resonating glass key.
THEME = [
    [],
    [(3, 65), (3.5, 67)],
    [(0, 72), (2, 67), (3, 69)],
    [(0, 69), (1.5, 67), (2.5, 64), (3, 60)],
    [(0, 65), (1.5, 69), (2.5, 72)],
    [(0, 74), (1.5, 72), (2.5, 69), (3.5, 65)],
    [(0, 67), (1, 72), (2.5, 76), (3.5, 74)],
    [(0, 72), (1.5, 69), (2.5, 67), (3, 65)],
    [(0, 64), (1.5, 67), (2, 69), (3.5, 72)],
    [(0, 74), (1.5, 76), (2, 77), (3, 72)],
    [(0, 74), (1, 70), (2, 69), (3, 65)],
    [(0, 67), (1.5, 72), (2.5, 76), (3.5, 79)],
    [(0, 81), (1.5, 79), (2.5, 77), (3, 72)],
    [(0, 69), (2, 65), (3, 64)],
    [(0, 62), (1.5, 65), (2, 67), (3.5, 70)],
    [(0, 74), (1.5, 77), (2.5, 74), (3, 72), (3.5, 70)],
    [(0, 72), (1, 76), (2.5, 79), (3, 81)],
    [(0, 84), (1, 81), (2, 79), (3, 76)],
    [(0, 77), (1.5, 76), (2.5, 72)],
    [(0, 70), (1.5, 69), (2, 65), (3.5, 62)],
    [(0, 60), (2, 65), (3, 67)],
    [(0, 72), (1.5, 67), (3, 69)],
    [(0, 69), (1.5, 72), (2.5, 74), (3, 77)],
    [(0, 81), (1.5, 79), (2, 77), (3, 74)],
    [(0, 73), (1.5, 68), (3, 65)],
    [(0, 67)],
    [(0, 72), (1.5, 69), (2.5, 67), (3.5, 65)],
    [(0, 64), (1.5, 67), (2, 69), (3, 72)],
    [(0, 74), (1, 72), (2, 69), (3, 65)],
    [(0, 65)],
]


def compose(dest):
    rng = np.random.default_rng(219001)
    shape = (60 * SR, 2)
    groups = ["piano", "guitar", "strings", "bass", "drums", "air"]
    tracks = {k: np.zeros(shape, "f4") for k in groups}

    @functools.lru_cache(None)
    def patch(k, m, d, variant):
        if k == "piano":
            x = piano(m, 0.64 if variant == 0 else 0.51, d, rng)
        elif k == "guitar":
            x = guitar(m, 0.63, d, rng, False, variant == 1)
        elif k == "strings":
            x = bow(m, 0.59, d, rng, variant, None, True)
        elif k == "bass":
            x = bass(m, 0.69, d, rng, True)
        elif k == "drums":
            x = drums(m, 0.8, rng)
        elif k == "air":
            t = times(d + 0.8)
            f = 2 * np.pi * 440 * 2 ** ((m - 69) / 12)
            x = (
                (
                    np.sin(f * t)
                    + 0.36 * np.sin(f * 2.003 * t) * np.exp(-t * 1.64)
                    + 0.17 * np.sin(f * 4.17 * t) * np.exp(-t * 8)
                )
                * np.exp(-t * 1.78)
                * smooth(t, 0.001, 0.012)
            )
            x += 0.08 * bandnoise(rng, t, 740, 2700) * np.exp(-t * 110) * smooth(t, 0, 0.001)
            x *= 1 - smooth(t, d, d + 0.76)
        return x / (abs(x).max() + 1e-9)

    def hit(k, t, m, g, d=0.6, p=0, var=0):
        add(
            tracks[k],
            t + float(rng.normal(0, 0.001 if k == "drums" else 0.004)),
            patch(k, m, d, var),
            g,
            p,
        )

    for b, h in enumerate(FORM):
        v = CHORDS[h]
        t = 2 * b
        if b == 0:
            continue
        power = [
            0.1,
            0.36,
            0.77,
            0.78,
            0.74,
            0.85,
            0.88,
            0.86,
            0.81,
            0.88,
            0.93,
            0.94,
            0.97,
            0.8,
            0.79,
            0.99,
            1.0,
            1.04,
            0.78,
            0.72,
            0.61,
            0.85,
            1.0,
            1.06,
            0.83,
            0.47,
            0.96,
            0.88,
            0.87,
            0.81,
        ][b]
        for j, (off, m) in enumerate(THEME[b]):
            duration = 1.72 if b == 29 else 0.82 if j == 0 else 0.56
            hit(
                "piano",
                t + 0.5 * off,
                m,
                (0.43 if j else 0.52) * power,
                duration,
                0.09 + (m - 67) * 0.008,
            )
            if j == 0 or b in (1, 2, 7, 20, 23, 26, 28, 29):
                hit("air", t + 0.5 * off + 0.012, m, power * 0.102, duration, -0.23)
            if b in (12, 17, 23) and j == 0:
                hit("piano", t + 0.015, m - 12, power * 0.18, 0.89, -0.2)
        if b == 25:
            continue
        for j, m in enumerate(v[:5]):
            if j == 0 and b in range(5, 19):
                continue
            hit(
                "piano",
                t + 0.024 * j,
                m,
                [0.19, 0.153, 0.108, 0.095, 0.082][j] * power,
                1.56,
                -0.34 + 0.12 * j,
                1,
            )
        if b in range(3, 25) or b in (26, 27, 28):
            for j in [0, 2, 3, 6] if b in (3, 4, 13, 19, 20, 24, 27, 28) else [0, 1, 2, 3, 4, 5, 6, 7]:
                m = v[[1, 2, 4, 3, 1, 5, 4, 3][j]]
                hit(
                    "guitar",
                    t + j * 0.25 + 0.013 * (j % 2),
                    m,
                    power * (0.158 if j % 2 else 0.174),
                    0.42,
                    0.31 if j % 3 else -0.43,
                    int(b in (19, 20, 27)),
                )
        if b in range(4, 25) or b >= 26:
            points = [0, 0.75, 1.5] if b in [6, 7, 10, 11, 12, 15, 16, 17, 22, 23] else [0]
            for j in points:
                hit(
                    "bass",
                    t + j,
                    v[0] + (12 if j == 1.5 else 0),
                    power * (0.31 if j == 0 else 0.2),
                    1.13 if len(points) == 1 else 0.4,
                )
        if b in range(7, 15) or b in range(16, 19) or b in range(20, 25) or b >= 26:
            for m, g, chair, p in [
                (v[1], 0.136, 3, -0.12),
                (v[3], 0.098, 2, 0.35),
                (v[4] + 12, 0.095, 0, -0.32),
            ]:
                if chair == 0 and b not in (9, 10, 11, 12, 16, 17, 22, 23, 24, 26, 27, 28):
                    continue
                hit("strings", t + 0.01 * chair, m, power * g, 1.81, p, chair)
        if b in [4, 5, 6, 7, 8, 9, 10, 11, 12, 14, 15, 16, 17, 18, 21, 22, 23]:
            dense = b in [10, 11, 12, 15, 16, 17, 22, 23]
            for j in [0, 0.75, 1, 1.75] if dense else [0, 1.25]:
                hit("drums", t + j, "k", power * (0.49 if j == 0 else 0.31))
            for j in [0.5, 1.5]:
                hit("drums", t + j, "r", power * 0.212)
                if dense:
                    hit("drums", t + j + 0.009, "cl", power * 0.132, p=0.18)
            for j in range(8):
                hit(
                    "drums",
                    t + j * 0.25,
                    "sh" if j % 2 else "h",
                    power * (0.086 if j % 2 else 0.048),
                    p=0.32 if j % 2 else -0.1,
                )
        if b in [5, 9, 15, 21, 26]:
            hit("drums", t, "c", 0.13)
            add(tracks["air"], t - 1.18, wind(1.18, rng), 0.06, 0.32)
        if b in [8, 14, 16, 22]:
            for j in range(3):
                hit(
                    "drums",
                    t + 1.5 + j * 0.16,
                    "t2" if j > 1 else "t1",
                    0.172 + j * 0.045,
                    p=(j - 1) * 0.19,
                )
    music = np.zeros(shape, "f4")
    for k, raw in tracks.items():
        y = stage(raw, k)
        music += y
        print("stem", k, float(rms(y)), flush=True)
    music *= 0.085 / rms(music)
    # The shutter owns the last half of bar 26. Bring the theme back as the paper opens.
    a = np.arange(len(music)) / SR
    music *= np.interp(
        a,
        [0, 3.3, 4.4, 36.7, 37.3, 37.9, 49.86, 50.62, 51.68, 52.2, 58.7, 59.85, 60],
        [0.31, 0.48, 1, 1, 0.66, 1, 1, 0.12, 0.12, 1, 1, 0, 0],
    )[:, None]
    wavfile.write(dest / "score.wav", SR, music)
