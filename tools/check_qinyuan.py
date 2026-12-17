"""Check the two hall passages, street crossings and dorm approaches.

Run python tools/check_qinyuan.py [directory holding campus.json and terrain.bin].
This check does not regenerate or write any assets.
"""

from pathlib import Path
from math import sin, cos, hypot, tan, radians
import json
import re
import sys
import numpy as np
import shapely as sh
from shapely.geometry import LineString, Point, Polygon, box
from shapely.ops import unary_union
import facade_design as design
import qinyuan_avenue as avenue

ROOT = Path(__file__).resolve().parents[1]
ROW = box(-2090, 399, -1960, 473)
REGION = box(-2460, 455, -2150, 744).union(ROW)


def _nearby(data):
    # Blocks intersecting the height of a person standing on the path, with
    # additional plant and lamp clearance checked using the runtime radii.
    for name, h, p, i, _ in data["buildings"]:
        if i not in data["noCollision"]:
            yield Polygon(p)
    for key in ("facadeSolids", "siteSolids", "obstacles"):
        for p, h, b in data[key]:
            if h > 0.12 and b < 1.94:
                yield Polygon(p)
    for x, z, r, top, bottom in data["circles"]:
        if top > 0.12 and bottom < 1.94:
            yield Point(x, z).buffer(r)
    for x, z, r in data["trees"]:
        if -2470 < x < -1950 and 390 < z < 750:
            yield Point(x, z).buffer(r)
    for x, z, _, s in data["lamps"]:
        if -2470 < x < -1950 and 390 < z < 750:
            yield Point(x, z).buffer(0.105 * s)


