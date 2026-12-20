"""Build a static, navigable Blender reference from the actual game buffers."""

from collections import defaultdict
import csv
import hashlib
import sys
import json
from pathlib import Path
import struct

import bpy
import numpy as np
from mathutils import Vector

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
ASSETS = ROOT / "Play/assets"
ART = ROOT / "Play/art"
ATLAS = "--atlas" in sys.argv
OUT = ROOT / "artifacts" / ("CampusAtlas" if ATLAS else "CampusLandmarks")
BASE = json.loads((HERE / "alignment.json").read_bytes())
X, Z = BASE["origin"]
MATERIALS = {}
STATS = defaultdict(int)
SRGB = np.arange(256, dtype=np.float32) / 255
LINEAR = np.where(SRGB <= 0.04045, SRGB / 12.92, ((SRGB + 0.055) / 1.055) ** 2.4)


def position(x, h, z):
    return Vector((x - X, Z - z, h))


def frame(points, local=False):
    p = points[:, [0, 2, 1]].copy()
    p[:, 1] *= -1
    if not local:
        p[:, 0] -= X
        p[:, 1] += Z
    return np.ascontiguousarray(p)


def collection(name, parent):
    group = bpy.data.collections.new(name)
    parent.children.link(group)
    return group


def shader(key):
    if key in MATERIALS:
        return MATERIALS[key]
    mat = bpy.data.materials.new(key)
    mat.use_nodes = True
    tree = mat.node_tree
    connect = tree.links.new
    main = tree.nodes.get("Principled BSDF")
    main.location = (220, 270)
    tree.nodes.get("Material Output").location = (550, 270)
    main.inputs["Roughness"].default_value = {
        "glass": 0.16,
        "skylight": 0.26,
        "metal": 0.38,
        "water": 0.13,
        "window": 0.26,
        "landmarkglass": 0.24,
    }.get(key, 0.78)
    main.inputs["Metallic"].default_value = 0.30 if key in ("metal", "window") else 0.0
    color = tree.nodes.new("ShaderNodeVertexColor")
    color.layer_name = "Albedo"
    color.location = (-840, 320)
    out = color.outputs[0]

    def multiply(left, right, x, y, factor):
        mix = tree.nodes.new("ShaderNodeMixRGB")
        mix.blend_type = "MULTIPLY"
        mix.location = (x, y)
        mix.inputs[0].default_value = factor
        connect(left, mix.inputs[1])
        connect(right, mix.inputs[2])
        return mix.outputs[0]

    source = "landmark" if key == "landmarkglass" else key
    path = next((p for p in (ART / (source + ".jpg"), ART / (source + ".png")) if p.is_file()), None)
    if path:
        tex = tree.nodes.new("ShaderNodeTexImage")
        tex.location = (-840, 110)
        tex.image = bpy.data.images.get(path.name) or bpy.data.images.load(str(path))
        if not tex.image.packed_file:
            tex.image.pack()
            tex.image.filepath = "//" + path.name
        out = multiply(out, tex.outputs[0], -460, 280, 1.0)
        if key in ("branch", "plane", "signboard"):
            clip = tree.nodes.new("ShaderNodeMath")
            clip.location = (-72, -240)
            clip.operation = "GREATER_THAN"
            clip.inputs[1].default_value = 0.38 if key != "signboard" else 0.45
            connect(tex.outputs["Alpha"], clip.inputs[0])
            connect(clip.outputs[0], main.inputs["Alpha"])
            mat.surface_render_method = "DITHERED"
    if key == "branch":
        tint = tree.nodes.new("ShaderNodeAttribute")
        tint.attribute_type = "INSTANCER"
        tint.attribute_name = "LeafTone"
        tint.location = (-430, 6)
        out = multiply(out, tint.outputs[0], -170, 210, 0.24)
        # Baked leaf cards need a small fill for light passing through the canopy.
        connect(out, main.inputs["Emission Color"])
        main.inputs["Emission Strength"].default_value = 0.68
    if key in ("glass", "skylight"):
        main.inputs["Alpha"].default_value = 0.26 if key == "glass" else 0.52
        mat.surface_render_method = "DITHERED"
    connect(out, main.inputs["Base Color"])
    if key == "glow":
        connect(out, main.inputs["Emission Color"])
        main.inputs["Emission Strength"].default_value = 0.45
    MATERIALS[key] = mat
    return mat


