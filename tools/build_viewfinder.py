"""Build the two in-game selection grids from named, clean engine shots.

Run tools/review.ps1 -Suite Frames then pass its capture directory. Never
enumerate the user's screenshots, gallery, profile or photo originals.
"""

import argparse
from pathlib import Path
from PIL import Image, ImageStat
from hashlib import sha256
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
INTERIORS = [f"study{j}room" for j in range(6)] + ["lib05aislefp", "oufanghall", "changwang202"]
PAGES = 3


def atlas(folder, output):
    out = Image.new("RGB", (2048, 3072), (7, 25, 36))
    used = set()

    def cell(key, anchor, size, padding):
        name = key + "-clean.png"
        with Image.open(folder / name) as frame:
            if (
                frame.format != "PNG"
                or frame.width < 1024
                or abs(frame.width / frame.height - 16 / 9) > 0.01
            ):
                raise ValueError("Expected a 16:9 engine shot: " + name)
            win = frame.convert("RGB").resize(size, Image.Resampling.LANCZOS)
        digest = sha256(win.tobytes()).digest()
        if digest in used or max(ImageStat.Stat(win).stddev) < 4:
            raise ValueError("Blank or duplicate view: " + name)
        used.add(digest)
        padded = np.pad(np.asarray(win), (padding, (2, 2), (0, 0)), mode="edge")
        out.paste(Image.fromarray(padded), anchor)

    for page in range(PAGES):
        for k in range(12):
            anchor = ((k % 4) * 512, (page * 3 + k // 4) * 320)
            cell(f"frame1{page + 1}{k + 1}", anchor, (508, 286), (1, 33))
    for j, key in enumerate(INTERIORS):
        cell(key, (224 * j, 2880), (220, 124), (34, 34))
    out.save(output, quality=93, subsampling=0, optimize=True)
    print(len(used), "distinct camera positions in", output.name, output.stat().st_size, "bytes")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "Play/art/viewfinder.jpg")
    args = parser.parse_args()
    atlas(args.folder, args.output)
