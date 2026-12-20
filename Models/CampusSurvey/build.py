"""Run inside Blender 4.5, in background. See README.md for the update workflow."""

from pathlib import Path
from math import atan2, pi
import sys
import re
import json
import bpy
from mathutils import Vector

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUT = ROOT / "artifacts/CampusLandmarks"
sys.path.insert(0, str(HERE))
sys.dont_write_bytecode = True
from mesh import Site, Wall
from central import jijia, qiming, staff, BUILDINGS
from venue import Venue
from student import student
from theatre import theatre
from yuejiang import yuejiang
from lanjiang import lanjiang
from halls import east, west, SHUOYUAN
from tower import old_tower

TOWER = "tower-west"
BUILD = {
    "862952700": jijia,
    "1114839563": qiming,
    "862952690": staff,
    "862952689": student,
    "862952697": theatre,
    "1114843833": yuejiang,
    "685183294": lanjiang,
    TOWER: old_tower,
}
ORIGIN = (-2106.5211, 122.1347)
VENUES = {
    "862952689": (3, 14.31),
    "862952697": (2, 16.92),
    "1114843833": (6, 23.52),
    "685183294": (6, 23.52),
}


def sites():
    source = json.loads((ROOT / "Play/assets/campus.json").read_text(encoding="utf-8"))
    for name, h, ring, code, inside in source["buildings"]:
        model = BUILD.get(code)
        if code in SHUOYUAN:
            model = east
        elif re.fullmatch("文[苑园][0-9]+[幢栋]", name):
            model = west
        if not model:
            continue
        assert inside
        levels, h = VENUES.get(code, BUILDINGS.get(code, (0, h)))
        m = (Venue if code in VENUES else Site)(code, name, h, ring)
        model(m)
        yield m, levels
    fit = json.loads((HERE / "alignment.json").read_text(encoding="utf-8"))
    x, z = fit["tower_xz"]
    # Keep the base clear of the existing trunks along the north footpath.
    m = Site(TOWER, "老水塔", 0, [], centre=(round(x, 2), round(z + 3.26, 2)))
    old_tower(m)
    yield m, 0


def linear(c):
    c /= 255
    return c / 12.92 if c < 0.04045 else ((c + 0.055) / 1.055) ** 2.4


materials = {}


def material(col, surface):
    key = col, surface
    if key in materials:
        return materials[key]
    mat = bpy.data.materials.new(f"{surface} #{col:06X}")
    mat.diffuse_color = (
        *(linear((col >> b) & 255) for b in (16, 8, 0)),
        0.28 if surface == "glass" else 1,
    )
    mat.roughness = 0.23 if surface in ("glass", "night") else 0.74
    mat["sRGB"] = col
    if surface in ("landmark", "night", "glass"):
        mat.use_nodes = True
        nodes, links = mat.node_tree.nodes, mat.node_tree.links
        shader = nodes.get("Principled BSDF")
        shader.inputs["Roughness"].default_value = mat.roughness
        if surface == "glass":
            shader.inputs["Base Color"].default_value = mat.diffuse_color
            shader.inputs["Alpha"].default_value = 0.28
            mat.surface_render_method = "BLENDED"
        else:
            tex = nodes.new("ShaderNodeTexImage")
            tex.location = (-840, 245)
            tex.image = bpy.data.images.load(str(ROOT / "Play/art/landmark.jpg"), check_existing=True)
            if not tex.image.packed_file:
                tex.image.pack()
            mix = nodes.new("ShaderNodeMixRGB")
            mix.location = (-485, 245)
            mix.blend_type = "MULTIPLY"
            mix.inputs[0].default_value = 1
            mix.inputs[2].default_value = mat.diffuse_color
            links.new(tex.outputs[0], mix.inputs[1])
            links.new(mix.outputs[0], shader.inputs["Base Color"])
    materials[key] = mat
    return mat