def commit(name, raw, batches, local=False):
    """One object per material/tile or prop prototype with shared geometry."""
    vertices = []
    faces = []
    colors = []
    uvs = []
    mi = []
    normals = []
    count = 0
    mesh = bpy.data.meshes.new(name)
    for i, b in enumerate(batches):
        mat = shader(b["mat"])
        mesh.materials.append(mat)
        n, o = b["count"], b["offset"]
        vertex = np.frombuffer(raw, "<f4", n * 3, o).reshape(-1, 3)
        normal = np.frombuffer(raw, "<f4", n * 3, o + n * 12).reshape(-1, 3)
        uv = np.frombuffer(raw, "<f4", n * 2, o + n * 24).reshape(-1, 2)
        rgb = np.frombuffer(raw, "u1", n * 4, o + n * 32).reshape(-1, 4)
        tri = np.frombuffer(raw, "<u4", b["numIdx"], o + n * 36).reshape(-1, 3)
        assert tri.max() < n and np.isfinite(vertex).all()
        # Some game meshes contain both windings with identical indices.
        # Keep one face in Blender, where materials are two sided.
        if len(tri) > 1:
            clean = np.sort(tri, axis=1).astype(np.int64)
            _, unique = np.unique((clean[:, 0] * n + clean[:, 1]) * n + clean[:, 2], return_index=True)
            STATS["duplicates"] += len(tri) - len(unique)
            tri = tri[np.sort(unique)]
        vertices.append(frame(vertex, local))
        normals.append(frame(normal, True))
        colors.append(LINEAR[rgb])
        uvs.append(uv[tri.reshape(-1)])
        faces.append(tri + count)
        mi.append(np.full(len(tri), i, np.int32))
        count += n
    triangles = np.concatenate(faces).astype(np.int32).reshape(-1)
    nf = len(triangles) // 3
    mesh.vertices.add(count)
    mesh.vertices.foreach_set("co", np.concatenate(vertices).ravel())
    mesh.loops.add(len(triangles))
    mesh.loops.foreach_set("vertex_index", triangles)
    mesh.polygons.add(nf)
    mesh.polygons.foreach_set("loop_start", np.arange(0, nf * 3, 3, dtype=np.int32))
    mesh.polygons.foreach_set("material_index", np.concatenate(mi))
    layer = mesh.uv_layers.new(name="UVMap")
    layer.data.foreach_set("uv", np.concatenate(uvs).ravel())
    color = mesh.color_attributes.new(name="Albedo", type="BYTE_COLOR", domain="POINT")
    rgb = np.concatenate(colors)
    rgb[:, 3] = 1
    color.data.foreach_set("color", rgb.ravel())
    mesh.update(calc_edges=True)
    assert not mesh.validate(verbose=False), name
    mesh.normals_split_custom_set_from_vertices(np.concatenate(normals))
    STATS["prototype_faces" if local else "map_faces"] += nf
    return bpy.data.objects.new(name, mesh)


