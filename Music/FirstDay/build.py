"""Create the original 60-second First Day trailer from local game captures."""

import argparse
import csv
import shutil
import sys
from dataclasses import dataclass
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.extend(str(x) for x in [ROOT / ".work/py", ROOT / "tools", ROOT / "Music/Cloudbreak/src"])


@dataclass(frozen=True)
class Shot:
    start: int
    length: int
    source: str
    first: int
    subject: str


def cutlist():
    with (HERE / "shots.csv").open(encoding="utf-8-sig", newline="") as f:
        shots = [
            Shot(int(x["out_frame"]), int(x["frames"]), x["source"], int(x["in_frame"]), x["subject"])
            for x in csv.DictReader(f)
        ]
    pos = 0
    for shot in shots:
        if shot.start != pos or shot.length <= 0:
            raise ValueError(f"Check timeline at {pos}")
        pos += shot.length
    if pos != 1800:
        raise ValueError("Expected a 60 s timeline")
    return shots


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--out", type=Path, default=ROOT / ".work/first-day")
    p.add_argument("--ffmpeg")
    for tag, sub in [
        ("a", "trailer-final101"),
        ("b", "frames-reel8"),
        ("n", "trailer-arch11A"),
        ("p", "trailer-spring11A"),
        ("s", "trailer-story11A"),
    ]:
        p.add_argument("--" + tag, type=Path, default=ROOT / ".work" / sub)
    p.add_argument("--stage", choices=["all", "score", "mix", "proof", "film", "check"], default="all")
    args = p.parse_args()
    dest = args.out.resolve()
    if dest == HERE or HERE in dest.parents:
        raise ValueError("Use a separate output directory")
    dest.mkdir(parents=True, exist_ok=True)
    sources = {k.upper(): getattr(args, k) for k in "abnps"}
    shots = cutlist()
    stage = args.stage
    if stage in ("all", "score"):
        from music import compose

        compose(dest)
        if stage == "score":
            return
    ff = args.ffmpeg or shutil.which("ffmpeg")
    if not ff:
        import imageio_ffmpeg

        ff = imageio_ffmpeg.get_ffmpeg_exe()
    if stage in ("all", "mix"):
        from soundtrack import mix

        mix(dest, shots, sources, ff)
    if stage in ("all", "proof", "film"):
        from picture import Movie

        film = Movie(dest, shots, sources, ff)
        if stage == "proof":
            film.proof()
        else:
            film.encode()
    if stage in ("all", "film", "check"):
        from verify import verify

        verify(dest, ff, shots)


if __name__ == "__main__":
    main()