def _rendered_walls(path):
    """Project non-ground, standing-height triangles in the compiled tiles."""
    with path.open("rb") as stream:
        assert stream.read(4) == b"N219"
        index = json.loads(stream.read(int.from_bytes(stream.read(4), "little")))
        base = stream.tell()
        for b in index["batches"]:
            x, h, z, X, H, Z = b["bounds"]
            if b["group"] != "world" or not REGION.intersects(box(x, z, X, Z)) or h > 1.94 or H < 0.12:
                continue
            offset = base + b["offset"]
            p = np.memmap(path, dtype="<f4", mode="r", offset=offset, shape=(b["count"], 3))
            ids = np.memmap(
                path,
                dtype="<u4",
                mode="r",
                offset=offset + 36 * b["count"],
                shape=(b["numIdx"] // 3, 3),
            )
            tri = p[ids]
            # All hall walls and glass are vertical. A projected triangle
            # may collapse to a line; keep that line to detect invisible jams.
            tri = tri[(tri[:, :, 1].max(1) > 0.12) & (tri[:, :, 1].min(1) < 1.94)]
            if not len(tri):
                continue
            coords = tri[:, :, [0, 2]]
            low, high = coords.min(1), coords.max(1)
            yield b["mat"], coords, sh.box(low[:, 0], low[:, 1], high[:, 0], high[:, 1])


def _check_frames(directory, data, lanes):
    """Check the real photo presets, the visible instances and the pole map."""
    with (directory / "terrain.bin").open("rb") as stream:
        assert stream.read(4) == b"N219"
        groups = json.loads(stream.read(int.from_bytes(stream.read(4), "little")))["instances"]
    walls = unary_union(
        [
            Polygon(p).buffer(0)
            for key in ("siteSolids", "facadeSolids", "obstacles")
            for p, h, b in data[key]
            if h > 0.12 and b < 3.0 and ROW.intersects(Polygon(p))
        ]
        + [Polygon(p).buffer(0) for _, _, p, _, _ in data["buildings"] if ROW.intersects(Polygon(p))]
    )
    for key, names, plan in (
        ("trees", ("plane1", "osmanthus"), avenue.REPLANT),
        ("lamps", ("lamp",), avenue.LAMP_MOVES),
    ):
        visible = {(i[0], i[2]) for name in names for i in groups[name]}
        physical = {tuple(i[:2]) for i in data[key]}
        for old, new in plan.items():
            assert new in visible and new in physical and old not in physical, (key, old, new)
            assert lanes.distance(Point(new)) > 0.64 and walls.distance(Point(new)) > 0.38, (key, new)

    frames = (ROOT / "Unreal/Source/Ningliu/CampusFrames.h").read_text(encoding="utf8").splitlines()
    gate = next(q for q in data["signs"] if q[0] == "西苑南门" and cos(q[6]) > 0.0)
    ends = [
        (gate[1] + s * cos(gate[6]), gate[3] + s * sin(gate[6])) for s in (-gate[4] / 2, gate[4] / 2)
    ]
    # Inclined angle toward the stair windows, then the full gate inscription.
    for name, targets in (
        ("沁园 25 · 26", [(-2064.0, 446.9), (-2070.39, 444.30), (-2074.9, 442.09)]),
        ("西苑南门", ends),
    ):
        line = next(row for row in frames if '"' + name + '"' in row)
        x, z, tx, tz, eye, h, lens = map(float, re.findall(r"-?\d+(?:\.\d*)?", line.split('"')[2])[:7])
        poles = [Point(a, b).buffer(r) for a, b, r in data["trees"] if hypot(x - a, z - b) < 45]
        poles.extend(
            Point(a, b).buffer(0.105 * s) for a, b, _, s in data["lamps"] if hypot(x - a, z - b) < 45
        )
        sight = sh.MultiPoint([(x, z), *targets]).convex_hull
        margin = min(sight.distance(p) for p in poles)
        assert margin > 0.75, (name, "blocked sight line", margin)
        dx, dz = tx - x, tz - z
        run = hypot(dx, dz)
        for a, b in targets:
            depth = ((a - x) * dx + (b - z) * dz + (1.0 - eye) * (h - eye)) / hypot(run, h - eye)
            lateral = ((a - x) * dz - (b - z) * dx) / run
            assert depth > 0 and abs(lateral) < 0.94 * depth * tan(radians(lens / 2)), (
                name,
                "outside view",
                a,
                b,
            )
        print("%s sight lines clear of trunks and lamps by %.2f m." % (name, margin))


def verify(directory):
    data = json.loads((directory / "campus.json").read_text(encoding="utf8"))
    lanes = unary_union(
        [
            LineString(p).buffer(w / 2, quad_segs=4)
            for w, _, kind, p, i in data["roads"]
            if kind not in ("footway", "path", "steps", "cycleway", "pedestrian")
            and REGION.intersects(LineString(p))
        ]
    )
    _check_frames(directory, data, lanes)
    blocks = sh.STRtree([g for g in _nearby(data) if REGION.intersects(g)])

    def clearance(g):
        return g.distance(blocks.geometries[blocks.nearest(g)])

    labels = {p[0]: p for p in data["signs"] if p[7] == "campus"}
    homes = {n: (Polygon(p), i) for n, h, p, i, _ in data["buildings"] if n.startswith("沁园")}
    curb = []
    walk = []
    for number in (25, 26, *range(31, 42)):
        name = f"沁园{number}栋"
        wall, i = homes[name]
        sign = labels[name]
        # 37 has a lateral offset to avoid its historic street tree. Test
        # depth normal to the entrance instead of assuming a straight line.
        approach = LineString(design.LINKS[i]["line"])
        x, z = approach.coords[0]
        projection = (sign[1] - x) * sin(sign[6]) + (z - sign[3]) * cos(sign[6])
        assert abs(projection - 1.98) < 0.009, (name, "moved entrance", projection)
        assert abs(wall.distance(Point(sign[1], sign[3])) - 0.67) < 0.011, (name, "wall registration")
        free = clearance(approach)
        assert free > 0.60, (name, "approach", free)
        walk.append(free)
        if 35 <= number <= 39:
            curb.append(wall.distance(lanes))
            assert curb[-1] > 1.23, (name, "street setback", curb[-1])
    print(
        "%d dorm paths, minimum clearance %.2f m. Street setback at 35-39: %.2f m."
        % (len(walk), min(walk), min(curb))
    )

    signs = {q[0]: q for q in data["signs"] if q[7] == "qinyuan"}
    halls = {name: (Polygon(p), landing, yaw) for name, p, landing, yaw in data["pairedHalls"]}
    assert len(halls) == 2
    trials = []
    for first in (33, 36):
        label = f"沁园{first}、{first + 1}栋"
        footprint, landing, yaw = halls[label + "连廊"]
        assert footprint.is_valid and footprint.distance(lanes) > 5.0
        for j in (first, first + 1):
            block = homes[f"沁园{j}栋"][0]
            assert footprint.intersection(block).area < 0.22 and footprint.intersects(block)

        def local(x, d):
            return (
                landing[0] + x * cos(yaw) - (d - 2.10) * sin(yaw),
                landing[1] + x * sin(yaw) + (d - 2.10) * cos(yaw),
            )

        sign = signs[label]
        assert hypot(sign[1] - local(0, -0.461)[0], sign[3] - local(0, -0.461)[1]) < 0.002
        assert sign[2] - sign[5] / 2 > 2.43
        # Cross in both directions, including the cabinet and bench clearances.
        through = LineString([local(0, 2.60), local(0, -7.47)])
        side = LineString([local(-3.63, -2.92), local(13.83 if first == 33 else 4.76, -2.92)])
        assert clearance(through) > 1.22, (label, "threshold", clearance(through))
        assert clearance(side) > 0.50, (label, "wing", clearance(side))
        headroom = min(
            b for p, h, b in data["siteSolids"] if b > 1.1 and Polygon(p).intersects(through)
        )
        assert 2.39 <= headroom <= 2.43
        trials.append((label, through.buffer(0.57).union(side.buffer(0.415))))
        print(
            label,
            "walk-through %.2f m, lateral %.2f m, lintel %.2f m."
            % (clearance(through), clearance(side), headroom),
        )

    # The two traffic notices must face the road and the sidewalk between
    # the two rails must still admit a person round the existing lamp posts.
    rails = [Polygon(p) for p, h, b in data["siteSolids"] if ROW.contains(Polygon(p))]
    assert len(rails) >= 16 and min(p.distance(lanes) for p in rails) > 0.09
    boards = [q for q in data["signs"] if q[0] == avenue.NOTICE and q[7] == "road"]
    assert len(boards) == 2 and all(cos(q[6]) < -0.92 for q in boards)
    street = next(LineString(p) for w, n, t, p, i in data["roads"] if i == avenue.STREET)
    pavement = street.intersection(box(-2093, 410, -1975, 449)).offset_curve(7.55)
    pavement = pavement.intersection(box(-2083, 410, -1983, 449))
    assert pavement.length > 99.0 and clearance(pavement) > 0.52
    trials.append(("sidewalk", pavement.buffer(0.41)))
    print(
        "25/26 sidewalk %.1f m long, minimum centre clearance %.2f m."
        % (pavement.length, clearance(pavement))
    )
    crossing25 = LineString([(-2062.1641, 423.5732), (-2060.1639, 438.2980)])
    crossing26 = LineString([(-1997.2904, 413.3892), (-1993.8707, 427.8503)])
    for name, route in (("crosswalk 25", crossing25), ("crosswalk 26", crossing26)):
        assert clearance(route) > 1.45, (name, clearance(route))
        trials.append((name, route.buffer(1.30)))
    projected = 0
    for kind, coords, bounds in _rendered_walls(directory / "terrain.bin"):
        projected += len(coords)
        for label, zone in trials:
            candidates = coords[sh.intersects(zone, bounds)]
            for tri in candidates:
                g = sh.MultiPoint(tri).convex_hull
                assert not zone.intersects(g), (label, kind, "obstruction", g.wkt)
    assert projected > 1000, "missing architectural geometry"
    print("Checked %d triangles at standing height, both halls and street routes clear." % projected)


if __name__ == "__main__":
    verify(Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / "Play/assets")