def instances(obj, items, group):
    """Store per-point orientation and scale, never expand a tree into duplicates."""
    rows = np.asarray(items, dtype=np.float32)
    n = len(rows)
    mesh = bpy.data.meshes.new(obj.name + " · 布点")
    mesh.vertices.add(n)
    mesh.vertices.foreach_set("co", frame(rows[:, :3]).ravel())
    mesh.update()
    scales = rows[:, [4, 6, 5]]
    angles = np.zeros((n, 3), dtype=np.float32)
    angles[:, 2] = -rows[:, 3]
    for key, data in [
        ("Facing", angles),
        ("SizeXYZ", scales),
        ("LeafTone", LINEAR[rows[:, 7:10].astype("u1")]),
    ]:
        field = mesh.attributes.new(key, "FLOAT_VECTOR", "POINT")
        field.data.foreach_set("vector", np.ascontiguousarray(data).ravel())
    target = bpy.data.objects.new(obj.name + " × " + str(n), mesh)
    group.objects.link(target)
    target["count"] = n
    target["prototype"] = obj.name
    group = bpy.data.node_groups.new(obj.name, "GeometryNodeTree")
    group.interface.new_socket(name="Geometry", in_out="INPUT", socket_type="NodeSocketGeometry")
    group.interface.new_socket(name="Geometry", in_out="OUTPUT", socket_type="NodeSocketGeometry")

    def node(type_, x, y):
        v = group.nodes.new(type_)
        v.location = (x, y)
        return v

    link = group.links.new
    part = node("GeometryNodeObjectInfo", -280, 130)
    part.inputs["Object"].default_value = obj
    part.inputs["As Instance"].default_value = True
    pts = node("GeometryNodeInstanceOnPoints", 60, 380)
    link(node("NodeGroupInput", -240, 380).outputs[0], pts.inputs["Points"])
    link(part.outputs["Geometry"], pts.inputs["Instance"])
    for j, (key, name) in enumerate([("Facing", "Rotation"), ("SizeXYZ", "Scale")]):
        attr = node("GeometryNodeInputNamedAttribute", -300 + j * 213, -185)
        attr.data_type = "FLOAT_VECTOR"
        attr.inputs["Name"].default_value = key
        link(attr.outputs["Attribute"], pts.inputs[name])
    link(pts.outputs["Instances"], node("NodeGroupOutput", 340, 380).inputs[0])
    target.modifiers.new("场景实例", "NODES").node_group = group
    STATS["points"] += n
    STATS["point_groups"] += 1


def populate(scene):
    static = collection("01 · 游戏地图", scene.collection)
    green = collection("02 · 行道树与绿化", scene.collection)
    props = collection("03 · 路灯与设施", scene.collection)
    banks = collection("04 · 沿河构件", scene.collection)
    vehicles = collection("05 · 停放车辆", scene.collection)
    boards = collection("06 · 文字标牌", scene.collection)
    proto = collection("99 · 实例母版（保持隐藏）", scene.collection)
    proto.hide_viewport = True
    proto.hide_render = True
    tiles = {}
    for filename in ("terrain", "boards"):
        source = (ASSETS / (filename + ".bin")).read_bytes()
        assert source[:4] == b"N219"
        end = 8 + struct.unpack_from("<I", source, 4)[0]
        data = json.loads(source[8:end])
        STATS["expected_points"] += sum(len(v) for v in data["instances"].values())
        raw = memoryview(source)[end:]
        rows = defaultdict(list)
        for b in data["batches"]:
            if b["lod"] != 0:
                continue
            key = b["group"]
            if key != "world":
                if key in data["instances"]:
                    rows[key].append(b)
                continue
            tile = b["tile"]
            if filename == "boards":
                coll = boards
            else:
                if tile not in tiles:
                    tiles[tile] = collection("地块 " + tile, static)
                coll = tiles[tile]
            item = commit(tile + " · " + b["mat"], raw, [b])
            item["tile"] = tile
            coll.objects.link(item)
            STATS["map_objects"] += 1
        assert set(rows) == set(data["instances"])
        for key, batches in rows.items():
            obj = commit(key, raw, batches, True)
            proto.objects.link(obj)
            dest = props
            if key.startswith(("plane", "osmanthus", "winter", "shrub")):
                dest = green
            elif key.startswith("park"):
                dest = vehicles
            elif key.startswith("river"):
                dest = banks
            instances(obj, data["instances"][key], dest)
    STATS["tiles"] = len(tiles)
    STATS["images"] = len([im for im in bpy.data.images if im.packed_file])


def survey(scene):
    pins = collection("07 · 中苑对照（默认隐藏）", scene.collection)
    pins.hide_viewport = True
    pins.hide_render = True

    def pin(label, p, role):
        obj = bpy.data.objects.new(label, None)
        pins.objects.link(obj)
        obj.empty_display_type = "CIRCLE" if role == "map" else "PLAIN_AXES"
        obj.empty_display_size = 1.8
        obj.show_in_front = True
        obj.show_name = role == "game"
        obj.location = position(p[0], 0.8, p[1])
        obj["gameXZ"] = list(p)
        return obj

    m = np.array(BASE["transform"])
    for c in BASE["controls"]:
        name = c["name"]
        coord = np.asarray(BASE["origin"]) + (np.array(c["pixel"]) - m[2]) @ np.linalg.inv(m[:2])
        a = pin(name + " · " + str(c["residual_m"]) + " m", c["xz"], "game")
        b = pin(name + " · 校图", coord.tolist(), "map")
        a["error_m"] = c["residual_m"]
        b["pixel"] = c["pixel"]
        line = bpy.data.meshes.new(name + " · 偏差")
        line.from_pydata([a.location, b.location], [(0, 1)], [])
        arrow = bpy.data.objects.new(name + " · 偏差", line)
        arrow.show_in_front = True
        pins.objects.link(arrow)
    pin("老水塔 · 校图推算", BASE["tower_xz"], "map")
    pin("老水塔 · 游戏", [-2160.28, 110.10], "game")



