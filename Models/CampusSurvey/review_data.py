"""Clip real N219 batches to the comparison sites. No UE dependency."""

from pathlib import Path
import argparse
import sys
import gzip
import json
import struct

import numpy as np
import shapely as sh

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
ASSETS = ROOT / "Play/assets"
sys.path.insert(0, str(ROOT / "tools"))
from survey_sites import VENUES, park_paths, projector


def get_data(path):
    with path.open("rb") as f:
        tag, offset = struct.unpack("<4sI", f.read(8))
        assert tag == b"N219"
        header = json.loads(f.read(offset))
    blob = np.memmap(path, mode="r", dtype="u1")
    for rec in header["batches"]:
        if (
            rec["group"] != "world"
            or rec["lod"] != 0
            or rec["mat"]
            not in {
                "solid",
                "metal",
                "window",
                "college",
                "office",
                "dorm",
                "glow",
                "glass",
                "landmark",
                "landmarkglass",
                "changwang",
                "zhongyuan",
                "signboard",
            }
        ):
            continue
        n = rec["count"]
        base = 8 + offset + rec["offset"]

        def read_verts(ofs, size, dtype="<f4"):
            return np.frombuffer(blob, dtype, n * size, base + n * ofs).reshape(n, size)

        xyz = read_verts(0, 3)
        tri = np.frombuffer(blob, "<u4", rec["numIdx"], base + n * 36).reshape(-1, 3)
        yield rec, xyz, read_verts(12, 3), read_verts(24, 2), read_verts(32, 4, "u1"), tri


def collect(path, polygons):
    payload = bytearray()
    groups = []
    for rec, xyz, normal, uv, col, tri in get_data(path):
        x, y, z, X, Y, Z = rec["bounds"]
        area = sh.box(x, z, X, Z)
        keys = [k for k, poly in polygons.items() if sh.intersects(poly, area)]
        if not keys:
            continue
        centroids = xyz[tri].mean(axis=1)
        for key in keys:
            mask = sh.contains_xy(polygons[key], centroids[:, 0], centroids[:, 2])
            # Skip tiny bits of unrelated street furniture in the tower clearance.
            if key == "park":
                mask &= np.isclose(centroids[:, 1], 0.064, atol=0.0001)
            else:
                mask &= centroids[:, 1] > (
                    0.04 if key == "tower-west" else 0.051 if key in VENUES else 0.12
                )
                if key == "tower-west":
                    mask &= ~np.isclose(centroids[:, 1], 0.064, atol=0.0001)
            if not mask.any():
                continue
            # Some of the reference tower's metal railings share both sides of
            # the same face. Export once for double-sided materials. Blender
            # otherwise discards duplicates when reading the GLB.
            faces = tri[mask]
            _, first = np.unique(np.sort(faces, axis=1), axis=0, return_index=True)
            idx, new = np.unique(faces[np.sort(first)].reshape(-1), return_inverse=True)
            part = dict(
                key=key, mat=rec["mat"], n=int(idx.size), indices=int(new.size), offset=len(payload)
            )
            groups.append(part)
            for data in (xyz[idx], normal[idx], uv[idx], col[idx], new.astype("<u4")):
                payload.extend(data.tobytes())
    return groups, payload


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("old", type=Path, help="Folder containing terrain.bin before this change")
    parser.add_argument("out", type=Path)
    parser.add_argument("--earlier", type=Path, help="Optional pre-survey map for unchanged sites")
    args = parser.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)
    game = json.loads((ASSETS / "campus.json").read_text(encoding="utf-8"))
    source = json.loads(gzip.decompress((HERE / "structures.json.gz").read_bytes()))
    masks = {}
    for k, o in source.items():
        if k == "tower-west":
            masks[k] = sh.Point(*o["anchor"]).buffer(6.97)
        else:
            p = sh.Polygon(o["ring"])
            # Include the portal canopy without clipping nearby vegetation.
            masks[k] = p.buffer(1.33, join_style="mitre")
            if k in VENUES:
                plan = projector(o)
                xy = [plan(u, v) for part in o["parts"] for u, v, h in part["v"]]
                footprint = sh.MultiPoint(xy).convex_hull.buffer(0.10)
                masks[k] = p.buffer(2.55, join_style="mitre").union(footprint)
            sign = next((s for s in game["signs"] if s[0] == o["name"] and s[7] == "campus"), None)
            if sign:
                masks[k] = masks[k].union(
                    sh.Point(sign[1], sign[3]).buffer(5.03).intersection(p.buffer(2.44))
                )
        sh.prepare(masks[k])
    # The large white tower is retained for scale and orientation.
    masks["radar"] = sh.Point(-2106.5211, 122.1347).buffer(12.29)
    masks["park"] = sh.union_all([geom for geom, _, _ in park_paths(game)]).buffer(0.01)
    meta = {}
    for ver, path in (("before", args.old), ("after", ASSETS)):
        groups, data = [], bytearray()

        def append(batch):
            parts, raw = batch
            groups.extend(dict(g, offset=g["offset"] + len(data)) for g in parts)
            data.extend(raw)

        if ver == "before" and args.earlier:
            append(collect(path / "terrain.bin", {k: masks[k] for k in VENUES}))
            append(
                collect(args.earlier / "terrain.bin", {k: v for k, v in masks.items() if k not in VENUES})
            )
        else:
            append(collect(path / "terrain.bin", masks))
        # The four integrated inscriptions replace the old generic nameboards.
        signs = collect(path / "boards.bin", masks)
        wanted = set(source) - {"tower-west"} - (VENUES if ver == "after" else set())
        assert {g["key"] for g in signs[0]} == wanted and sum(g["indices"] for g in signs[0]) == 6 * len(
            wanted
        )
        append(signs)
        got = {g["key"] for g in groups}
        missing = set(masks) - got
        assert not missing - ({"tower-west", "park"} if ver == "before" else set()), missing
        tgt = args.out / (ver + ".bin")
        tgt.write_bytes(data)
        meta[ver] = groups
        print(
            ver,
            len(groups),
            "parts",
            sum(i["indices"] // 3 for i in groups),
            "triangles",
            len(data),
            "bytes",
        )
    meta["sites"] = {
        k: {p: site[p] for p in ("name", "ring", "anchor", "h", "yaw")} for k, site in source.items()
    }
    meta["fit"] = json.loads((HERE / "alignment.json").read_text(encoding="utf-8"))
    meta["plan"] = {k: game[k] for k in ("water", "fields", "campus")}
    meta["plan"]["roads"] = [[w, line] for w, n, kind, line, i in game["roads"]]
    meta["plan"]["blocks"] = [[p, h, i, n] for n, h, p, i, inside in game["buildings"] if inside]
    meta["plan"]["trees"] = [[x, z] for x, z, r in game["trees"] if -3200 < x < -1400 and -170 < z < 1070]
    meta["textures"] = [
        name
        for name in ("dorm", "office", "college", "changwang", "zhongyuan", "signboard", "landmark")
        if any(g["mat"] == name for v in ("before", "after") for g in meta[v])
    ]
    (args.out / "meta.json").write_text(
        json.dumps(meta, ensure_ascii=False, separators=(",", ":")), encoding="utf-8"
    )
    print(meta["textures"])


if __name__ == "__main__":
    main()
