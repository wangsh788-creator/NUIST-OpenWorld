"""Recreate the 3D campus comparison from an actual Windows game build.

Run after packaging. Each run has isolated game settings and saves. Only replace
the review images once the entire set, map identity and in-game checks pass.
"""
from pathlib import Path
import argparse
import hashlib
import json
import re
import shutil
import subprocess
from tempfile import TemporaryDirectory

import campus_atlas as atlas


def file_digest(path):
    with path.open("rb") as file:
        return hashlib.file_digest(file, "sha256").hexdigest()


def camera_list():
    blocks = atlas.scope(json.loads((atlas.ASSETS / "campus.json").read_bytes()))
    cameras = atlas.read_table("atlas_cameras.csv", "code")
    if blocks.keys() != cameras.keys():
        raise ValueError("Missing or unknown building camera")
    buildings = {row["shot"]: Path("楼宇实机", code + ".png") for code, row in cameras.items()}
    if len(buildings) != len(cameras):
        raise ValueError("Duplicate building camera")
    features = {
        key: Path("实机核对", row["label"] + ".png")
        for key, row in atlas.read_table("atlas_views.csv", "shot").items()
    }
    for shot, output in [*features.items(), *buildings.items()]:
        if not re.fullmatch(r"[\w-]+", shot) or len(output.parts) != 2 or ".." in output.parts:
            raise ValueError(f"Invalid shot {shot} or destination {output}")
    if len(set(features.values())) != len(features):
        raise ValueError("Duplicate view label")
    return features, buildings


def shoot(exe, folder, shots, verify):
    folder.mkdir()
    log = folder / "review.log"
    width = 1600 if verify else 1280
    controls = [
        "-unattended", "-NoSplash", "-RenderOffscreen", "-NoCrashDialog", "-NoSound", "-NoScreenMessages",
        "-windowed", f"-ResX={width}", f"-ResY={width * 9 // 16}", "-ForceRes", "-NingTest",
        "-NingShots=" + ",".join(shots), "-NingHold=18" if verify else "-NingHold=13",
        "-NoVSync", f"-NingDir={folder}", f"-UserDir={folder / 'User'}", f"-abslog={log}",
    ]
    if verify:
        controls.append("-NingVerify")
    print(f"Launching {len(shots)} views in {folder.name}", flush=True)
    startup = subprocess.STARTUPINFO()
    startup.dwFlags |= subprocess.STARTF_USESHOWWINDOW
    startup.wShowWindow = subprocess.SW_HIDE
    subprocess.run([str(exe), *controls], cwd=atlas.ROOT, startupinfo=startup, check=True)
    text = log.read_text("utf-8-sig", errors="replace")
    if verify and (not re.search(r"VERIFY DONE \d+ checks 0 errors", text) or "VERIFY BAD" in text):
        raise RuntimeError("Game verification failed")
    if f"REVIEW COMPLETE {len(shots)} captures" not in text:
        raise RuntimeError("Incomplete camera sequence")
    for shot in shots:
        png = folder / (shot + ".png")
        with png.open("rb") as f:
            head = f.read(24)
        if head[:8] != b"\x89PNG\r\n\x1a\n" or int.from_bytes(head[16:20], "big") != width:
            raise ValueError(f"Bad capture {shot}")
    print(next((row for row in text.splitlines() if "VERIFY DONE" in row), f"{folder.name} OK"), flush=True)


def capture(exe, dest):
    campus = exe.parent / "Ningliu/Content/Campus"
    for name in ("assets/campus.json", "assets/routes.dat", "assets/terrain.bin", "assets/boards.bin",
                 "art/signboard.png", "art/map.png"):
        if file_digest(campus / name) != file_digest(atlas.ROOT / "Unreal/Content/Campus" / name):
            raise RuntimeError("Package and staged game differ for " + name)
    if file_digest(campus / "assets/campus.json") != file_digest(atlas.ASSETS / "campus.json"):
        raise RuntimeError("Package uses a different world")
    scenes, buildings = camera_list()
    work = atlas.ROOT / ".work"
    work.mkdir(exist_ok=True)
    with TemporaryDirectory(prefix="campus-cameras-", dir=work) as run:
        root = Path(run)
        files = []
        for group, cameras in (("views", scenes), ("building", buildings)):
            size = len(scenes) if group == "views" else 25
            for start in range(0, len(cameras), size):
                batch = list(cameras)[start:start + size]
                sub = root / (group + str(start // size))
                shoot(exe, sub, batch, group == "views")
                files.extend((sub / (k + ".png"), dest / cameras[k]) for k in batch)
        for source, target in files:
            target.parent.mkdir(exist_ok=True, parents=True)
            shutil.copyfile(source, target)
    atlas.build(atlas.ASSETS, dest, True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, default=atlas.ROOT / "artifacts/Windows/Ningliu.exe")
    parser.add_argument("--out", type=Path, default=atlas.DEST)
    args = parser.parse_args()
    capture(args.exe.resolve(strict=True), args.out.resolve())