def review_layers(scene):
    """Reference curves only. Never count these outlines as another gameplay mesh."""
    root = collection("09 · 校图索引与运动场地（默认隐藏）", scene.collection)
    root.hide_viewport = root.hide_render = True
    zones = {k: collection("楼宇 · " + k, root) for k in ("东苑", "中苑", "西苑", "气象谷")}
    with (HERE / "atlas_links.csv").open(encoding="utf-8-sig", newline="") as f:
        index = {row["code"]: row for row in csv.DictReader(f)}
    campus = json.loads((ASSETS / "campus.json").read_bytes())
    records = {code: (name, height, ring) for name, height, ring, code, *_ in campus["buildings"]}

    def outline(group, label, rings, height, color):
        coords = [p for ring in rings for p in ring]
        x = (min(a for a,b in coords) + max(a for a,b in coords)) * .5
        z = (min(b for a,b in coords) + max(b for a,b in coords)) * .5
        origin = position(x,height,z)
        verts, edges = [], []
        for ring in rings:
            if ring[0] == ring[-1]:
                ring = ring[:-1]
            n = len(verts)
            verts.extend(position(a,height,b) - origin for a,b in ring)
            edges.extend((n+i,n+(i+1)%len(ring)) for i in range(len(ring)))
        mesh = bpy.data.meshes.new(label)
        mesh.from_pydata(verts,edges,[])
        obj = bpy.data.objects.new(label,mesh)
        obj.location = origin
        obj.color = color
        obj.show_in_front = obj.show_name = True
        obj.hide_render = True
        obj["gameXZ"] = [x,z]
        group.objects.link(obj)
        return obj

    for code,row in index.items():
        _,height,ring = records[code]
        label = row["label"]
        caution = not row["official_id"] or row["relation"] == "楼号待核"
        color = (.95,.47,.10,1.) if caution else (.13,.77,.75,1.)
        obj = outline(zones[row["region"]], label, campus["surveyPlans"].get(code, [ring]),height+.42,color)
        for key,val in row.items():
            obj[key] = val
        STATS["survey_buildings"] += 1
    sports = collection("球场 · 仅室外边线", root)
    for kind,ring,*_ in campus["fields"]:
        if kind not in ("soccer","basketball"):
            continue
        STATS[kind] += 1
        name = ("足球" if kind == "soccer" else "篮球") + f" {STATS[kind]:02}"
        on_deck = all(-2260 < x < -2040 and 225 < z < 464 for x,z in ring)
        obj = outline(sports, name, [ring], 3.23 if on_deck else .185, (.94,.68,.27,1.))
        obj["playfield"] = kind
    assert (STATS["survey_buildings"], STATS["basketball"], STATS["soccer"]) == (148, 40, 4)
    scene["survey_sha256"] = hashlib.sha256((ASSETS / "campus.json").read_bytes()).hexdigest()
    scene["atlas_sha256"] = hashlib.sha256((HERE / "atlas_links.csv").read_bytes()).hexdigest()


