"""Blender round-trip and convenient textured inspection scene, separate from the source layer."""

from pathlib import Path
import json
import sys
import bpy
from mathutils import Vector

OUT = Path(__file__).resolve().parents[2] / "artifacts/CampusLandmarks"
data = Path(sys.argv[sys.argv.index("--") + 1])
meta = json.loads((data / "meta.json").read_bytes())
counts = {}
for group in meta["after"]:
    counts[group["key"]] = counts.get(group["key"], 0) + group["indices"] // 3
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(OUT / "NUIST-Campus.glb"), merge_vertices=False)
scene = bpy.context.scene
scene.name = "宁六路 219 号"
scene.unit_settings.system = "METRIC"
scene["readme"] = (
    "实机建筑外壳与贴图，仅作整体检查。游戏的增量源模型请打开 NUIST-Sites.blend。长望塔是局部坐标原点。"
)
meshes = [o for o in scene.objects if o.type == "MESH"]
assert len(meshes) == len(counts)
collections = {}
for name in ("01  水塔公园", "02  中苑", "03  硕园", "04  文园", "05  大活与剧场", "06  阅江与揽江"):
    col = bpy.data.collections.new(name)
    scene.collection.children.link(col)
    collections[name[:2]] = col
for o in meshes:
    key = o["siteKey"]
    assert len(o.data.polygons) == counts[key], (o.name, len(o.data.polygons), counts[key])
    if key in ("862952689", "862952697"):
        zone = "05"
    elif key in ("1114843833", "685183294"):
        zone = "06"
    elif o.name.startswith("文"):
        zone = "04"
    elif o.name.startswith("硕"):
        zone = "03"
    elif key in ("radar", "tower-west", "park"):
        zone = "01"
    else:
        zone = "02"
    for old in list(o.users_collection):
        old.objects.unlink(o)
    collections[zone].objects.link(o)
    o.select_set(False)
    if key == "tower-west":
        bpy.context.view_layer.objects.active = o
        o.select_set(True)
    assert not o.data.validate(verbose=False), o.name
images = [i for i in bpy.data.images if i.type == "IMAGE" and i.source == "FILE"]
assert len(images) == len(meta["textures"]), [i.name for i in images]
for image in images:
    if not image.packed_file:
        image.pack()
    assert image.packed_file and image.size[0] > 0
for s in bpy.data.screens:
    for a in s.areas:
        if a.type != "VIEW_3D":
            continue
        v = a.spaces.active
        v.clip_end = 7000
        v.overlay.show_overlays = False
        v.shading.type = "MATERIAL"
        v.shading.studiolight_background_alpha = 0
        v.shading.studiolight_intensity = 1.0
        v.region_3d.view_distance = 115
        v.region_3d.view_location = Vector((-26, -4, 14))
        v.region_3d.view_rotation = Vector((0.66, 1.22, -0.70)).to_track_quat("-Z", "Y")
scene.view_settings.view_transform = "Standard"
bpy.context.view_layer.update()
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.wm.save_as_mainfile(filepath=str(OUT / "NUIST-Game.blend"), compress=True)
print(
    "GLB OK",
    len(meshes),
    "objects,",
    sum(counts.values()),
    "triangles,",
    len(images),
    "textures packed.",
)
