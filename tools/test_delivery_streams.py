"""Tiny standalone stream tests for the adjacent check_delivery.py.

    python -B test_delivery_streams.py [--ffmpeg path]

Creates one-second synthetic clips in an automatically removed temporary
folder beside this test. No game take, original music or UE instance needed.
"""

import argparse
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

sys.dont_write_bytecode = True
import check_delivery as check

SRT = "1\n00:00:00,090 --> 00:00:00,720\n气象楼前见。\n\n".encode("utf-8")


def clip(
    ff,
    folder,
    name,
    *,
    size="1920x1080",
    video="libx264",
    audio="aac",
    layout="stereo",
    rate=48000,
    lang="zho",
):
    path = folder / (name + ".mp4")
    args = [
        "-f",
        "lavfi",
        "-i",
        f"color=c=black:s={size}:r=30:d=1",
        "-f",
        "lavfi",
        "-i",
        f"anullsrc=r={rate}:cl={layout}:d=1",
    ]
    if lang:
        args += ["-f", "srt", "-i", "pipe:0"]
    args += [
        "-map",
        "0:v",
        "-map",
        "1:a",
        "-c:v",
        video,
        "-threads:v",
        "2",
        "-c:a",
        audio,
        "-metadata:s:a:0",
        "language=zho",
    ]
    if video == "libx264":
        args += ["-preset", "ultrafast"]
    if lang:
        args += ["-map", "2:s", "-c:s", "mov_text", "-metadata:s:s:0", "language=" + lang]
    check.ffmpeg(ff, args + ["-n", str(path)], SRT if lang else None)
    return path


def packets(ff, path):
    raw = check.ffmpeg(
        ff,
        [
            "-copyts",
            "-i",
            str(path),
            "-map",
            "0:v:0",
            "-map",
            "0:a:0",
            "-c",
            "copy",
            "-f",
            "framecrc",
            "pipe:1",
        ],
    )
    return raw.decode("utf-8", "replace")


def reject(name, reason, f, *args):
    try:
        f(*args)
    except ValueError as exc:
        if reason not in str(exc):
            raise AssertionError(f"{name}: unexpected failure {exc}") from exc
        print("PASS rejected", name)
    else:
        raise AssertionError(f"Unexpectedly accepted {name}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ffmpeg")
    ff = check.executable(parser.parse_args().ffmpeg)
    with TemporaryDirectory(dir=Path(__file__).resolve().parent) as folder:
        base = Path(folder)
        correct = clip(ff, base, "correct")
        check.check_packets(packets(ff, correct), seconds=1)
        check.check_captions(ff, correct)
        print("PASS accepted 1080p H.264 with AAC 48 kHz stereo and zho mov_text")
        for name, opts, reason in [
            ("bad-video", {"video": "mpeg4"}, "expected h264"),
            ("bad-resolution", {"size": "1280x720"}, "expected 1920x1080"),
            ("bad-audio", {"audio": "alac"}, "expected aac"),
            ("bad-rate", {"rate": 44100}, "expected 48000"),
            ("bad-layout", {"layout": "mono"}, "expected stereo"),
        ]:
            path = clip(ff, base, name, **opts)
            reject(name, reason, check.check_packets, packets(ff, path), 1)
        for name, lang in (("no-subtitles", None), ("english-subtitles", "eng")):
            path = clip(ff, base, name, lang=lang)
            # Both have Chinese-tagged audio and must still pass the ordinary AV check.
            check.check_packets(packets(ff, path), seconds=1)
            reject(name, "zho subtitle stream", check.check_captions, ff, path)
        path = base / "wrong-subtitle-codec.mkv"
        check.ffmpeg(
            ff,
            [
                "-f",
                "srt",
                "-i",
                "pipe:0",
                "-map",
                "0:s:0",
                "-c",
                "copy",
                "-metadata:s:s:0",
                "language=zho",
                "-n",
                str(path),
            ],
            SRT,
        )
        reject(path.stem, "zho mov_text", check.check_captions, ff, path)
        # A null timed-text sample cannot stand in for an actual caption.
        empty = "#media_type 0: subtitle\n#codec_id 0: mov_text\n0, 0, 0, 500000, 2, 0x00000000\n"
        reject("empty-subtitle", "No subtitle payload", check.check_caption_packets, empty)


if __name__ == "__main__":
    main()
