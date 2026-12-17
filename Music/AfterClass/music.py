"""下课以后 • 22 bars of original notes with the Cloudbreak physical instruments."""

import functools

import numpy as np
from acoustics import add, bass, drums, guitar, halo, piano, rms, stage, wind
from scipy.io import wavfile


def compose(dest):
    SR = 48000
    L = 44 * SR
    rng = np.random.default_rng(2192026)
    music = np.zeros((L, 2), "f4")
    # 120 bpm. Each bar lasts 2 s. MIDI voicings below are bass, left hand, then upper extensions.
    ch = {
        "F": (41, 53, 57, 60, 64, 67),
        "G": (43, 55, 59, 62, 67, 69),
        "a": (45, 52, 57, 60, 64, 67),
        "e": (40, 52, 55, 59, 62, 67),
        "C": (36, 52, 55, 60, 64, 67),
        "d": (38, 53, 57, 60, 62, 65),
        "c": (40, 52, 55, 60, 64, 67),
    }
    prog = "FCCFGeaFGaFGcaFGdGFC CC".replace(" ", "")
    # Beat offsets and MIDI pitches, one list for each bar.
    mel = [
        [],
        [(3, 67), (3.5, 69)],
        [(0, 72), (1.5, 67), (2.5, 64), (3, 67)],
        [(0, 69), (1, 72), (1.5, 76), (3, 74)],
        [(0, 71), (1.5, 67), (2, 69), (3.5, 71)],
        [(0, 67), (1.5, 64), (2, 67), (2.5, 71)],
        [(0, 72), (1, 71), (1.5, 69), (3, 64)],
        [(0, 65), (1, 69), (2, 72), (3, 76)],
        [(0, 74), (1, 71), (1.5, 67), (2.5, 69), (3, 71)],
        [(0, 72), (1.5, 76), (2, 79), (2.5, 81), (3, 79)],
        [(0, 81), (1.5, 79), (2, 76), (3, 72)],
        [(0, 74), (1, 71), (1.5, 67), (2.5, 71), (3, 74)],
        [(0, 76), (1, 79), (2.5, 76), (3, 74)],
        [(0, 72), (1.5, 69), (2, 72), (2.5, 76), (3, 79)],
        [(0, 81), (1, 79), (1.5, 76), (2.5, 72)],
        [(0, 74), (1.5, 71), (2.5, 67), (3, 69)],
        [(0, 65), (1.5, 69), (3, 72)],
        [(0, 71), (1.5, 69), (3, 67)],
        [(0, 69), (1, 72), (1.5, 76), (3, 74)],
        [(0, 72), (2, 67), (3, 64), (3.5, 67)],
        [(0, 72)],
        [],
    ]

    @functools.lru_cache(None)
    def note(k, m, d):
        if k == "piano":
            x = piano(m, 0.71, d, rng)
        if k == "guitar":
            x = guitar(m, 0.74, d, rng)
        if k == "bass":
            x = bass(m, 0.88, d, rng, True)
        if k == "drums":
            x = drums(m, 0.89, rng)
        if k == "air":
            x = halo(m, 0.6, d, rng)
        return x / (abs(x).max() + 1e-6)

    tracks = {k: np.zeros_like(music) for k in ["piano", "guitar", "air", "drums", "bass"]}

    def play(k, t, m, g, d=0.55, p=0):
        add(tracks[k], t + float(rng.normal(0, 0.002)), note(k, m, d), g, p)

    # The final bar carries the natural decay of the piano.
    for b, c in enumerate(prog):
        if b == 21:
            break
        v = ch[c]
        t = b * 2
        for j, (beat, m) in enumerate(mel[b]):
            d = 1.9 if b == 20 else 0.67
            play("piano", t + beat / 2, m, 0.44 if b >= 3 else 0.24, d, 0.08)
            if b >= 8:
                play("air", t + beat / 2 + 0.015, m, 0.068, d, -0.25)
        if b == 0:
            continue
        for j, m in enumerate(v[1:5]):
            play("piano", t + 0.014 * j, m, 0.092 if b < 3 else 0.12, 1.75, -0.23 + 0.08 * j)
        if b in [19, 20]:
            play("piano", t, 48, 0.2, 2.3)
        if b < 20:
            for j, z in enumerate([1, 2, 4, 3, 2, 4, 3, 5]):
                play(
                    "guitar",
                    t + j * 0.25 + 0.012 * (j % 2),
                    v[z],
                    (0.12 if b < 3 else 0.2) * (1 - j % 2 * 0.25),
                    0.43,
                    (-0.47 if j % 3 else 0.41),
                )
        if b >= 3:
            for j in [0, 0.75, 1.25, 1.75] if 5 <= b < 16 else [0, 1] if b < 18 else [0]:
                play(
                    "bass",
                    t + j,
                    v[0] - 12 + (12 if j == 1.75 else 0),
                    0.39 if j == 0 else 0.28,
                    0.43 if j > 0 else 0.69,
                )
        if 3 <= b < 18:
            intense = 9 <= b < 16
            for j in [0, 0.5, 1, 1.5] if intense else [0, 0.75, 1.25]:
                play("drums", t + j, "k", 0.73 if intense else 0.52)
            for j in [0.5, 1.5]:
                play("drums", t + j, "s" if intense else "r", 0.32)
                play("drums", t + j + 0.009, "cl", 0.19, p=0.23)
            for j in range(8):
                play(
                    "drums",
                    t + j * 0.25,
                    "h" if j % 2 == 0 else "sh",
                    0.078 if j % 2 == 0 else 0.111,
                    p=(-0.36 if j % 2 else 0.32),
                )
        if b in (3, 9, 14, 18, 20):
            play("drums", t, "c", 0.17)
        if b in (2, 8, 15, 17):
            for j in range(4):
                play(
                    "drums",
                    t + 1.5 + j * 0.125,
                    "t2" if j > 1 else "t1",
                    0.15 + j * 0.044,
                    p=(j - 2) * 0.19,
                )
        if b in (3, 9, 18, 20):
            add(tracks["air"], t - 1.25, wind(1.25, rng), 0.064, -0.22)
    for k, x in tracks.items():
        y = stage(x, k)
        print(k, rms(y), flush=True)
        music += y
    music = music * (0.087 / rms(music))
    music[: 4 * SR] *= np.linspace(0.19, 0.6, 4 * SR)[:, None]
    music[-2 * SR :] *= np.linspace(1, 0, 2 * SR)[:, None] ** 1.25
    wavfile.write(dest / "score.wav", SR, music)
