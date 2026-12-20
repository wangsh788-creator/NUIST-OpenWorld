"""Export evaluated parts from the current .blend, excluding reference objects."""

from pathlib import Path
import gzip
import json
from math import isclose
import bpy

HERE = Path(__file__).resolve().parent


def rgb24(mat):
    def srgb(c):
        return round(255 * max(0, min(1, 12.92 * c if c < 0.0031308 else 1.055 * c ** (1 / 2.4) - 0.055)))

    return sum(srgb(c) << b for c, b in zip(mat.diffuse_color[:3], (16, 8, 0)))


def export():
    graph = bpy.context.evaluated_depsgraph_get()
    data = {}
    for root in sorted(bpy.context.scene.objects, key=lambda obj: obj.name):
        if "site" not in root:
            continue
        code = root["site"]
        entry = json.loads(root["source"])
        origin = bpy.context.scene["origin_xz"]
        for a, b in zip(
            (*root.location, root.rotation_euler.z, *root.scale),
            (entry["anchor"][0] - origin[0], origin[1] - entry["anchor"][1], 0, -entry["yaw"], 1, 1, 1),
        ):
            if not isclose(a, b, abs_tol=0.0002):
                raise ValueError(
                    "Edit meshes only. Moving the parent would desync its footprint: " + code
                )
        data[code] = entry
        parts = []
        for child in sorted(root.children, key=lambda obj: obj.name):
            if child.type != "MESH" or child.get("proxy", False):
                continue
            obj = child.evaluated_get(graph)
            mesh = obj.to_mesh()
            mesh.calc_loop_triangles()
            xf = root.matrix_world.inverted() @ obj.matrix_world
            verts = [[round(x, 5) for x in xf @ v.co] for v in mesh.vertices]
            surface = child.get("surface", "solid")
            if surface == "night":
                uv = mesh.uv_layers["Architectural"]
                for face in mesh.polygons:
                    if len(face.vertices) != 4 or face.area < 1e-6:
                        raise ValueError("Night window needs four corners in " + child.name)
                    entry["panes"].append(
                        [
                            *(verts[i] for i in face.vertices),
                            rgb24(mesh.materials[face.material_index]),
                            [round(v, 7) for i in face.loop_indices for v in uv.data[i].uv],
                        ]
                    )
                obj.to_mesh_clear()
                continue
            tris = []
            for tri in mesh.loop_triangles:
                if tri.area < 1e-7:
                    raise ValueError("Degenerate triangle in " + child.name)
                mat = mesh.materials[tri.material_index]
                col = rgb24(mat)
                tris.append([*tri.vertices, col])
            part = dict(name=child.name.split(" · ")[-1], v=verts, t=tris)
            if surface != "solid":
                part["mat"] = surface
            uv = (
                mesh.uv_layers["Architectural"]
                if surface == "landmark"
                else mesh.uv_layers.get("ZhongyuanBrick")
            )
            if uv is not None:
                part["uv"] = [
                    [round(v, 7) for i in tri.loops for v in uv.data[i].uv] for tri in mesh.loop_triangles
                ]
                limit = 0.999 if surface == "landmark" else 0.249
                if any(not 0.001 <= v <= limit for row in part["uv"] for v in row):
                    raise ValueError("UV escaped the material tile")
            parts.append(part)
            obj.to_mesh_clear()
        entry["parts"] = parts
    assert len(data) == 32, len(data)
    raw = json.dumps(data, ensure_ascii=False, separators=(",", ":"), allow_nan=False).encode()
    path = HERE / "structures.json.gz"
    path.write_bytes(gzip.compress(raw, compresslevel=9, mtime=0))
    print(
        "Survey:",
        len(data),
        "sites,",
        sum(len(p["t"]) for v in data.values() for p in v["parts"]),
        "triangles,",
        path.stat().st_size,
        "bytes",
    )


if __name__ == "__main__":
    export()