def mesh_object(part, faces, coll, parent, surface="solid"):
    points, indices, polys, colors = {}, [], [], {}
    # Connected bays share the end cap. Remove the two inward-facing caps
    # before creating Blender polygons, keeping a single copy of outside faces.
    seen = {}
    loops = []
    for col, coords, *extras in faces:
        poly = [points.setdefault(tuple(round(a, 5) for a in p), len(points)) for p in coords]
        if len(set(poly)) != len(poly) or len(poly) < 3:
            raise ValueError(f"Zero area in {part}")
        key = frozenset(poly)
        if key in seen:
            prior = seen[key]
            other = polys[prior]
            if other and other[other.index(poly[0]) - 1] == poly[1]:
                polys[prior] = None
            continue
        seen[key] = len(polys)
        indices.append(colors.setdefault(col, len(colors)))
        polys.append(poly)
        loops.append(extras[0] if extras else None)
    loops = [uv for uv, p in zip(loops, polys) if p]
    indices = [i for i, p in zip(indices, polys) if p]
    polys = [p for p in polys if p]
    mesh = bpy.data.meshes.new(part)
    mesh.from_pydata(list(points), [], polys)
    mesh.update(calc_edges=True)
    if mesh.validate():
        raise RuntimeError(f"Invalid Blender topology in {part}")
    for col in colors:
        mesh.materials.append(material(col, surface))
    mesh.polygons.foreach_set("material_index", indices)
    if surface in ("landmark", "night"):
        uv = mesh.uv_layers.new(name="Architectural")
        for poly, points_uv in zip(mesh.polygons, loops, strict=True):
            for loop, p in zip(poly.loop_indices, points_uv, strict=True):
                uv.data[loop].uv = p
    if part.endswith("砖筒与收分"):
        # The cylindrical seam lies at the edge of sector 0. Four sectors
        # share one brick UV tile, with a fresh course at each joint.
        uv = mesh.uv_layers.new(name="ZhongyuanBrick")
        for poly in mesh.polygons:
            pts = [mesh.vertices[mesh.loops[i].vertex_index].co for i in poly.loop_indices]
            x, y, _ = pts[0]
            sector = round(atan2(y, x) * 24 / pi + 0.5) % 4
            u0, u1 = sector / 4, (sector + 1) / 4
            for i, (u, v) in zip(poly.loop_indices, [(u0, 0), (u1, 0), (u1, 1), (u0, 1)]):
                uv.data[i].uv = ((4.5 + 503 * u) / 2048, (4.5 + 503 * v) / 2048)
    obj = bpy.data.objects.new(part, mesh)
    obj.parent = parent
    coll.objects.link(obj)
    return obj


def reference(m):
    # Projection of existing game massing. Never exported to the game layer.
    core = Site(m.code, m.name, m.h, m.ring)
    core.part = "轮廓参考"
    core.top(m.p, m.h, 0x898D8B)
    for i, b in enumerate(m.p):
        a = m.p[i - 1]
        f = Wall(core, a, b)
        if m.code not in BUILDINGS:
            f.plane(0, f.w, 0, m.h, 0xEAE6DA)
            levels = round(m.h / 3.26)
            count = max(1, round(f.w / 3.67))
            for level in range(levels):
                for j in range(count):
                    u = (j + 0.5) * f.w / count
                    h = level * m.h / levels
                    f.plane(u - 1.04, u + 1.04, h + 1.06, h + 2.55, 0x536977, 0.015)
        f.band(0, f.w, m.h - 0.208, m.h + 0.578, 0xD0CDC0, 0.125, base=-0.172)
    return core.parts[core.part]


def build():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.render.engine = "BLENDER_EEVEE_NEXT"
    scene["origin_xz"] = list(ORIGIN)
    scene["note"] = "局部原点为长望塔。浅色参考体不写入游戏。编辑后用 bake_blender.py 重新烘焙。"
    for m, levels in sites():
        coll = bpy.data.collections.new(m.name)
        scene.collection.children.link(coll)
        parent = bpy.data.objects.new(m.name, None)
        coll.objects.link(parent)
        parent.location = (m.anchor[0] - ORIGIN[0], ORIGIN[1] - m.anchor[1], 0)
        parent.rotation_euler.z = -m.yaw
        parent.empty_display_size = 1.2
        parent["site"] = m.code
        parent["source"] = json.dumps(
            dict(
                name=m.name,
                ring=m.ring,
                h=m.h,
                storeys=levels,
                anchor=m.anchor,
                yaw=m.yaw,
                contacts=m.contacts,
                panes=[] if m.code in VENUES else m.panes,
                **({"layout": m.layout} if m.code in VENUES else {}),
            ),
            ensure_ascii=False,
        )
        for part, faces in m.parts.items():
            surface = m.surfaces.get(part, "solid") if m.code in VENUES else "solid"
            obj = mesh_object(m.name + " · " + part, faces, coll, parent, surface)
            if m.code in VENUES:
                obj["surface"] = surface
        if m.code in VENUES:
            if m.panes:
                panes = mesh_object(
                    m.name + " · 夜窗", [(q[4], q[:4], q[5]) for q in m.panes], coll, parent, "night"
                )
                panes["surface"] = "night"
        elif m.p:
            proxy = mesh_object(m.name + " · 原建筑参考", reference(m), coll, parent)
            proxy["proxy"] = True
            proxy.hide_select = True
        if m.code == "862952689":
            for child in parent.children:
                child.select_set(True)
            bpy.context.view_layer.objects.active = parent
    for s in bpy.data.screens:
        for area in s.areas:
            if area.type != "VIEW_3D":
                continue
            v = area.spaces.active
            v.clip_end = 5000
            v.overlay.show_extras = False
            v.shading.type = "SOLID"
            v.shading.color_type = "MATERIAL"
            v.shading.show_cavity = True
            v.shading.cavity_type = "WORLD"
            v.region_3d.view_distance = 67
            v.region_3d.view_location = Vector((267.51, -229.45, 5.45))
            v.region_3d.view_rotation = Vector((2.62, 1.15, -0.59)).to_track_quat("-Z", "Y")
    bpy.context.view_layer.update()
    OUT.mkdir(exist_ok=True, parents=True)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=str(OUT / "NUIST-Sites.blend"), compress=True)


if __name__ == "__main__":
    build()
    from bake_blender import export

    export()
