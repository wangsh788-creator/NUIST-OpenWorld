"""Planting and paving traced from the aerials around the main oval and the lake."""

from math import pi, sin, cos, hypot
from random import Random

from shapely import STRtree, prepare, contains_xy
from shapely.geometry import Point, LineString, Polygon, box
from shapely.ops import unary_union

from central_track import X, Z, YAW
from survey_frame import Frame, move_fixtures


def curve(points):
    """Two passes of corner cutting. The path follows the same centreline on the map."""
    ps = points
    for _ in range(3):
        ps = (
            [ps[0]]
            + [
                (a[0] * (1 - t) + b[0] * t, a[1] * (1 - t) + b[1] * t)
                for a, b in zip(ps, ps[1:])
                for t in (0.25, 0.75)
            ]
            + [ps[-1]]
        )
    return ps


def north_apron(c, roads, track):
    # Aerial 38 shows blue ribbons and the three circular beds, with a
    # paved opening to the north straight. Keep the timers and rail clear.
    def line(ps):
        return LineString([c.xy(*p) for p in curve(ps)])

    south = line([(-19, -92), (-6, -94), (9, -96), (26, -94), (44, -87), (61, -76), (73, -74)])
    north = line([(12, -96), (26, -99), (43, -107), (52, -115), (60, -121)])
    east = line([(43, -98), (66, -94), (76, -96)])
    plaza = unary_union(
        [
            south.buffer(5.86),
            north.buffer(6.7),
            east.buffer(4.59),
            c.polygon([(19, -99), (48, -111), (69, -100), (69, -79), (32, -93)]),
        ]
    )
    plaza = plaza.difference(roads.buffer(0.24)).difference(track.buffer(0.62))
    safety = unary_union([plaza.buffer(1.1), track.buffer(4.8), roads.buffer(0.66)])
    verge = [c.xy(x, z) for x in range(22, 73, 4) for z in range(-116, -64, 4)]
    move_fixtures(c.pack, c.data, plaza, safety, verge, "North oval entrance")

    def pave(shape, h, color, material="solid"):
        c.batch(material).floor(shape.intersection(plaza), h, color, 5.0)

    pave(plaza, 0.071, 0xDBDCD3, "slabs")
    for path in (south, north, east):
        band = path.buffer(5.63).difference(path.buffer(3.71))
        pave(band, 0.077, 0x69ADCA)
    pave(line([(7, -95), (18, -95), (22, -96)]).buffer(0.91), 0.082, 0xEDC890)
    pave(line([(48, -91), (53, -89), (59, -85)]).buffer(1.53), 0.081, 0xEDC890)
    for u, v, r in [
        (10.8, -98.65, 1.95),
        (9.84, -91.42, 1.76),
        (22.8, -99.29, 1.83),
        (60.5, -102.4, 4.12),
        (64.3, -86.5, 3.28),
        (66.4, -80.8, 2.3),
    ]:
        p = Point(*c.xy(u, v))
        if track.distance(p) < r + 0.73 or roads.distance(p) < r + 0.18:
            continue
        edge = p.buffer(r, quad_segs=14)
        inside = p.buffer(r - 0.34, quad_segs=14)
        c.batch().floor(edge.difference(inside), 0.369, 0xBFB69E)
        c.batch().walls(edge, 0.083, 0.37, 0x979284)
        c.batch().floor(inside, 0.31, 0x688649)
        for j in range(round(r * 4)):
            x, z = c.xy(u + (r - 0.71) * cos(j * pi / 2 / r), v + (r - 0.71) * sin(j * pi / 2 / r))
            c.pack.place("shrub", x, 0.31, z, j, 0.68, 0.44, 0.63, 0xD4F1A6)
        c.barrier(u, v, r * 1.68, r * 1.68, -0.1, 0.37)
        c.tree(u, v, 0.25, u, 0.53, 0.62, 0xE6EA95)
    for j, pts in enumerate(
        [
            [(0, -88), (0, -95), (0, -109)],
            [(3, -95), (25, -95), (43, -102), (53, -114), (56, -121)],
            [(25, -95), (43, -96), (59, -94), (74, -96)],
        ]
    ):
        # The decorative pavement already covers these pedestrian centre lines.
        c.data["landmarkPaths"].append(
            [
                2.75,
                "",
                "footway",
                [[round(a, 3) for a in c.xy(*p)] for p in curve(pts)],
                "oval-apron-" + str(j),
            ]
        )
    c.data["siteSolids"].extend(c.physical)
    return plaza


