"""Check the encoded file against the timeline, native sounds and local audio master."""

import hashlib
import json
import subprocess as sp
from pathlib import Path

import check_trailer as native
import numpy as np
import trailer_mix as mx
from PIL import Image, ImageDraw

RATE = 48000
FRAME = 1600
ROOT = Path(__file__).resolve().parents[2]


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def timing(track, reference, shots):
    # Compare the AAC decode with the PCM master throughout the film.
    for second in range(1, 44, 4):
        at = second * RATE
        lag, score = native.match(track, at, reference[at : at + 19200])
        require(abs(lag) <= 2 and score > 0.97, f"Drift near {second}s: {lag} samples")
    result = {}

    def measure(name, expected, clip):
        lag, score = native.match(track, expected, clip)
        delay = lag * 1000 / RATE
        result[name] = {
            "time": round(expected / RATE, 5),
            "delay_ms": round(delay, 4),
            "similarity": round(score, 4),
        }
        require(
            abs(delay) <= native.LIMIT and score >= native.MIN_R, f"Inspect {name}: {result[name]}"
        )

    for source, name, clip in native.references(native.sounds(), False):
        for shot in shots:
            if shot.sound is None:
                continue
            offset = source - shot.sound * FRAME
            if 0 <= offset < shot.count * FRAME:
                measure(name, shot.start * FRAME + offset, clip[: shot.count * FRAME - offset])
    for name, when, offset in [("next", 0.59, 3.03), ("shutter", 39.64, 0)]:
        clip = mx.audio(ROOT / f"Play/sound/{name}.wav").mean(axis=1)
        measure(name, round(when * RATE), clip[round(offset * RATE) :])
    require(len(result) == 10, "Expected eight recorded events, one announcement and one shutter")
    return result


def verify(dest, ff, movie, shots):
    cmd = [ff, "-hide_banner", "-nostats", "-nostdin", "-xerror", "-i", str(movie)]
    decode = sp.run(
        [
            *cmd,
            "-vf",
            "scale=320:180:flags=fast_bilinear",
            "-f",
            "rawvideo",
            "-pix_fmt",
            "rgb24",
            "-an",
            "pipe:1",
            "-vn",
            "-af",
            "loudnorm=print_format=json",
            "-f",
            "null",
            "-",
        ],
        capture_output=True,
        check=True,
    )
    log = decode.stderr.decode("utf8", errors="replace")
    info = log.split("Stream mapping:")[0]
    for term in (
        "1920x1080",
        "30 fps",
        "48000 Hz, stereo",
        "Video: h264",
        "Audio: aac",
        "00:00:44.00",
    ):
        require(term in info, f"Missing expected format: {term}")
    levels, _ = json.JSONDecoder().raw_decode(log[log.rfind("{") :])
    loudness = {k: float(levels["input_" + k]) for k in ("i", "tp", "lra")}
    require(-16.5 <= loudness["i"] <= -14 and loudness["tp"] < -1, "Inspect levels")
    frames = np.frombuffer(decode.stdout, dtype=np.uint8).reshape((-1, 180, 320, 3))
    require(len(frames) == 1320, "Wrong number of frames")
    proof = Image.new("RGB", (1600, 1000))
    draw = ImageDraw.Draw(proof)
    for index, shot in enumerate(shots):
        start, n = shot.start, shot.count
        clip = frames[start : start + n].astype(np.int16)
        require(
            np.all(np.any(np.diff(clip, axis=0) != 0, axis=(1, 2, 3))),
            f"Repeated frame near {start} in {shot.src}",
        )
        x, y = index % 5 * 320, index // 5 * 200
        proof.paste(Image.fromarray(frames[start + n // 2]), (x, y))
        draw.text(
            (x + 6, y + 181), f"{start / 30:05.2f} s   {shot.src}{shot.first:05d}", fill="white"
        )
    proof.save(dest / "proof.jpg", quality=93)
    pcm = sp.run(
        [*cmd, "-vn", "-f", "f32le", "-ar", "48000", "-ac", "2", "pipe:1"],
        capture_output=True,
        check=True,
    )
    track = np.frombuffer(pcm.stdout, dtype="<f4").reshape((-1, 2)).mean(axis=1)
    require(len(track) == 44 * RATE, "Wrong audio duration")
    reference = mx.audio(dest / "master.wav").mean(axis=1)
    cues = timing(track, reference, shots)
    with movie.open("rb") as f:
        digest = hashlib.file_digest(f, "sha256").hexdigest()
    result = {
        "sha256": digest,
        "frames": len(frames),
        "samples_per_channel": len(track),
        "levels": loudness,
        "events": cues,
    }
    (dest / "verified.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    print("Verified", len(frames), "frames and", len(cues), "cues.", loudness, digest)
