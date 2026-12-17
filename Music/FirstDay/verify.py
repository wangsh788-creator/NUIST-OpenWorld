"""Compare the finished MP4 to its soundtrack, timeline and the source print."""

import hashlib
import json
import subprocess
from pathlib import Path

import check_trailer as native
import numpy as np
import trailer_mix as mx
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[2]
SR = 48000
FRAME = 1600


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def timing(x, reference, shots):
    events = {}
    sync = []
    for t in range(1, 60, 3):
        at = t * SR
        offset, r = native.match(x, at, reference[at : at + 21600])
        require(abs(offset) < 3 and r > 0.96, f"Audio drift near {t}s")
        sync.append({"second": t, "delay_samples": offset, "r": round(r, 5)})

    def event(name, index, clip):
        offset, quality = native.match(x, index, clip)
        delay = offset / 48
        events[name] = {
            "second": round(index / SR, 4),
            "delay_ms": round(delay, 4),
            "r": round(quality, 4),
        }
        require(
            abs(delay) <= native.LIMIT and quality >= native.MIN_R, f"Check cue {name}: {events[name]}"
        )

    for stamp, key, clip in native.references(native.sounds(), False):
        for shot in shots:
            offset = stamp - shot.first * FRAME
            if shot.source == "A" and 0 <= offset < shot.length * FRAME:
                length = shot.length * FRAME - offset + (6 * FRAME if key == "shutter" else 0)
                event(key, shot.start * FRAME + offset, clip[:length])
    pa = mx.audio(ROOT / "Play/sound/next.wav").mean(axis=1)
    event("S8", round(0.45 * SR), pa[round(3.03 * SR) : round(6.15 * SR)])
    ping = mx.audio(ROOT / "Play/sound/message.wav").mean(axis=1)
    for i, t in enumerate((5.47, 14.21, 40.92)):
        event("chat" + str(i + 1), round(t * SR), ping[:12000])
    require(len(events) == 10, "Expected ten sound cues")
    return sync, events


def verify(dest, ff, shots):
    movie = dest / "FirstDay.mp4"
    cmd = [ff, "-nostdin", "-hide_banner", "-nostats", "-xerror", "-i", str(movie)]
    result = subprocess.run(
        [
            *cmd,
            "-map",
            "0:v:0",
            "-vf",
            "scale=320:180:flags=fast_bilinear",
            "-pix_fmt",
            "rgb24",
            "-f",
            "rawvideo",
            "pipe:1",
            "-map",
            "0:a:0",
            "-af",
            "loudnorm=print_format=json",
            "-f",
            "null",
            "-",
        ],
        capture_output=True,
        check=True,
    )
    log = result.stderr.decode("utf-8", "replace")
    info = log.split("Stream mapping:")[0]
    for expected in (
        "1920x1080",
        "30 fps",
        "00:01:00.00",
        "h264",
        "aac",
        "mov_text",
        "48000 Hz, stereo",
    ):
        require(expected in info, f"Unexpected media format {expected}")
    reads, _ = json.JSONDecoder().raw_decode(log[log.rfind("{") :])
    levels = {k: float(reads["input_" + k]) for k in ["i", "tp", "lra"]}
    require(-16.7 < levels["i"] < -14.5 and levels["tp"] < -1.0, "Inspect audio levels")
    frames = np.frombuffer(result.stdout, dtype=np.uint8).reshape((-1, 180, 320, 3))
    require(len(frames) == 1800, "Expected 1800 decoded frames")
    contact = Image.new("RGB", (5 * 320, 5 * 201), "#132732")
    d = ImageDraw.Draw(contact)
    cuts = []
    for j, shot in enumerate(shots):
        name = shot.source
        clip = frames[shot.start : shot.start + shot.length]
        diff = np.abs(np.diff(clip.astype(np.int16), axis=0)).mean(axis=(1, 2, 3))
        identical = int((diff == 0).sum())
        if name != "R":
            require(identical == 0 and diff.mean() > 0.15, f"Check shot {j + 1} for repeated frames")
        cuts.append(
            {
                "index": j + 1,
                "t": shot.start / 30,
                "mean_delta": round(float(diff.mean()), 4),
                "duplicate": identical,
            }
        )
        x = j % 5 * 320
        y = j // 5 * 201
        contact.paste(Image.fromarray(clip[len(clip) // 2]), (x, y))
        d.text((x + 4, y + 181), f"{shot.start / 30:05.2f}s   {name}{shot.first:05d}", fill="white")
    for index, t in enumerate([1537, 1568, 1623], start=22):
        x = index % 5 * 320
        y = index // 5 * 201
        contact.paste(Image.fromarray(frames[t]), (x, y))
        d.text((x + 4, y + 181), f"{t / 30:05.2f}s   print", fill="white")
    contact.save(dest / "verified.jpg", quality=93)

    # The newspaper photograph must retain the same four students as the original shutter frame.
    # Check at native print resolution. A 320px preview aliases building details and faces.
    def luma(frame, box):
        raw = subprocess.run(
            [
                ff,
                "-nostdin",
                "-loglevel",
                "error",
                "-ss",
                f"{frame / 30:.6f}",
                "-i",
                str(movie),
                "-frames:v",
                "1",
                "-f",
                "rawvideo",
                "-pix_fmt",
                "gray",
                "pipe:1",
            ],
            capture_output=True,
            check=True,
        ).stdout
        im = Image.frombytes("L", (1920, 1080), raw)
        return np.asarray(im.resize((767, 385), Image.Resampling.LANCZOS, box=box))

    j = 100
    smooth = ((j - 86) / 115) ** 2 * (3 - 2 * (j - 86) / 115)
    scale = 1920 / (1655 - 28 * smooth)
    inset = luma(
        1524 + j,
        (
            960 + (570 - 960) * scale,
            540 + (356 - 469) * scale,
            960 + (1337 - 960) * scale,
            540 + (741 - 469) * scale,
        ),
    )
    height = 385 * 1920 / 767
    top = (1080 - height) * 0.55
    basis = luma(1534, (0, top, 1920, top + height))
    corr = float(np.corrcoef(inset.ravel(), basis.ravel())[0, 1])
    require(corr > 0.92, f"Unexpected newspaper photo: {corr}")
    audio = subprocess.run(
        [*cmd, "-vn", "-t", "60", "-f", "f32le", "-ar", "48000", "-ac", "2", "pipe:1"],
        capture_output=True,
        check=True,
    )
    track = np.frombuffer(audio.stdout, dtype="<f4").reshape((-1, 2)).mean(axis=1)
    require(len(track) == 60 * SR, "Check audio duration")
    sync, events = timing(track, mx.audio(dest / "master.wav").mean(axis=1), shots)
    with movie.open("rb") as f:
        digest = hashlib.file_digest(f, "sha256").hexdigest()
    report = {
        "file": movie.name,
        "sha256": digest,
        "frames": len(frames),
        "samples_per_channel": len(track),
        "levels": levels,
        "photo_similarity": corr,
        "cues": events,
        "sync": sync,
        "shots": cuts,
    }
    (dest / "verified.json").write_text(json.dumps(report, indent=2), encoding="utf8")
    print(
        "PASS",
        digest,
        levels,
        round(corr, 4),
        "photo correlation,",
        len(events),
        "cues,",
        len(sync),
        "sync points",
    )
