"""四座楼 / 窗边的光 — 13 bars, 80 BPM, commissioned for the 13-shot edit."""

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
HERE = ROOT / ".work/window-light"
sys.path[:0] = [str(ROOT / ".work/py"), str(ROOT / "tools"), str(ROOT / "Music/Cloudbreak/src")]
import json
from functools import lru_cache

import imageio_ffmpeg
import numpy as np
import trailer_mix as mx
from acoustics import (
    TAU,
    add,
    bandnoise,
    bass,
    bow,
    curve,
    guitar,
    piano,
    rms,
    smooth,
    stage,
    times,
)
from scipy.io import wavfile

FF = imageio_ffmpeg.get_ffmpeg_exe()
SR = 48000
beats = 0.75
L = 39 * SR


def compose():
    HERE.mkdir(parents=True, exist_ok=True)
    rng = np.random.default_rng(20261217219)
    # Voiced Gmaj9, Bm7, Cmaj9 / Em9, D over F#, Cmaj7 / G over B, Am9, Dsus / Em9, C6/9, Dsus-D / Gadd9
    voicings = [
        (43, 50, 55, 59, 62, 69),
        (35, 47, 54, 57, 62, 66),
        (36, 48, 55, 59, 64, 67),
        (40, 47, 55, 59, 62, 66),
        (42, 50, 54, 57, 62, 64),
        (36, 48, 55, 59, 64, 67),
        (35, 47, 55, 59, 62, 67),
        (33, 45, 52, 55, 60, 64),
        (38, 50, 57, 62, 64, 67),
        (40, 52, 55, 59, 62, 66),
        (36, 48, 55, 57, 62, 64),
        (38, 50, 57, 62, 64, 67),
        (31, 43, 50, 55, 59, 62),
    ]
    # A short figure, D B A G. Its ascending answer finds the high D at the entrance to the arena.
    mel = [
        ((0.08, 74, 1.15), (1.5, 71, 0.8), (2.5, 69, 0.43), (3, 67, 1.30)),
        ((0.5, 66, 0.75), (1.5, 69, 0.75), (2.25, 71, 1.65)),
        ((0, 67, 1.9), (2, 64, 1.4), (3.5, 67, 0.46)),
        ((0, 71, 0.92), (1, 74, 1.4), (2.5, 76, 0.43), (3, 79, 0.88)),
        ((0, 78, 1.21), (1.5, 74, 0.82), (2.5, 69, 1.47)),
        ((0, 67, 0.87), (1, 71, 0.62), (1.75, 74, 0.53), (2.5, 76, 1.15)),
        ((0, 74, 1.8), (2, 71, 0.63), (2.75, 67, 0.35), (3.25, 69, 0.69)),
        ((0, 72, 1.13), (1.5, 71, 0.4), (2, 69, 0.74), (3, 67, 0.58), (3.5, 64, 0.45)),
        ((0, 62, 0.91), (1, 69, 0.83), (2, 74, 0.87), (3, 78, 0.58), (3.5, 81, 0.46)),
        ((0, 86, 1.5), (1.5, 83, 0.71), (2.5, 81, 0.49), (3, 79, 1.05)),
        ((0.5, 76, 0.71), (1.5, 74, 0.56), (2, 72, 0.61), (3, 69, 1.05)),
        ((0, 67, 1.46), (1.5, 66, 1.22), (3, 62, 0.72)),
        ((0.12, 67, 3.25),),
    ]
    # Two independent inner voices. The bottom notes are long cello strokes.
    string_chairs = [
        (None, None, None),
        (None, None, 47),
        (None, 55, 48),
        (None, 59, 52),
        (None, 57, 50),
        (None, 55, 48),
        (67, 62, 47),
        (64, 60, 45),
        (67, 57, 50),
        (71, 62, 52),
        (69, 64, 48),
        (67, 57, 50),
        (67, 59, 43),
    ]

    def stereo():
        return np.zeros((L, 2), "f4")

    part = {k: stereo() for k in ["piano", "strings", "guitar", "air", "bass", "drums"]}

    def note(k, t, w, level, pan=0):
        w = w / (np.max(np.abs(w)) + 1e-8)
        add(part[k], t, w, level, pan)

    @lru_cache(None)
    def key(m, d, vel):
        return piano(m, vel, d, rng)

    def mallet(m, length):
        t = times(length)
        freq = 440 * 2 ** ((m - 69) / 12)
        sig = sum(
            a * np.sin(TAU * t * freq * r) * np.exp(-t * decay)
            for a, r, decay in ((1, 1, 2.1), (0.39, 2.011, 4.1), (0.18, 3.973, 7.4), (0.045, 5.273, 12))
        )
        sig += bandnoise(rng, t, 200, 2700) * np.exp(-t * 110) * 0.052
        return sig * smooth(t, 0, 0.007) * (1 - smooth(t, length - 0.15, length))

    def thump():
        t = times(0.89)
        return (
            (
                0.9 * np.sin(2 * np.pi * t * 48 - 5 * np.exp(-t * 33))
                + 0.18 * np.sin(2 * np.pi * t * 97)
                + 0.34 * bandnoise(rng, t, 80, 470) * np.exp(-t * 21)
            )
            * smooth(t, 0, 0.006)
            * np.exp(-t * 7.2)
        )

    for b, v in enumerate(voicings):
        start = b * 3.0
        power = [0.85, 0.79, 0.81, 0.94, 0.92, 0.9, 0.97, 1, 1.0, 1.065, 1.0, 0.87, 0.94][b]
        for i, (beat, m, length) in enumerate(mel[b]):
            t = start + beat * beats + float(rng.normal(0, 0.008))
            d = length * beats
            note(
                "piano",
                t,
                key(m, round(d, 2), 0.64 if b < 9 else 0.71),
                (0.47 if i == 0 else 0.39) * power,
                0.07 + (m - 67) * 0.009,
            )
            if i == 0 or b in [2, 6, 9, 11, 12]:
                note("air", t + 0.019, mallet(m, min(2.68, d + 0.85)), 0.1 * power, 0.27)
            if b in (9, 10) and i < 3:
                note("piano", t + 0.017, key(m - 12, 0.68, 0.48), 0.165, -0.08)
        for j, m in enumerate(v[:5]):
            if b == 0 and j in (2, 3):
                continue
            at = start + [0.001, 0.043, 0.069, 0.115, 0.142][j]
            if j == 3 and 2 <= b <= 10:
                at += 0.748
            note(
                "piano",
                at,
                key(m, 1.88 if b != 12 else 2.26, 0.51),
                ([0.216, 0.154, 0.107, 0.125, 0.103][j]) * power,
                -0.33 + 0.08 * j,
            )
        if 1 <= b <= 10:
            # Clear single-string answering figures, no sampled melody.
            for j in [1, 3, 5, 6] if b < 3 else [0, 1, 2, 3, 5, 6, 7]:
                pos = [1, 3, 4, 5, 3, 4, 3, 2][j]
                note(
                    "guitar",
                    start + j * beats / 2 + 0.016,
                    guitar(v[pos], 0.53, 0.59, rng, False, b <= 2),
                    (0.138 if j % 2 else 0.154) * power,
                    -0.46 + 0.075 * j,
                )
        for chair, m in enumerate(string_chairs[b]):
            if m is None:
                continue
            prev = string_chairs[b - 1][chair]
            length = 2.82 if b != 12 else 2.31
            w = bow(m, 0.57, length, rng, chair + 1, prev, True)
            if b == 11 and chair == 0:
                w = bow(m, 0.47, 1.07, rng, 1, prev, True)
                note("strings", start + 1.085, bow(66, 0.55, 1.63, rng, 1, 67, True), 0.168, -0.34)
            note(
                "strings",
                start + 0.034 * chair,
                w,
                [0.178, 0.143, 0.179][chair] * power,
                [-0.42, 0.34, -0.14][chair],
            )
        if b >= 2:
            note("bass", start, bass(v[0], 0.59, 2.03, rng, False), 0.197 * power)
        if 5 < b <= 11:
            note("drums", start, thump(), 0.32 if b >= 8 else 0.2)
            if 7 <= b <= 10:
                note("drums", start + 1.52, thump(), 0.17)
        if b in (3, 6, 9, 12):
            t = times(1.76)
            air = (
                (bandnoise(rng, t, 175, 700) * 0.27 + bandnoise(rng, t, 400, 4800) * 0.24)
                * smooth(t, 0, 1.39) ** 1.5
                * (1 - smooth(t, 1.32, 1.75))
            )
            note("air", start - 1.33, air, 0.102, 0.27 * (-1) ** b)
        print("bar", b + 1, flush=True)
    # Uneven leaf movement, a page flexing and a pair of sparrow calls. No recorded samples.
    room = stereo()
    t = times(39)
    for c in range(2):
        breeze = (
            bandnoise(rng, t, 110, 560) * 0.75
            + bandnoise(rng, t, 880, 3440) * 0.22
            + bandnoise(rng, t, 2200, 7800) * 0.065
        )
        room[:, c] += breeze * (1 + curve(rng, t, 0.62) * 0.45 + curve(rng, t, 3.1) * 0.11) * 0.0038
    for when, pan in ((0.31, -0.68), (1.43, 0.27), (9.42, 0.65), (18.19, -0.73), (34.25, 0.24)):
        for ii in range(2):
            t = times(0.132 + ii * 0.045)
            freq = rng.uniform(2150, 3050)
            phase = TAU * freq * (t + 0.26 * (1.0 - np.cos(t * 18.8)) / 18.8 - 0.74 * t * t)
            chirp = (np.sin(phase) + 0.23 * np.sin(2.02 * phase)) * np.sin(np.pi * t / t[-1]) ** 2
            add(room, when + ii * 0.19, chirp, 0.021 * (1 - ii * 0.27), pan)
    for when in (6.41, 7.78):
        t = times(0.46)
        paper = (0.5 * bandnoise(rng, t, 580, 2900) + 0.49 * bandnoise(rng, t, 5100, 9400)) * (
            1 + curve(rng, t, 82) * 0.41
        )
        paper *= (
            smooth(t, 0, 0.085) * (1 - smooth(t, 0.11, 0.45)) * (0.44 + 0.56 * np.cos(t * 17.5) ** 2)
        )
        add(room, when, paper, 0.038 if when < 7 else 0.022, -0.34)
    music = stereo()
    for k, x in part.items():
        y = stage(x, k)
        print(k, float(rms(y)), flush=True)
        music += y
    music *= np.float32(0.086 / rms(music))
    all_audio = music + room
    all_audio[: round(SR * 0.068)] *= np.linspace(0, 1, round(SR * 0.068))[:, None]
    all_audio[-round(SR * 1.16) :] *= (np.cos(np.linspace(0, np.pi / 2, round(SR * 1.16))) ** 2)[
        :, None
    ]
    wavfile.write(HERE / "score.wav", SR, music)
    wavfile.write(HERE / "ambience.wav", SR, room)
    pre = mx.loudness(all_audio, FF)
    out = mx.limit(all_audio * mx.amp(-16.0 - pre["i"]))
    post = mx.loudness(out, FF)
    wavfile.write(HERE / "master.wav", SR, out.astype("f4"))
    (HERE / "master.json").write_text(json.dumps(post), encoding="utf8")
    print(pre, post)


if __name__ == "__main__":
    compose()
