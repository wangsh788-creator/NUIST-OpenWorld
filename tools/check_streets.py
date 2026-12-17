"""Audit the packaged street/building interface. Local inputs, metres.

The walkable vehicle tunnel is measured separately by test_venues: its roof
is below grade. This audit clips the actual elevated triangles to the height
swept by above-ground street traffic, without mistaking the old gate lintel
and its pedestrian approaches for roadway obstructions.
"""

from pathlib import Path
import json, sys, collections, itertools
import numpy as np
import shapely as sh
from shapely.geometry import box, Point, LineString, Polygon
from shapely.ops import unary_union
from site_layout import CENTRAL, SPORTS, COURTS
from wenchang import XING

ROOT = Path(__file__).resolve().parents[1]
AREA = CENTRAL.union(SPORTS).union(COURTS)
LOW, HIGH = 0.143, 4.32


def slices(path, low=LOW):
    with path.open("rb") as stream:
        assert stream.read(4) == b"N219"
        manifest = json.loads(stream.read(int.from_bytes(stream.read(4), "little")))
        base = stream.tell()
        for b in manifest["batches"]:
            x, h, z, X, H, Z = b["bounds"]
            if b["group"] != "world" or not AREA.intersects(box(x, z, X, Z)) or h > HIGH or H < low:
                continue
            offset = base + b["offset"]
            # N219 is xyz (y up), then normals, UV, four sRGB bytes and indices.
            p = np.memmap(path, dtype="<f4", mode="r", offset=offset, shape=(b["count"], 3))
            ids = np.memmap(
                path,
                dtype="<u4",
                mode="r",
                offset=offset + 36 * b["count"],
                shape=(b["numIdx"] // 3, 3),
            )
            tri = p[ids]
            possible = (tri[:, :, 1].max(1) >= low) & (tri[:, :, 1].min(1) <= HIGH)
            tri = tri[possible]
            if len(tri):
                yield b["mat"], tri


def clipped(t, low=LOW, high=HIGH):
    points = list(t)
    for height, sign in [(low, 1.0), (high, -1.0)]:
        out = []
        for a, b in zip(points, points[1:] + points[:1]):
            if (a[1] - height) * sign >= 0:
                out.append(a)
            if (a[1] - height) * (b[1] - height) < 0:
                out.append(a + (b - a) * ((height - a[1]) / (b[1] - a[1])))
        points = out
    return sh.MultiPoint([(a[0], a[2]) for a in points]).convex_hull


def approach_sweeps(data, roads):
    """Road masks paired with their actual affine height, from campus.json.

    The public street crossing the slab is still checked at ground level.
    Only campus lanes inside the recorded cut use the lower envelope. Both
    the main tunnel and the sloping uncovered arms get a 3.0 m swept test.
    """
    from math import sin, cos

    for profile in data.get("profiles", ()):
        if profile["type"] != "avenue":
            continue
        x, z, a, half, slope, w, depth = data["tunnels"][profile["index"]]
        c, s = cos(a), sin(a)

        def vertex(u, v):
            return x + c * u - s * v, z + s * u + c * v

        pads = list(profile["aprons"])
        for start, end in zip(profile["samples"], profile["samples"][1:]):
            u, h = start[0], start[-1]
            v, k = end[0], end[-1]
            pads.append([u, -w, v, w, h, (k - h) / (v - u), 0.0])
        for l, n, r, b, h, du, dv in pads:
            outline = Polygon([vertex(l, n), vertex(r, n), vertex(r, b), vertex(l, b)])
            covered = [
                lane
                for i, lane in roads
                if i not in ("971606029", "971606030", "590010702") and lane.intersects(outline)
            ]
            if not covered:
                continue
            zone = unary_union(covered).buffer(-0.024).intersection(outline)
            if zone.is_empty:
                continue
            sh.prepare(zone)
            yield zone, vertex(l, n), h, c * du - s * dv, s * du + c * dv


def audit(src):
    data = json.loads((src / "campus.json").read_text(encoding="utf8"))
    roads = [
        (i, LineString(p).buffer(w / 2, quad_segs=4))
        for w, _, kind, p, i in data["roads"]
        if kind not in {"footway", "path", "cycleway", "pedestrian", "steps"}
        and i != XING
        and AREA.intersects(LineString(p).buffer(w / 2))
    ]
    drive = unary_union([r for i, r in roads]).intersection(AREA)
    # tolerance for centimetre rounding in campus.json and mesh packing
    volume = drive.buffer(-0.024)
    sh.prepare(volume)
    blocks = {
        i: Polygon(p).buffer(0)
        for _, _, p, i, _ in data["buildings"]
        if i not in data["noCollision"] and AREA.intersects(Polygon(p))
    }
    issues = collections.Counter()

    def flag(kind, ident, g):
        label = kind + " " + str(ident)
        if issues[label] == 0:
            q = g.representative_point()
            print(f"  {label}: ({q.x:.2f}, {q.y:.2f})")
        issues[label] += 1

    def check(kind, ident, g):
        if not volume.intersects(g):
            return
        for i, r in roads:
            q = g.intersection(r).intersection(volume)
            if not q.is_empty:
                flag(kind, f"{ident} / {i}", q)

    for key, g in blocks.items():
        check("building", key, g)
    for (a, g), (b, r) in itertools.combinations(blocks.items(), 2):
        if g.intersects(r) and g.intersection(r).area > 0.04:
            flag("blocks", f"{a} / {b}", g.intersection(r))
    for j, (q, top, bottom) in enumerate(data["obstacles"]):
        if top >= LOW and bottom <= HIGH:
            check("obstacle", j, Polygon(q).buffer(0))
    for j, (q, top, bottom) in enumerate(data.get("facadeSolids", [])):
        if top >= LOW and bottom <= HIGH:
            check("facade", j, Polygon(q).buffer(0))
    for j, (label, q) in enumerate(data["fields"]):
        if label == "basketball":
            check("court", j, Polygon(q).buffer(0))
    for j, (q, h) in enumerate(data["steps"]):
        if h >= LOW:
            check("step", j, Polygon(q).buffer(0))
    for j, (x, z, r, top, bottom) in enumerate(data["circles"]):
        if top >= LOW and bottom <= HIGH:
            check("pole", j, Point(x, z).buffer(r))
    for key in ["trees", "lamps"]:
        for j, (x, z, *dims) in enumerate(data[key]):
            if not AREA.intersects(Point(x, z)):
                continue
            check(key, j, Point(x, z).buffer(dims[0] if key == "trees" else 0.13 * dims[-1]))
    sweeps = list(approach_sweeps(data, roads))
    flat = volume
    if sweeps:
        bridge = unary_union([r for i, r in roads if i in ("971606029", "971606030", "590010702")])
        lowered = unary_union([s[0] for s in sweeps])
        flat = volume.difference(lowered.buffer(0.001).difference(bridge))
        sh.prepare(flat)
    examined = 0
    for material, tri in slices(src / "terrain.bin", -5.1 if sweeps else LOW):
        xy = tri[:, :, [0, 2]]
        low, high = xy.min(1), xy.max(1)
        # Vectorised broad phase then exact clipping for tall sloping walls.
        bounds = sh.box(low[:, 0], low[:, 1], high[:, 0], high[:, 1])
        possible = sh.intersects(flat, bounds) & (tri[:, :, 1].max(1) >= LOW)
        examined += len(tri)
        for t in tri[possible]:
            geom = clipped(t.astype(float))
            if sweeps:
                geom = geom.intersection(flat)
            check("mesh", material, geom)
        if not sweeps:
            continue
        near = sh.intersects(lowered, bounds)
        if not near.any():
            continue
        nearTri, nearBox = tri[near], bounds[near]
        for zone, (x, z), h, dx, dz in sweeps:
            selected = nearTri[sh.intersects(zone, nearBox)].astype(float)
            if not len(selected):
                continue
            selected[:, :, 1] -= h + dx * (selected[:, :, 0] - x) + dz * (selected[:, :, 2] - z)
            above = (selected[:, :, 1].max(1) >= 0.115) & (selected[:, :, 1].min(1) <= 3.0)
            for t in selected[above]:
                contact = clipped(t, 0.115, 3.0).intersection(zone)
                if not contact.is_empty:
                    flag("grade", material, contact)
    gaps = [drive.distance(g) for g in blocks.values()]
    print(
        f"{len(roads)} surface road sections, {len(gaps)} building footprints, {examined:,} triangles in height band"
    )
    print(
        f"Minimum exterior footprint clearance {min(gaps):.2f} m, {sum(issues.values())} contacts in {len(issues)} groups"
    )
    if issues:
        print(dict(issues))
    return not issues


if __name__ == "__main__":
    if not audit(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "Play/assets"):
        raise SystemExit(1)
