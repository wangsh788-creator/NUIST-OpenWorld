"""Prepare north-up, metric navigation artwork from the local model and OSM extract.
Run python tools/cartography.py. No online map tiles and no external requests.
© OpenStreetMap contributors, ODbL 1.0. Attribution belongs on the game's HUD.
"""

import sys

sys.dont_write_bytecode = True
import json, math, subprocess
from source_map import ROOT, W, points, shape
from navigation import walk_network
from shapely.geometry import Polygon, LineString, box
from shapely import contains_xy, prepare
from shapely.ops import unary_union
from shapely.affinity import rotate

X0, Z0, X1, Z1 = -3620, -1200, 476, 1872
frame = box(X0 - 40, Z0 - 40, X1 + 40, Z1 + 40)
# The simulation road builder clips at x=180. Fill the outer margin with the
# same source's uncut geometry. Do not shift, mirror, or stretch the map.
margin = box(179.99, Z0 - 40, X1 + 40, Z1 + 40)
work = ROOT / ".work"


def read(name):
    return json.loads((ROOT / "Play" / "assets" / name).read_text("utf-8"))


def parts(g, kind=Polygon):
    if g.is_empty:
        return
    if isinstance(g, kind):
        yield g
    else:
        for p in getattr(g, "geoms", ()):
            yield from parts(p, kind)


def xy(g):
    return [[round(x, 2), round(z, 2)] for x, z in g.coords]


def outline(g):
    return [xy(r)[:-1] for r in [g.exterior, *g.interiors]]


def loops(g):
    return [outline(a) for a in parts(g) if a.area > 0.75]


def rect(x, z, w, l, a):
    return rotate(box(x - w / 2, z - l / 2, x + w / 2, z + l / 2), a, origin=(x, z), use_radians=True)


def axes(p):
    ring = p.minimum_rotated_rectangle.exterior
    c = ring.coords
    i = 0 if math.dist(c[0], c[1]) >= math.dist(c[1], c[2]) else 1
    a, b, d = c[i], c[i + 1], c[i + 2]
    return [
        round(k, 3)
        for k in (
            *p.minimum_rotated_rectangle.centroid.coords[0],
            math.dist(a, b),
            math.dist(b, d),
            math.atan2(b[1] - a[1], b[0] - a[0]),
        )
    ]