def plant(pack, data, roads):
    c = Frame(pack, data, X, Z, YAW)
    track = next(
        Polygon(p) for name, p in data["fields"] if name == "track" and Polygon(p).contains(Point(X, Z))
    )
    apron = north_apron(c, roads, track)
    limit = box(-2832, 98, -2160, 897)
    avoid = [
        roads.intersection(limit).buffer(1.05),
        apron.buffer(0.61),
        track.buffer(4.78),
        c.rect(-52, 0, 15, 143),
        c.rect(54, 0, 14, 117),
        c.rect(-102, 1, 111, 83),
        c.rect(-94, 122, 11, 16),
        c.rect(-104, 154, 13, 25),
    ]
    avoid += [Polygon(p).buffer(2.77) for _, _, p, _, _ in data["buildings"] if limit.intersects(Polygon(p))]
    avoid += [Polygon(p).buffer(1.95) for p in data["water"]]
    avoid += [LineString(p).buffer(w / 2 + 1.34) for w, _, _, p, _ in data["landmarkPaths"]]
    avoid += [Point(x, z).buffer(4.3) for _, x, z, *_ in data["pois"] if limit.contains(Point(x, z))]
    avoid += [
        Polygon(p).buffer(1.11) for p, h, b in data["siteSolids"] if b < 3.6 and limit.intersects(Polygon(p))
    ]
    mask = unary_union(avoid)
    prepare(mask)
    points = STRtree(
        [Point(x, z) for key in ("trees", "lamps") for x, z, *_ in data[key] if limit.contains(Point(x, z))]
    )
    used = []
    rand = Random(38022)
    crowns = (0xD8F6B5, 0xDAE798, 0xDEDA96, 0xAAD988, 0xD1F3B8, 0xFFE6A0, 0xC4DB88)

    def grow(x, z, small=False):
        if not contains_xy(mask, x, z) and not len(
            points.query(Point(x, z), predicate="dwithin", distance=3.15)
        ):
            if any(hypot(x - a, z - b) < 3.36 for a, b in used):
                return
            used.append((x, z))
            size = rand.uniform(0.54, 0.81) if small else rand.uniform(0.76, 1.0)
            species = "osmanthus" if small else rand.choice(["plane0", "plane1"])
            pack.place(
                species, x, 0.04, z, rand.uniform(0, 6), size * 0.91, size, size * 0.91, rand.choice(crowns)
            )
            data.setdefault("surveyTrees", []).append(
                [round(x, 3), round(z, 3), round((0.15 if small else 0.237) * size, 3), 3.65, 0.0]
            )
            for j in range(5):
                a, b = x + rand.uniform(-1.14, 1.14), z + rand.uniform(-1.14, 1.14)
                if not contains_xy(mask, a, b):
                    pack.place(
                        "shrub",
                        a,
                        0.048,
                        b,
                        j * 0.48,
                        0.89,
                        rand.uniform(0.42, 0.76),
                        0.78,
                        rand.choice(crowns),
                    )

    # The two rows along the bank leave breaks aligned with the residence entrances.
    for pts in [
        [(-2438, 165), (-2407, 162), (-2350, 171), (-2339, 199), (-2329, 246), (-2337, 269)],
        [(-2452, 162), (-2448, 214), (-2437, 278), (-2409, 285), (-2341, 270)],
        [(-2314, 228), (-2270, 223)],
        [(-2472, 247), (-2444, 242)],
        [(-2562, 152), (-2504, 148)],
        [(-2314, 319), (-2267, 314)],
        [(-2310, 348), (-2266, 343)],
        [(-2249, 345), (-2199, 341)],
    ]:
        line = LineString(pts)
        for m in range(0, int(line.length), 5):
            x, z = line.interpolate(m).coords[0]
            grow(x + rand.uniform(-1, 1), z + rand.uniform(-1, 1), m % 4 != 0)
    for u0, u1, v0, v1 in [
        (-157, -67, -69, -41),
        (-159, -65, 55, 88),
        (-163, -148, 94, 193),
        (-99, -67, 102, 178),
        (-89, 31, 143, 191),
        (-20, 57, 99, 139),
        (37, 73, -86, -60),
    ]:
        for k in range(round((u1 - u0) * (v1 - v0) / 54)):
            u, v = rand.uniform(u0, u1), rand.uniform(v0, v1)
            if v > 189 - 0.412 * u or v < -97 - 0.258 * u:
                continue
            grow(*c.xy(u, v), k % 4 != 1)
    print("Main oval and lakeside walks:", len(used), "additional trees")
