"""Read-only positive and negative AAC tests for check_delivery.py.

Run from the root with the same Python, FFmpeg and sound assets:
    python -B tools/test_delivery.py .work/trailer-final10 score.wav
No MP4 is encoded. The only test mix and AAC stream live in process memory.
"""

import argparse
from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import sys

import numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly

sys.dont_write_bytecode = True
import check_delivery as c

SR = c.RATE


def bed(score, cues, duck):
    rate, raw = wavfile.read(score)
    c.require(raw.shape == (c.SAMPLES, 2) and rate == SR, "Expected stereo score at 48 kHz")
    c.require(raw.dtype.kind in "if", "Expected signed PCM or floating-point score")
    scale = 2 ** (raw.itemsize * 8 - 1) if raw.dtype.kind == "i" else 1.0
    x = raw.astype(float) * (10.0**0.15 / scale)  # +3 dB
    if duck:
        for i, (target, _, _, _) in enumerate(cues):
            # Smooth 2-4 dB dips in the score. The game track stays untouched.
            t = np.arange(-9600, 19200)
            profile = np.interp(t, [-9600, -1200, 8400, 19200], [0.0, 1.0, 1.0, 0.0])
            x[target + t] *= 10.0 ** (-(2 + i % 3) / 20 * profile[:, None])
    rate, voice = c.native.read_pcm(c.native.sounds() / "next.wav")
    voice = resample_poly(c.native.mono(voice), SR, rate)
    for delay, level in zip(
        [0.0, 0.045, 0.095, 0.15, 0.22, 0.27], [0.87, 0.27, 0.21, 0.12, 0.08, 0.04]
    ):
        start = 4 * SR + round(delay * SR)
        x[start : start + len(voice)] += level * voice[:, None]
    return x


def codec(ff, x, game, rate):
    mixed = x + 10.0**0.2 * game  # +4 dB, preserve the game's stereo pan.
    buf = np.clip(mixed, -0.96, 0.96).astype("<f4").tobytes()
    raw = c.ffmpeg(
        ff,
        [
            "-f",
            "f32le",
            "-ac",
            "2",
            "-ar",
            str(SR),
            "-i",
            "pipe:0",
            "-c:a",
            "aac",
            "-b:a",
            rate,
            "-f",
            "adts",
            "pipe:1",
        ],
        buf,
    )
    buf = c.ffmpeg(
        ff, ["-f", "aac", "-i", "pipe:0", "-ac", "1", "-ar", str(SR), "-f", "f32le", "pipe:1"], raw
    )
    # ADTS lacks the MP4 edit list. Only this raw encoder test removes
    # FFmpeg's 1024-sample native-AAC priming, never the MP4 verifier.
    return np.frombuffer(buf, "<f4")[1024 : 1024 + len(game)].astype(float)


def expect_failure(game, cues, track, music, expected):
    with redirect_stdout(StringIO()):
        try:
            c.audit(game, cues, track, music, strict=True)
        except ValueError as exc:
            if set(str(exc).split(": ")[-1].split(", ")) != expected:
                raise
        else:
            raise AssertionError(f"Expected rejection of {sorted(expected)}")


def main():
    cli = argparse.ArgumentParser()
    cli.add_argument("work", type=Path)
    cli.add_argument("music", type=Path)
    cli.add_argument("--ffmpeg")
    cli.add_argument("--bitrate", default="192k")
    cli.add_argument("--no-duck", action="store_true", help="Stress test with continuous score")
    args = cli.parse_args()
    ff = c.executable(args.ffmpeg)
    game, cues = c.anchors(args.work)
    score = c.decode(ff, args.music)
    x = bed(args.music, cues, not args.no_duck)
    _, raw = c.native.read_pcm(args.work / "mix.wav")
    stem = raw.astype(float).reshape(c.SAMPLES, -1) / 32768.0
    track = codec(ff, x, stem, args.bitrate)
    c.audit(game, cues, track)
    c.audit(game, cues, track, score, strict=True)
    late = np.pad(stem[: -c.FRAME], ((c.FRAME, 0), (0, 0)))
    # Keep the music and voice in place. Only the in-game effects move.
    shifted = codec(ff, x, late, args.bitrate)
    expect_failure(game, cues, shifted, score, {key for _, key, _, _ in cues})
    print("PASS: rejected all 12 game windows after a one-frame game-stem delay.")

    # Remove just the fitted start tone in each channel, retaining the
    # surrounding game ambience. The strict test must reject only this cue.
    target, _, clip, offset = next(row for row in cues if row[1] == "start")
    region = stem[target + offset : target + offset + len(clip)]
    levels = np.sum(region * clip[:, None], axis=0) / np.sum(clip**2)
    region -= levels * clip[:, None]
    muted = codec(ff, x, stem, args.bitrate)
    expect_failure(game, cues, muted, score, {"start"})
    print("PASS: detected an isolated missing start tone with game ambience still in sync.")


if __name__ == "__main__":
    main()
