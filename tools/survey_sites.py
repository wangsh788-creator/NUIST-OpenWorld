"""Load the small Blender layer. Rebuilding the game map does not require Blender."""

import gzip
import json
from math import cos, sin, dist
from pathlib import Path

from shapely.geometry import LineString, Point, Polygon
from shapely.ops import unary_union

SOURCE = Path(__file__).resolve().parents[1] / "Models/CampusSurvey/structures.json.gz"
with gzip.open(SOURCE, "rt", encoding="utf-8") as f:
    SITES = json.load(f)
FACADES = {key for key, entry in SITES.items() if entry["storeys"]}
EAST = frozenset(("860503919", "860503920", "860503921"))
TOWER = "tower-west"
VENUES = frozenset(code for code, v in SITES.items() if "layout" in v)
STUDENT = "862952689"


def projector(entry):
    x, z = entry["anchor"]
    c, s = cos(entry["yaw"]), sin(entry["yaw"])

    def plan(u, v):
        return x + c * u + s * v, z + s * u - c * v

    return plan


def rounded(plan, points):
    return [[round(q, 3) for q in plan(*p)] for p in points]


def contacts(code):
    entry = SITES[code]
    plan = projector(entry)
    for poly, hi, lo in entry["contacts"]:
        ring = rounded(plan, poly)
        if not Polygon(ring).is_valid or hi <= lo:
            raise ValueError("Invalid contact at " + code)
        yield [ring, round(hi, 3), round(lo, 3)]


def register(code, trim, data, sign):
    # One former envelope + 9 old pedestal/door slots. Map outlines are
    # independent of the smaller core so a court is not blocked by the map pin.
    core, *facade = list(contacts(code))[:10]
    if len(facade) != 9:
        raise ValueError("Missing collision slots for " + code)
    data.setdefault("buildingCores", {})[code] = core
    trim.extend(facade)
    entry = SITES[code]
    u, v, h, yaw = entry["layout"]["door"]
    x, z = projector(entry)(u, v)
    sign(entry["name"], x, h, z, 8, 1.03, entry["yaw"] + yaw, "campus")


def fixture(pack, data, kind, start, end):
    # Matched in the original world frame before rounding. Update the prefab
    # in place so the save slot and both levels of detail stay together.
    (item,) = [v for v in data[kind] if dist(start, v[:2]) < 0.034]
    names = (
        ("lamp",)
        if kind == "lamps"
        else ("plane0", "plane1", "osmanthus", "planeLanjiang0", "planeLanjiang1")
    )
    (row,) = [
        v for name in names for v in pack.instances.get(name, []) if dist((v[0], v[2]), item[:2]) < 0.015
    ]
    if min(dist(end, v[:2]) for v in data["trees"] + data["lamps"] if v is not item) < 1.0:
        raise ValueError(f"Replant overlaps at {end}")
    row[0], row[2] = [round(q, 3) for q in end]
    item[0], item[1] = [round(q, 2) for q in end]


def approaches(pack, data, entry):
    import central_detail

    plan = projector(entry)
    details = entry["layout"]
    for kind in ("trees", "lamps"):
        for start, end in details[kind]:
            fixture(pack, data, kind, plan(*start), plan(*end))
    area = unary_union([Polygon(rounded(plan, poly)) for poly in details["clear"]])
    central_detail.clear_items(pack, area)
    data["steps"].extend([rounded(plan, poly), round(h, 4)] for poly, h in details["stairs"])
    for u, v, h, x, y, t, width in details["decks"]:
        data.setdefault("siteFloors", []).append([*plan(u, v), h, *plan(x, y), t, width])
    for key, points, width, kind in details["paths"]:
        data.setdefault("landmarkPaths", []).append([width, "", kind, rounded(plan, points), key])


def park_paths(data):
    """Smooth the two coloured walks from the map, in metres east/south of the old tower."""
    x, z = SITES[TOWER]["anchor"]

    def line(points, closed=False):
        pts = [(x + u, z + v) for u, v in points]
        for _ in range(3):
            new = []
            for a, b in zip(pts, pts[1:] + (pts[:1] if closed else [])):
                for t in (0.25, 0.75):
                    new.append(tuple((1 - t) * u + t * v for u, v in zip(a, b)))
            pts = new if closed else [pts[0], *new, pts[-1]]
        return LineString(pts + pts[:1] if closed else pts)

    blue = line(
        [
            (4.26, 2.465),
            (11, 5.4),
            (19.7, 10.53),
            (26.61, 18.15),
            (36.2, 24.8),
            (42.83, 30.51),
            (47.89, 42.6),
            (52, 48.7),
            (58.8, 51.1),
            (64.41, 56.1),
            (67.42, 58.70),
        ]
    )
    loop = line(
        [
            (9.5, 4.87),
            (19.8, 2.44),
            (35, 1.47),
            (51.86, 2.96),
            (65.12, 1.78),
            (69.35, 9.51),
            (67.91, 19.1),
            (60, 26.47),
            (46.4, 37.4),
            (31.15, 39.5),
            (17.93, 33.1),
            (12.5, 21),
            (9.4, 12),
        ],
        True,
    )
    stair = line([(64.54, 10.16), (68.46, 9.51)])
    # Approach the western opening from just north of the tower centre.
    branch = line([(-4.29, -0.65), (-8.25, -1.05), (-10.15, -3.07), (-10.18, -7.64), (-10.0, -13.36)])
    walks = [
        (blue, 2.88, 0x69BAC6),
        (unary_union([loop, stair]), 1.83, 0xDEBD77),
        (branch, 1.67, 0xCFC7B6),
    ]
    # End the spur flush against the bottom riser of the existing observation tower.
    steps = unary_union(
        [Polygon(p) for p, _ in data["steps"] if x + 44 < p[0][0] < x + 71 and z - 4 < p[0][1] < z + 22]
    )
    mask = Point(x, z).buffer(4.77).union(steps)
    for curve, width, tint in walks:
        whole = curve.buffer(width * 0.5 + 0.132, quad_segs=3, join_style="mitre").difference(mask)
        lane = curve.buffer(width * 0.5, quad_segs=3, join_style="mitre").difference(mask)
        yield whole, lane, tint
        mask = mask.union(whole)