def studio(scene):
    group = collection("08 · 取景与光照", scene.collection)
    # 36 mm horizontal sensor. Markers switch cameras when scrubbing the timeline.
    views = [
        ("中苑 · 水塔与长望楼", (-2193, 141, 309), (-2089, 10, 156), 40),
        ("老水塔 · 园路", (-2217, 47, 168), (-2135, 18, 118), 29),
        ("基嘉楼 · 藕舫园", (-1925, 75, 289), (-1993, 8, 194), 39),
        ("明德楼 · 德克士 · 尚贤楼", (-1909, 225, 217.01), (-1909, 3, 217), 29),
        ("长望楼 · 信息中心", (-2017.4, 1.76, 180.65), (-2039.9, 10.6, 178.15), 16),
        ("教工与学生活动中心", (-1728, 119, 219), (-1820, 9, 317), 35),
        ("硕园 · 屋面", (-1465, 107, 149), (-1558, 12, 63), 31),
        ("文园 · 屋面", (-3097, 284, 685), (-2973, 12, 339), 35),
        ("全校 · 北向上", (-2112, 2390, 285), (-2112, 0, 285), 31),
        ("信息中心 · 台阶", (-2021.45, 1.71, 179.68), (-2038.78, 6.53, 177.96), 23),
        ("大活 · 西门", (-1860.79, 1.72, 352.41), (-1844.14, 5.41, 350.19), 18),
        ("大活 · 拼色内院", (-1823.45, 2, 353.45), (-1804.33, 4.49, 357.35), 18),
        ("风云剧场 · 正面", (-1980.40, 1.72, 389.92), (-2002.65, 5.49, 393.87), 18),
        ("风云剧场 · 侧厅", (-1986.70, 1.72, 369.67), (-2009.69, 6.6, 388.73), 21),
        ("阅江楼 · 东侧柱廊", (-2914.74, 1.72, 776.04), (-2936.94, 9.01, 770.85), 18),
        ("阅江楼 · 内院", (-2935.23, 2.72, 811.20), (-2946.05, 4.71, 819.20), 19),
        ("揽江楼 · 东门", (-2849.66, 1.72, 885.04), (-2867.27, 9.34, 894.33), 18),
        ("揽江楼 · 北广场", (-2894.50, 1.72, 824.41), (-2907.48, 9.49, 858.45), 21),
        ("西苑 · 双楼与广场", (-2935.87, 111.52, 1007.46), (-2914.86, 14.26, 863.02), 23),
    ]
    if ATLAS:
        views.extend([
            ("中苑 · 主田径场与西看台后方", (-2395, 157, 757), (-2563, 5, 645), 22),
            ("见山园 · 正厅与连廊", (-2579, 1.72, 638.2), (-2609.7, 7.62, 658.5), 19),
            ("主场南侧 · 游泳馆与实验楼", (-2408, 142, 849), (-2571, 8, 790), 23),
            ("西岸 · 天鹅湖与校园", (-2898, 190, 472), (-2660, 4, 278), 28),
            ("西苑 · 场地与球网", (-3154, 166, 711), (-2968, 4, 625), 24),
            ("文园 · 长望西街", (-3044, 1.71, 106.6), (-3030, 3.33, 97), 18),
            ("中苑 · 北侧楼排", (-2390, 240, 475), (-2371, 10, 160), 22),
            ("厚学园 · 折返楼梯", (-2327, 1.72, 715.3), (-2341.2, 6.04, 698), 17),
            ("气象谷 · 临街门廊", (-2093.5, 1.72, 527.4), (-2070, 3.91, 527.6), 18),
            ("东苑 · 体育馆与操场", (-1069, 126, 138), (-1288, 8, 6), 24),
            ("风云赛场 · 篮足分区", (-2051, 138, 473), (-2132, 4, 344), 21),
            ("东苑 · 篮球场", (-1567, 117, 181), (-1669, 3, 88), 26),
            ("沁园 · 风云赛场东侧", (-2146, 89, 377), (-2037, 11, 312), 26),
            ("文园 · 篮球场与滨江服务楼", (-2894, 113, 397), (-2975, 9, 279), 25),
            ("往昔园 · 明德楼东侧", (-1858, 4.8, 215), (-1870, 2.5, 200), 24),
        ])
    for idx, (name, eye, look, mm) in enumerate(views, 1):
        data = bpy.data.cameras.new(name)
        data.lens = mm
        if idx in (4, 9):
            data.type = "ORTHO"
            data.ortho_scale = 278 if idx == 4 else 2780
        data.clip_start = 0.25
        data.clip_end = 7500
        cam = bpy.data.objects.new(f"{idx:02}  " + name, data)
        cam.location = position(*eye)
        cam.rotation_euler = (
            (0, 0, 0)
            if data.type == "ORTHO"
            else (position(*look) - cam.location).to_track_quat("-Z", "Y").to_euler()
        )
        group.objects.link(cam)
        scene.timeline_markers.new(name, frame=idx).camera = cam
        if idx == 1:
            scene.camera = cam
    scene.frame_start = 1
    scene.frame_end = len(views)
    scene.render.resolution_x = 1920
    scene.render.resolution_y = 1080
    scene.render.resolution_percentage = 100
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 16
    scene.cycles.use_denoising = True
    scene.cycles.max_bounces = 3
    scene.cycles.transparent_max_bounces = 12
    scene.cycles.diffuse_bounces = 2
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"
    sun = bpy.data.lights.new("午后", "SUN")
    sun.energy = 3.8
    sun.angle = 0.047
    sun.color = (1.0, 0.852, 0.67)
    ob = bpy.data.objects.new("阳光", sun)
    group.objects.link(ob)
    ob.rotation_euler = Vector((0.97, 0.49, -1.25)).to_track_quat("-Z", "Y").to_euler()
    ob.location = (0, -100, 200)
    scene.world = bpy.data.worlds.new("天光")
    scene.world.use_nodes = True
    bg = scene.world.node_tree.nodes["Background"]
    bg.inputs[0].default_value = (0.68, 0.82, 1.0, 1.0)
    bg.inputs[1].default_value = 0.92
    scene.frame_set(1)
    # Broad diffuse fill under the canopy, where the entrance faces away from the sun.
    lamp = bpy.data.lights.new("入口 · 漫反射补光", "AREA")
    lamp.energy = 315
    lamp.shape = "DISK"
    lamp.size = 14
    lamp.color = (1.0, 0.865, 0.625)
    fill = bpy.data.objects.new("长望楼 · 廊下补光", lamp)
    group.objects.link(fill)
    fill.location = position(-2033, 6.1, 177.4)
    fill.rotation_euler = Vector((-1, -0.17, -0.2)).to_track_quat("-Z", "Y").to_euler()
    for screen in bpy.data.screens:
        for a in screen.areas:
            if a.type != "VIEW_3D":
                continue
            v = a.spaces.active
            v.clip_end = 9000
            v.clip_start = 0.25
            v.overlay.show_overlays = False
            v.shading.type = "MATERIAL"
            v.shading.studiolight_background_alpha = 0
            v.shading.studiolight_intensity = 1.0
            v.region_3d.view_distance = 495
            v.region_3d.view_location = position(-2040, 10, 196)
            v.region_3d.view_rotation = Vector((0.32, 1, -0.87)).to_track_quat("-Z", "Y")
    scene.unit_settings.system = "METRIC"
    scene["originXZ"] = [X, Z]
    scene["credits"] = "© OpenStreetMap contributors · ODbL 1.0 | See Assets.txt"
    scene["help"] = (
        "小键盘 0 看相机。时间线第 11 至 19 帧查看大活、风云剧场、阅江楼和揽江楼。07 集合包含 15 组测图辅助点。"
    )


if __name__ == "__main__":
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.name = "宁六路 219 号 · 校园全景"
    populate(scene)
    print(dict(STATS), flush=True)
    survey(scene)
    if ATLAS:
        review_layers(scene)
    studio(scene)
    if ATLAS:
        scene.frame_set(20)
        scene["help"] += "第20到34帧展示主场、见山园、街区、球场与宿舍。启用09集合和视图叠加，可选中轮廓查看校图编号和核对记录。"
        for screen in bpy.data.screens:
            for a in screen.areas:
                if a.type == "VIEW_3D":
                    v = a.spaces.active.region_3d
                    v.view_distance = 290
                    v.view_location = position(-2563, 5, 645)
                    v.view_rotation = scene.camera.rotation_euler.to_quaternion()
    bpy.context.view_layer.update()
    assert STATS["points"] == STATS["expected_points"] >= 25690 and STATS["images"] >= 20
    OUT.mkdir(exist_ok=True, parents=True)
    scene["map_stats"] = dict(STATS)
    bpy.context.preferences.filepaths.save_version = 0
    target = OUT / "NUIST-World.blend"
    bpy.ops.wm.save_as_mainfile(filepath=str(target), compress=True)
    print("Campus reference saved.", target, target.stat().st_size, flush=True)
