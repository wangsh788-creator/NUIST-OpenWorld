"""Stage the game assets without source photos, EXIF, cache, or development paths."""

from pathlib import Path
import sys, shutil, subprocess, json

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / ".work/py"))
from geometry import *
import navigation


def signs(assets=ROOT / "Play/assets", *, reuse_atlas=False):
    if not reuse_atlas:
        subprocess.run(["node", str(ROOT / "tools/signs.cjs")], cwd=ROOT, check=True)
    ids, h = json.loads((ROOT / ".work/boards.json").read_text())
    from survey_sites import VENUES
    cast_names = {"东苑食堂"}
    signage = MapPack()
    k = 0
    for key in ("campus", "transit"):
        meta = json.loads((assets / f"{key}.json").read_text(encoding="utf8"))
        cast_names.update(
            n for n, _, _, code, _ in meta.get("buildings", []) if code in VENUES
        )
        for txt, x, y, z, w, d, yaw, kind, en in meta["signs"]:
            i = ids[k]
            k += 1
            # The plaza entrance has cast metal lettering on the brick fin.
            if key == "campus" and kind == "campus" and txt in cast_names:
                continue
            u = (i % 8) / 8
            v = int(i // 8) * 128 / h
            u1 = u + 0.1246
            u += 0.0004
            v1 = v + 127 / h
            v += 1 / h
            q = signage.at(x, z, "signboard")
            # Ordinary wall signs move with their new frame on the canopy.
            # The metadata remains the door anchor for interaction and routing.
            canopy = key == "campus" and kind == "campus" and y == 4.71 and d == 1.03
            x, z = xz(x, z, yaw, 0, 1.505 if canopy else 0.008)
            vs = [
                pair(xz(x, z, yaw, a * w / 2, 0), y + b * d / 2)
                for a, b in [(-1, -1), (1, -1), (1, 1), (-1, 1)]
            ]
            # The portrait banners are drawn clockwise in a landscape tile.
            uv = (
                (u, 1 - v, u, 1 - v1, u1, 1 - v1, u1, 1 - v)
                if kind == "wenda"
                else (u, 1 - v1, u1, 1 - v1, u1, 1 - v, u, 1 - v)
            )
            q.quad(*vs, 0xFFFFFF, uv)
    if k != len(ids):
        raise ValueError("Stale sign atlas")
    signage.save(assets / "boards.bin")


def stage():
    navigation.bake()
    signs()
    # One allowlist for local rebuilds, clean source checkouts and release
    # packaging. Do not glob the working photo, sound or art directories.
    host = shutil.which("pwsh") or shutil.which("powershell")
    if not host:
        raise RuntimeError("Install PowerShell to run tools/prepare-source.ps1")
    subprocess.run(
        [host, "-NoProfile", "-File", str(ROOT / "tools/prepare-source.ps1")], cwd=ROOT, check=True
    )


if __name__ == "__main__":
    stage()