def garden(pack, data, roads):
    import central_detail

    x, z = SITES[TOWER]["anchor"]
    batch = pack.at(x, z)
    edges = []
    for whole, lane, col in park_paths(data):
        path = whole.difference(roads)
        if path.is_empty or not path.is_valid:
            raise ValueError("Invalid water tower path")
        edges.append(path)
        batch.floor(path.difference(lane), 0.064, 0xE2DCCD)
        batch.floor(lane.difference(roads), 0.064, col)
    zone = unary_union(edges)
    for ring, hi, lo in data["siteSolids"]:
        if hi > 0.35 and lo < 2.0 and zone.intersection(Polygon(ring)).area > 0.001:
            raise ValueError("Water tower path intersects a solid at " + str(ring[0]))
    for tx, tz, r in data["trees"]:
        if x - 16 < tx < x + 73 and z - 16 < tz < z + 68:
            gap = zone.distance(Point(tx, tz)) - r
            if gap < 0.28:
                raise ValueError(f"Water tower lane near tree at {tx - x:.1f}, {tz - z:.1f}: {gap:.2f}")
    central_detail.clear_items(pack, zone.buffer(0.24))
    print("Tower garden", round(zone.area, 1), "sq m, campus roads unchanged")


def place(pack, data, roads):
    """Append contacts last. Old saves reference the positions of earlier solids."""
    import central_detail
    import qinyuan_halls

    actual = {i: (n, h, p) for n, h, p, i, _ in data["buildings"]}
    additions = []
    for code, entry in SITES.items():
        x, z = entry["anchor"]
        if code == TOWER:
            base = Point(x, z)
            if base.distance(roads) < 6.95 or any(
                base.distance(Point(tx, tz)) < 6.95 + radius for tx, tz, radius in data["trees"]
            ):
                raise ValueError("Check water tower clearance against the current street plan")
            central_detail.clear_items(pack, base.buffer(6.95))
        elif actual.get(code) != (entry["name"], entry["h"], entry["ring"]):
            raise ValueError(f"Footprint or eave height changed at {code}. Rebuild the Blender layer.")
        plan = projector(entry)

        def vertex(u, v, h):
            px, pz = plan(u, v)
            return px, h, pz

        for part in entry["parts"]:
            batch = pack.at(x, z, part.get("mat", central_detail.ART if "uv" in part else "solid"))
            vertices = [vertex(*p) for p in part["v"]]
            for j, (a, b, d, col) in enumerate(part["t"]):
                # These untextured surfaces use vertex colour only. A neutral
                # UV lets the writer reuse coplanar vertices across triangles.
                uv = part["uv"][j] if "uv" in part else (0.0, 0.0) * 3
                batch.tri(vertices[a], vertices[b], vertices[d], col, uv)
        if entry["panes"]:
            # Some neighbouring roofs use triangles with the window material.
            # Isolate the animated quads so their vertex IDs stay a multiple of four.
            glass = pack.at(x, z, "landmarkglass" if code in VENUES else "window")
            if len(glass.p) % 12:
                raise ValueError("Window material needs whole quads")
            for quad in entry["panes"]:
                glass.quad(
                    *(vertex(*p) for p in quad[:4]),
                    quad[4] if len(quad) >= 5 else 0x617887,
                    uv=quad[5] if len(quad) > 5 else None,
                )
        if code in VENUES:
            approaches(pack, data, entry)
            extra = list(contacts(code))[10:]
            if code == STUDENT:
                # The previous Student Centre already had five rooftop slots.
                data["siteSolids"].extend(extra[:5])
                extra = extra[5:]
            additions.extend(extra)
        else:
            data["siteSolids"].extend(contacts(code))
    garden(pack, data, roads)
    qinyuan_halls.upper_solids(data, EAST)
    data["siteSolids"].extend(additions)
    print("Blender survey", len(SITES), "sites. New shaft and roof contacts appended.")
