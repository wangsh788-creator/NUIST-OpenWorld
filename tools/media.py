"""Prepare runtime textures and the 49 authorised campus aerials. Discard EXIF/XMP."""

from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import json, subprocess, sys, shutil

root = Path(__file__).resolve().parents[1]
cache = root / ".work"
ffmpeg = next((cache / "py/imageio_ffmpeg/binaries").glob("*.exe"), shutil.which("ffmpeg"))
out = root / "Play" / "art"
out.mkdir(exist_ok=True, parents=True)
album = out / "LocalPhotos"
album.mkdir(exist_ok=True)
maps = {
    "asphalt": "asphalt_02_Diffuse",
    "tarmac": "aerial_asphalt_01_Diffuse",
    "paving": "pavement_02_Diffuse",
    "slabs": "pavement_03_Diffuse",
    "plaster": "concrete_wall_007_Diffuse",
    "cement": "concrete_floor_02_Diffuse",
    "bark": "bark_willow_02_Diffuse",
    "grass": "grass_path_2_Diffuse",
    "meadow": "aerial_grass_rock_Diffuse",
    "brick": "red_brick_Diffuse",
    "leaf": "island_tree_02_leaves_diff",
    "leaf_a": "island_tree_02_leaves_alpha",
    "ash": "tree_small_02_leaves_diff",
    "ash_a": "tree_small_02_leaves_alpha",
    "bush": "shrub_01_Diffuse",
    "bush_a": "shrub_01_Alpha",
    "day": "kloofendal_48d_partly_cloudy_puresky_tonemapped",
    "sunset": "kloppenheim_06_puresky_tonemapped",
    "cloudy": "pizzo_pernice_puresky_tonemapped",
}
maps["grass"] = "leafy_grass_Diffuse"


def prepare(job):
    source, dest, sz = job
    if dest.exists() and dest.stat().st_size > 0 and source.stat().st_mtime < dest.stat().st_mtime:
        return
    args = [
        str(ffmpeg),
        "-nostdin",
        "-loglevel",
        "error",
        "-hide_banner",
        "-y",
        "-threads",
        "2",
        "-i",
        str(source),
        "-map_metadata",
        "-1",
        "-frames:v",
        "1",
        "-vf",
        f"scale={sz}:-2:flags=lanczos",
        "-q:v",
        "3",
        "-threads",
        "2",
        str(dest),
    ]
    subprocess.run(args, check=True)
    print(dest.name, dest.stat().st_size, flush=True)


def main():
    jobs = [
        (
            cache / "materials" / (src + ".jpg"),
            out / (k + ".jpg"),
            4096 if "tonemapped" in src else (512 if k[:3] in ["lea", "ash", "bus"] else 1024),
        )
        for k, src in maps.items()
    ]
    with ThreadPoolExecutor(max_workers=2) as pool:
        list(pool.map(prepare, jobs))
    if (cache / "photos.json").exists():
        index = json.loads((cache / "photos.json").read_text(encoding="utf8"))
        assert len(index) == 49 and all(item["isNear"] for item in index)
        for i in range(49):
            src = Path(index[i]["path"])
            if src.is_file():
                prepare((src, album / ("%02d.jpg" % i), 2304 if i in [27, 47, 43] else 1600))


if __name__ == "__main__":
    main()
