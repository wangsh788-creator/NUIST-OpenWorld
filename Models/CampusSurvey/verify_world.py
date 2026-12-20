"""Reopen the full static scene, check evaluated instances and render camera bookmarks."""

from collections import Counter
from pathlib import Path
import csv
import hashlib
import json
import struct
import sys
import bpy

ROOT = Path(__file__).resolve().parents[2]
ATLAS = "--atlas" in sys.argv
OUT = ROOT / "artifacts" / ("CampusAtlas" if ATLAS else "CampusLandmarks")
scene = bpy.context.scene
stats = dict(scene["map_stats"])
cam = {}
assert scene.frame_end == len(scene.timeline_markers) == (34 if ATLAS else 19)
if ATLAS:
    here = Path(__file__).parent
    links = here / "atlas_links.csv"
    assert scene["survey_sha256"] == hashlib.sha256((ROOT / "Play/assets/campus.json").read_bytes()).hexdigest()
    assert scene["atlas_sha256"] == hashlib.sha256(links.read_bytes()).hexdigest()
    with links.open(encoding="utf-8-sig",newline="") as f:
        entries = {r["code"]: r for r in csv.DictReader(f)}
    markers = [obj for obj in scene.objects if "official_id" in obj]
    assert len(markers) == len(entries) == stats["survey_buildings"] == 148
    assert {o["code"] for o in markers} == set(entries)
    for obj in markers:
        assert all(obj[key] == value for key,value in entries[obj["code"]].items())
        assert obj.hide_render and len(obj.data.edges) >= 3
    grounds = Counter(o["playfield"] for o in scene.objects if "playfield" in o)
    assert grounds == {"basketball":40, "soccer":4}
for i in range(1, scene.frame_end + 1):
    scene.frame_set(i)
    assert scene.camera.name.startswith(f"{i:02}  ")
    cam[i] = scene.camera.name.replace("  ", "-").replace(" · ", "-")
    assert (scene.camera.data.type == "ORTHO") == (i in (4, 9))
scene.frame_set(1)
with (ROOT / "Play/assets/terrain.bin").open("rb") as f:
    assert f.read(4) == b"N219"
    data = json.loads(f.read(struct.unpack("<I", f.read(4))[0]))
with (ROOT / "Play/assets/boards.bin").open("rb") as f:
    assert f.read(4) == b"N219"
    boards = json.loads(f.read(struct.unpack("<I", f.read(4))[0]))
    assert set(data["instances"]).isdisjoint(boards["instances"])
    data["instances"].update(boards["instances"])
graph = bpy.context.evaluated_depsgraph_get()
rows = Counter(obj.object.name for obj in graph.object_instances if obj.is_instance)
assert rows == {k: len(v) for k, v in data["instances"].items()}, rows
assert sum(rows.values()) == stats["points"] and len(rows) == stats["point_groups"]
packed = [im for im in bpy.data.images if im.type == "IMAGE" and im.source == "FILE"]
assert len(packed) == stats["images"] and all(im.packed_file and im.size[0] > 0 for im in packed)
assert any(i.name == "landmark.jpg" for i in packed)
details = {
    "geometry": stats,
    "cameras": cam,
    "textures": sorted(i.name for i in packed),
    "instances": dict(sorted(rows.items())),
}
(OUT / "全景校验.json").write_text(json.dumps(details, ensure_ascii=False, indent=2), encoding="utf-8")
print("Verified world", stats, flush=True)
if "--render-all" in sys.argv or "--render-sites" in sys.argv or "--render-atlas" in sys.argv:
    dest = OUT / "Blender预览"
    dest.mkdir(exist_ok=True)
    scene.render.image_settings.file_format = "JPEG"
    scene.render.image_settings.quality = 96
    order = list(range(20 if "--render-atlas" in sys.argv else 11, scene.frame_end + 1))
    if "--render-all" in sys.argv:
        order.extend(range(1, 11))
    for i in order:
        scene.frame_set(i)
        scene.render.filepath = str(dest / (cam[i] + ".jpg"))
        bpy.ops.render.render(write_still=True)
        print("Rendered", cam[i], flush=True)