def make():
    d = read("campus.json")
    t = read("transit.json")
    campus = unary_union([Polygon(p).buffer(0) for p in d["campus"]])
    inside = campus.buffer(8)
    zones = []
    contours = []
    river = []
    rail = []
    lots = []
    roads = []
    houses = []
    buildings = []
    pitch = []
    records = {i for _, _, _, i, _ in d["buildings"]}

    def road(p, w, kind, ident):
        tags = W.get(ident, ({}, []))[0]
        if kind in ("footway", "steps", "pedestrian", "cycleway", "path"):
            rank = 0
        elif kind in ("residential", "service", "unclassified"):
            rank = 1
        elif kind.startswith("tertiary") or kind.endswith("_link"):
            rank = 2
        elif kind in ("primary", "secondary"):
            rank = 3
        else:
            rank = 4
        level = (
            -1
            if tags.get("tunnel") or ident in ("1498513298", "1498513299", "1498513300")
            else (1 if tags.get("bridge") else 0)
        )

        def add(segment, school):
            for line in parts(segment, LineString):
                if line.length > 0.05:
                    roads.append([xy(line), w, rank, int(school), level, kind == "steps"])

        if rank > 1 or not p.intersects(inside):
            add(p, False)
        elif inside.covers(p) or ident in (
            "eastin",
            "eastout",
            "gatewalk",
            "square",
            "library",
            "1498513299",
            "1498513298",
            "1498513300",
            "1057158537",
        ):
            add(p, True)
        else:
            add(p.intersection(inside), True)
            add(p.difference(inside), False)

    def building(p, h, school, key=False):
        if p.area < 4 or not p.intersects(frame):
            return
        inset = loops(p.buffer(-2.6, join_style=2).simplify(0.18)) if school and p.area > 230 else []
        (buildings if school else houses).append([outline(p), round(h, 1), key, inset])

    def sport(p, k):
        rims = []
        if k == "track":
            for depth in (3.0, 6.0, 9.0, 12.0):
                rims += loops(p.buffer(-depth).simplify(0.22))
        pitch.append([k, outline(p), axes(p), rims])

    for ident, (tags, nodes) in W.items():
        if (
            tags.get("highway") not in (None, "elevator", "construction", "proposed")
            and len(points(ident)) >= 2
        ):
            line = LineString(points(ident))
            if line.intersects(margin):
                k = tags["highway"]
                w = dict(
                    primary=12.4,
                    trunk=12.4,
                    secondary=10.6,
                    tertiary=8.4,
                    residential=6.3,
                    service=5.8,
                    footway=2.2,
                    pedestrian=4.8,
                    path=2.5,
                ).get(k, 6.0)
                road(line.intersection(margin), w, k, ident)
        if tags.get("railway") == "rail":
            for line in parts(shape(ident).intersection(frame), LineString):
                rail.append(xy(line))
        if tags.get("waterway") and not tags.get("tunnel"):
            for line in parts(shape(ident).intersection(frame), LineString):
                river.append([xy(line), 4.0 if tags["waterway"] != "river" else 7.0])
        if tags.get("building"):
            if ident not in records and tags.get("building") != "roof":
                for poly in parts(shape(ident)):
                    if poly.centroid.x > 180:
                        building(poly, 10, False)
            continue
        kind = tags.get("landuse")
        if tags.get("natural") == "wood":
            kind = "wood"
        if tags.get("leisure") in ("park", "playground"):
            kind = "park"
        if tags.get("amenity") in ("research_institute", "school", "hospital", "kindergarten"):
            kind = "civic"
        if tags.get("amenity") in ("parking", "motorcycle_parking"):
            kind = "parking"
        if tags.get("leisure") == "pitch":
            kind = "pitch"
        if not kind:
            continue
        for p in parts(shape(ident)):
            if not p.intersects(frame):
                continue
            if kind == "pitch":
                # Only the polygons used by the ball solvers get pitch
                # markings. Off-campus lots have no hoops in this world.
                if not p.intersects(campus):
                    zones.append(["park", outline(p), 0])
            elif kind == "parking":
                lots.append([outline(p), axes(p)])
            else:
                zones.append([kind, outline(p), int(campus.contains(p.centroid))])
                if kind in ("wood", "park", "forest"):
                    # Decorative inset bands follow the actual park edge, not an elevation dataset.
                    for k in range(1, 32 if kind == "wood" else 4):
                        inner = p.buffer(-k * (21.5 if kind == "wood" else 11.0), quad_segs=6)
                        if inner.is_empty:
                            break
                        for shell in parts(inner):
                            if shell.area > 100:
                                contour = (
                                    shell.buffer(-13, quad_segs=4).buffer(13, quad_segs=4).simplify(0.8)
                                )
                                if not contour.is_empty:
                                    contours.append([k, loops(contour)])
    for w, name, k, path, ident in walk_network(d):
        road(LineString(path).intersection(frame), w, k, ident)
    # Render the actual ground plan of replacement buildings. Open courtyards,
    # arcade passages and plazas must not be covered by the generic OSM roofs.
    custom = {}
    for meshfile in sorted((ROOT / "Models" / "Landmarks").glob("*.json")):
        # Arena has a complete interior rather than the filled-in mass of its walls.
        if meshfile.stem == "sports":
            continue
        obj = json.loads(meshfile.read_text("utf8"))
        if obj.get("buildingBlockers"):
            plans = [p for p, top, base in obj.get("overheads", []) if top > 20] or obj[
                "buildingBlockers"
            ]
            plan = unary_union([Polygon(p).buffer(0) for p in plans])
            if meshfile.stem == "office":
                garage = rect(-1379.0, 266.0, 70.0, 26.0, -0.1654)
                lots.append([outline(garage), axes(garage)])
            for ident in obj.get("replace", []):
                custom[str(ident)] = plan
    # Use ground-level footprints, including disconnected halves of a
    # gallery. A convex roof would hide the walk under the upper floor.
    for ident, footprints in d.get("surveyPlans", {}).items():
        custom[ident] = unary_union([Polygon(p).buffer(0) for p in footprints])
    for name, h, poly, ident, flag in d["buildings"]:
        plan = custom.get(ident, Polygon(poly).buffer(0))
        for p in parts(plan):
            school = (campus.covers(p.representative_point()) or ident in custom
                      or ident in {"1316305740", "1424945036", "1424945037", "1424945038",
                                   "1424945039", "1424945040"})
            building(p, h, school, ident in custom)
    if d.get("westStand"):
        building(Polygon(d["westStand"]), 7.0, True, True)
    if d.get("wangxiShop") and "wangxi-shop" not in custom:
        building(Polygon(d["wangxiShop"]), 5.2, True, True)
    for _, footprint, _, _ in d.get("pairedHalls", []):
        building(Polygon(footprint), 4.1, True, True)
    for k, pts in d["fields"]:
        for p in parts(Polygon(pts).buffer(0)):
            sport(p, k)
    parks = unary_union([Polygon(g).buffer(0) for g, h in d.get("steps", [])])
    plazas = [
        outline(rect(*v))
        for v in [
            (-1532.12, 251.8, 64, 38, -0.139),
            (-2378.2, 446.9, 43.5, 69, -0.122),
            (-2387.4, 381.2, 118, 89, -0.122),
            (-2388, 321.7, 27, 54, -0.122),
            (-1119.4, 125.65, 26, 56, 0.226),
            (-1169, 458, 21, 27, 0.16),
            (-1364.5, 405.8, 44, 13.8, -0.129),
            (-1318.77, 81.24, 64, 58, -0.149),
        ]
    ]
    plazas.extend(d.get("westPaving", []))
    plazas.extend(d.get("gardenPaving", []))
    plazas.extend(d.get("eastPaving", []))
    plazas.extend([points] for name, points in d.get("plazas", []))
    water = []
    for points0 in d["water"]:
        for p in parts(Polygon(points0).buffer(0)):
            water.append(
                [outline(p), loops(p.buffer(-5).simplify(0.45)), loops(p.buffer(-16).simplify(0.55))]
            )
    track = list(t["route"])
    if "689950571" in W:
        previous = shape("689950571").intersection(box(X0 - 20, track[0][1], X1 + 20, Z1 + 30))
        for part in parts(previous, LineString):
            pts = xy(part)
            if pts[0][1] < pts[-1][1]:
                pts.reverse()
            if math.dist(pts[-1], track[0]) < 1.0:
                track = pts[:-1] + track
    access = [[[x, z] for x, z, h in item[side]] for item in t["access"] for side in ("west", "east")]
    stations = [[s["x"], s["z"], s["yaw"]] for s in t["stations"]]
    canopy = unary_union(
        [campus]
        + [Polygon(p[0], p[1:]).buffer(0) for k, p, _ in zones if k in ("wood", "park", "forest")]
    )
    prepare(canopy)
    woods = [
        [x, y, r, int(inside0)]
        for (x, y, r), inside0 in zip(
            d["trees"], contains_xy(canopy, [p[0] for p in d["trees"]], [p[1] for p in d["trees"]])
        )
    ]
    woods.extend([x, z, r, 1] for x,z,r,*_ in d.get("surveyTrees", []))
    result = dict(
        bounds=[X0, Z0, X1, Z1],
        campus=loops(campus),
        regions=zones,
        contours=contours,
        parking=lots,
        river=river,
        water=water,
        rail=rail,
        road=roads,
        houses=houses,
        school=buildings,
        pitch=pitch,
        trees=woods,
        plaza=plazas,
        westLawn=d.get("westLawn", []),
        platform=loops(parks),
        tunnels=d["tunnels"],
        profiles=d.get("profiles", []),
        columns=[c[:3] for c in d["circles"] if math.dist(c[:2], (-1119.4, 125.65)) < 34],
        track=track,
        access=access,
        stations=stations,
    )
    assert len(stations) == 2 and len(roads) > 400 and len(buildings) > 80
    return result


def bake(*, geometry_only=False):
    data = make()
    print({k: len(v) for k, v in data.items()})
    (work / "cartography-data.json").write_text(
        json.dumps(data, separators=(",", ":")), encoding="utf8"
    )
    if not geometry_only:
        subprocess.run(["node", str(ROOT / "tools/cartography.cjs")], cwd=ROOT, check=True)


if __name__ == "__main__":
    bake(geometry_only="--geometry" in sys.argv)
