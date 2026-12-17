"""Rebuild the 44-second gameplay cut from three local Unreal takes."""

import argparse
import csv
import shutil
import sys
from dataclasses import dataclass
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.extend(str(p) for p in (ROOT / ".work/py", ROOT / "tools", ROOT / "Music/Cloudbreak/src"))


@dataclass(frozen=True)
class Shot:
    start: int
    count: int
    src: str
    first: int
    sound: int | None
    subject: str


def cuts():
    with (HERE / "shots.csv").open(encoding="utf-8-sig", newline="") as f:
        for row in csv.DictReader(f):
            yield Shot(
                int(row["out_frame"]),
                int(row["frames"]),
                row["source"],
                int(row["in_frame"]),
                int(row["audio_A"]) if row["audio_A"] else None,
                row["subject"],
            )


def ffmpeg(custom):
    if custom:
        exe = shutil.which(custom)
        if not exe:
            raise FileNotFoundError(custom)
        return exe
    exe = shutil.which("ffmpeg")
    if exe:
        return exe
    import imageio_ffmpeg

    return imageio_ffmpeg.get_ffmpeg_exe()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--a", type=Path, default=ROOT / ".work/trailer-final101", help="90s game take with mix.wav"
    )
    parser.add_argument(
        "--b", type=Path, default=ROOT / ".work/frames-reel8", help="150s gameplay take"
    )
    parser.add_argument(
        "--new", type=Path, default=ROOT / ".work/trailer-spring11A", help="five 3s postcards"
    )
    parser.add_argument(
        "--out", type=Path, default=ROOT / ".work/after-class", help="local render directory"
    )
    parser.add_argument("--ffmpeg", help="FFmpeg executable with libx264 and AAC")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--score-only", action="store_true")
    mode.add_argument("--check-only", action="store_true")
    opt = parser.parse_args()
    dest = opt.out.resolve()
    if dest == HERE or HERE in dest.parents:
        raise ValueError("Choose a working folder outside the source tree")
    dest.mkdir(parents=True, exist_ok=True)
    movie = dest / "spring.mp4"
    if not opt.check_only and not opt.score_only and movie.exists():
        raise FileExistsError("Choose a new --out folder or use --check-only")
    if opt.score_only:
        from music import compose

        compose(dest)
        return
    ff = ffmpeg(opt.ffmpeg)
    shots = list(cuts())
    pos = 0
    for shot in shots:
        if shot.start != pos or shot.count <= 0 or shot.first < 0:
            raise ValueError(f"Invalid cut at {pos}")
        pos += shot.count
    if pos != 1320 or len(shots) != 23:
        raise ValueError("Expected 23 shots, 1320 frames")
    if not opt.check_only:
        sources = {"A": opt.a, "B": opt.b, "N": opt.new}
        frames = [
            (shot.start + j, sources[shot.src] / f"frame_{shot.first + j:05d}.png")
            for shot in shots
            for j in range(shot.count)
        ]
        for path in [opt.a / "mix.wav", *(p for _, p in frames)]:
            if not path.is_file():
                raise FileNotFoundError(path)
        from audio import mix
        from picture import render

        from music import compose

        compose(dest)
        mix(dest, ff, opt.a / "mix.wav", shots)
        render(dest, ff, frames, movie)
    from verify import verify

    verify(dest, ff, movie, shots)


if __name__ == "__main__":
    main()
