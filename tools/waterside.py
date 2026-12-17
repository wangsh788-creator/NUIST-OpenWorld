"""Waterfront furniture for the existing campus survey. Coordinates in metres.

The rail follows the exposed edge after cutting the actual bridge and path
footprints out of each water polygon. A branch therefore gets a junction
instead of two unrelated barriers projecting across each other's entrances.
"""

import math
from shapely import line_merge
from shapely.geometry import LineString, Point, Polygon
from shapely.ops import unary_union
from geometry import lines, rings, xz

PATHS = {"footway", "path", "steps", "cycleway", "pedestrian"}


def gate_apron(data):
    # Fan the riverside walk out into the existing inspection and turning
    # space. Use the surveyed route itself as the centre of each section.
    axis = next((LineString(p) for w, n, k, p, i in data["roads"] if i == "1057158539"), None)
    if axis is None:
        return Polygon()
    anchor = axis.project(Point(-1174.4, 407.9))
    left = []
    right = []
    for delta, r in ((-4.88, 3.21), (-1.28, 3.21), (3.44, 3.22), (11.65, 1.35)):
        s = anchor + delta
        q = axis.interpolate(s)
        a = axis.interpolate(s - 0.5)
        b = axis.interpolate(s + 0.5)
        angle = math.atan2(b.y - a.y, b.x - a.x)
        left.append(xz(q.x, q.y, angle, 0.0, r))
        right.append(xz(q.x, q.y, angle, 0.0, -r))
    return Polygon(left + right[::-1])


def deck_geometry(data, wet):
    drive = []
    walk = [gate_apron(data).buffer(-0.071)]
    edges = []
    crossings = []
    for width, _, kind, points, ident in data["roads"]:
        axis = LineString(points)
        if axis.distance(wet) > width * 0.5 + 9.0:
            continue
        walking = kind in PATHS
        radius = width * 0.5
        road = axis.buffer(radius, quad_segs=4)
        if walking:
            walk.append(road.buffer(-0.071, quad_segs=3))
        else:
            drive.append(road.buffer(2.018, quad_segs=3))
        edges.append(axis.buffer(radius - 0.257 if walking else radius + 0.49, quad_segs=4))
        if axis.intersection(wet).length > 0.5:
            crossings.append(road.buffer(13.0, quad_segs=4))
    return tuple(unary_union(v) for v in (drive, walk, edges, crossings))


def narrow_medians(wet, drive):
    # Two carriageways on the same crossing leave a slit just half a metre
    # wide. Give them a shared median instead of trapping a swimmer between
    # two long, opposing railings.
    return [
        part.buffer(0.46, join_style=2)
        for part in rings(wet.difference(drive))
        if 0.5 < part.area < 28.0
        and part.buffer(-0.68).is_empty
        and part.boundary.intersection(drive).length > 12.0
    ]


def reserves(data):
    # Keep the canal checkpoint, its officer and the existing gate 4 landing
    # open. The bay is 72 m upstream, aligned with the riverside walk.
    pads = [
        Point(-1174.4, 407.9).buffer(5.52),
        Point(-1171.375, 410.999).buffer(3.21),
        Point(-1169.8, 383.9).buffer(5.15),
        Point(-1244.932, 393.391).buffer(2.76),
        Point(-1245.51, 396.437).buffer(2.38),
    ]
    for x, z, angle, half, ramp, width, _ in data["tunnels"]:
        pads.append(
            Polygon(
                [
                    xz(x, z, angle, u * (half + ramp + 3.0), v * (width + 2.5))
                    for u, v in ((1, 1), (-1, 1), (-1, -1), (1, -1))
                ]
            )
        )
    for name, x, z, kind, _ in data["pois"]:
        if kind in ("gate", "tunnel"):
            pads.append(Point(x, z).buffer(8.0))
    return unary_union(pads)


def landings(pond, region, deck, nogo):
    """Accessible breaks in each reach. Keep the long-established swim route."""
    dryedge = (
        pond.boundary.intersection(region).difference(deck.buffer(4.4)).difference(nogo.buffer(4.1))
    )
    possible = []
    bank = pond.exterior
    for segment in lines(dryedge):
        if segment.length < 5.0:
            continue
        for j in range(1 + int(segment.length / 4.0)):
            t = 2.25 + (segment.length - 4.5) * j / max(1, int(segment.length / 4.0))
            q = segment.interpolate(t)
            p = bank.project(q)
            a = bank.interpolate((p - 1.71) % bank.length)
            b = bank.interpolate((p + 1.71) % bank.length)
            if a.distance(b) < 3.41:
                continue
            angle = math.atan2(b.y - a.y, b.x - a.x)
            if not pond.contains(Point(xz(q.x, q.y, angle, 0.0, -1.0))):
                angle += math.pi
            sample = lambda r: Point(xz(q.x, q.y, angle, 0.0, r))
            if not pond.contains(sample(-4.0)) or pond.contains(sample(3.0)):
                continue
            possible.append((q, angle, 2.12))
    result = []
    if pond.contains(Point(-2393.0, 223.0)):
        p = Point(-2393.0, 175.86)
        result.append((p, math.pi, 3.95))
    for reach in sorted(rings(pond.difference(deck)), key=lambda p: -p.area):
        if reach.area < 18.0 or not reach.intersects(region):
            continue
        available = [c for c in possible if reach.distance(c[0]) < 0.01]
        chosen = [c for c in result if reach.distance(c[0]) < 0.01]
        target = max(1, math.ceil(dryedge.intersection(reach.buffer(0.03)).length / 163.0))
        if not chosen and available:
            start = min(available, key=lambda c: c[0].distance(reach.centroid))
            result.append(start)
            chosen.append(start)
        while len(chosen) < target and available and chosen:

            def separation(item):
                return min(item[0].distance(site[0]) for site in chosen)

            next_one = max(available, key=separation)
            if separation(next_one) < 31.0:
                break
            result.append(next_one)
            chosen.append(next_one)
    return result


def layout(data):
    ponds = [Polygon(p).buffer(0) for p in data["water"]]
    wet = unary_union(ponds)
    core = unary_union([Polygon(p).buffer(0) for p in data["campus"]])
    drive, walk, travel, cross = deck_geometry(data, wet)
    medians = narrow_medians(wet, drive)
    drive = unary_union([drive, *medians])
    deck = drive.union(walk)
    region = core.buffer(76.0).union(cross)
    nogo = reserves(data)
    # This surveyed footbridge sits on a short strip of solid ground between
    # the two mapped ends of the west canal. Return the rails to both banks.
    link = next((LineString(p) for w, n, k, p, i in data["roads"] if i == "971606031"), None)
    rails = []
    ports = []
    for pond in ponds:
        if not pond.intersects(region):
            continue
        margin = pond.buffer(0.181, join_style=2, mitre_limit=1.43)
        if link and pond.distance(link) < 6.0:
            lobby = link.buffer(7.0, cap_style=2)
            for side in (-1, 1):
                part = link.buffer(side * 7.0, single_sided=True).intersection(lobby)
                if part.intersection(pond).area > 2.0:
                    margin = margin.union(part.intersection(pond.buffer(5.85)))
        wetedge = margin.difference(deck)
        # Suppress sub-foot slivers between an embankment and parallel path.
        wetedge = wetedge.buffer(-0.27, join_style=2).buffer(0.27, join_style=2)
        gaps = landings(pond, region, deck, nogo)
        ports.extend(gaps)
        exclusion = unary_union([nogo, travel, *[q.buffer(r) for q, a, r in gaps]])
        shore = wetedge.boundary.intersection(region).difference(exclusion)
        for run in lines(line_merge(shore)):
            if run.length < 0.93:
                continue
            pts = list(run.simplify(0.051, preserve_topology=True).coords)
            for a, b in zip(pts, pts[1:]):
                length = math.dist(a, b)
                if length < 0.032:
                    continue
                mid = Point((a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5)
                kind = 2 if walk.distance(mid) < 0.114 else 1 if drive.distance(mid) < 0.114 else 0
                # Limit the area of each rectangle's spatial-index bounds.
                parts = max(1, math.ceil(length / 31.0))

                def at(t):
                    return [round(x + (y - x) * t / parts, 3) for x, y in zip(a, b)]

                for j in range(parts):
                    rails.append([*at(j), *at(j + 1), kind])
    if data.get("lotusPaths"):
        import lotus_walk

        lotus_walk.openings(rails)
    return rails, ports, medians


NAMES = ("riverBank", "riverBridge", "riverWalk")
IRON = 0x264749
TEAL = 0x39615E
BRASS = 0xC49C61
STONE = 0xC2C4BA
DARK = 0x506263


def prototypes(m):
    # Each bay spans two metres in local +X. Only the length scales.
    # Posts are separate so every corner uses one full-width, plumb column.
    for role, name in enumerate(NAMES):
        b = m.prefab(name)
        if role == 0:
            b.cube(0, 0.062, 0, 2.0, 0.132, 0.173, 0xABAE9E, base=True)
            b.cube(0, 0.134, 0, 2.0, 0.027, 0.185, STONE)
            b.rod((-1.0, 1.098, 0), (1.0, 1.098, 0), 0.042, IRON, sides=8, cap=False)
            for h in (0.297, 0.565, 0.85):
                b.cube(0, h, 0, 2.0, 0.034, 0.036, TEAL, base=True)
            for x in (-0.49, 0.49):
                b.cube(x, 0.676, 0, 0.032, 0.80, 0.042, IRON, base=True)
            b.cube(0, 0.939, 0, 2.0, 0.023, 0.029, 0x54736C, base=True)
        else:
            # A shallow fascia, never a solid wall across the channel.
            b.cube(0, -0.049, 0, 2.0, 0.229, 0.191, 0x969F9F, base=True)
            b.cube(0, 0.086, 0, 2.0, 0.064, 0.221, 0xDBD9CA, base=True)
            b.cube(0, 0.218, 0, 2.0, 0.058, 0.062, DARK, base=True)
            b.cube(0, 0.981, 0, 2.0, 0.049, 0.062, IRON, base=True)
            if role == 1:
                # Stone bridge caps and an inset double diamond in the ironwork.
                b.cube(0, 1.142, 0, 2.0, 0.091, 0.152, 0xADB7B5, base=True)
                b.cube(0, 1.196, 0, 2.0, 0.023, 0.144, 0xD4D8CC)
                for x in (-0.802, -0.612, 0.612, 0.802):
                    b.cube(x, 0.59, 0, 0.036, 0.755, 0.038, IRON, base=True)
                for r, col in ((0.528, TEAL), (0.304, BRASS)):
                    for sign in (-1, 1):
                        for y in (-1, 1):
                            b.rod(
                                (sign * r, 0.595, 0),
                                (0, 0.595 + y * 0.73 * r, 0),
                                0.026,
                                col,
                                sides=4,
                                cap=False,
                            )
                b.rod((0, 0.595, -0.047), (0, 0.595, 0.047), 0.064, BRASS, sides=8)
            else:
                # Timber-capped pedestrian span with a lighter lattice.
                b.cube(0, 1.122, 0, 2.0, 0.048, 0.098, IRON, base=True)
                b.cube(0, 1.169, 0, 2.0, 0.056, 0.132, 0x986342, base=True)
                b.cube(0, 1.202, 0, 2.0, 0.014, 0.118, 0xB78457)
                for x in (-0.745, -0.25, 0.25, 0.745):
                    s = math.copysign(0.137, x)
                    b.rod((x - s, 0.212, 0), (x + s, 0.986, 0), 0.023, TEAL, sides=5, cap=False)
                b.cube(0, 0.619, 0, 2.0, 0.025, 0.054, 0x527D78, base=True)
        post = m.prefab(name + "Post")
        if role == 1:
            post.cube(0, 0.56, 0, 0.156, 1.208, 0.162, STONE, base=True)
            post.cube(0, 0.124, 0, 0.203, 0.243, 0.205, 0x98A5A2, base=True)
            post.cube(0, 1.09, 0, 0.183, 0.056, 0.185, 0x7B9092, base=True)
            post.cube(0, 1.181, 0, 0.218, 0.078, 0.22, 0xDAD9CA, base=True)
            post.cube(0, 0.632, 0, 0.084, 0.557, 0.166, 0x879396, base=True)
        else:
            top = 1.108 if role == 0 else 1.18
            post.cube(0, top * 0.5, 0, 0.073, top, 0.083, IRON, base=True)
            post.cube(0, 0.171, 0, 0.136, 0.109, 0.138, DARK, base=True)
            post.cube(0, 0.244, 0, 0.092, 0.046, 0.098, BRASS, base=True)
            post.cube(0, top - 0.162, 0, 0.095, 0.047, 0.098, 0x68938B, base=True)
            post.cube(0, top - 0.045, 0, 0.094, 0.079, 0.105, IRON, base=True)
    pier = m.prefab("riverPier")
    pier.cube(0, 0.55, 0, 0.173, 1.12, 0.183, 0xB1B3A8, base=True)
    pier.cube(0, 0.105, 0, 0.213, 0.228, 0.222, 0x758682, base=True)
    pier.cube(0, 1.074, 0, 0.202, 0.049, 0.207, IRON, base=True)
    pier.cube(0, 1.119, 0, 0.224, 0.044, 0.221, 0xD1D0BA, base=True)
    pier.cube(0, 0.833, 0, 0.179, 0.058, 0.19, BRASS, base=True)
    shore = m.prefab("riverLanding")
    shore.cube(0, 0.012, 0.628, 2.96, 0.068, 1.32, 0xA1AAA3, base=True)
    for j in range(8):
        shore.cube(0, 0.051, 0.075 + 0.155 * j, 2.93, 0.016, 0.142, 0xCEB798 if j % 2 else 0xD3C2A4)
    for x in (-1.27, 1.27):
        shore.cube(x, 0.062, 0.634, 0.048, 0.01, 1.257, 0xE3B65E)
        for t in (-0.183, 0.183):
            shore.rod((x + t, -0.814, -0.068), (x + t, 0.027, -0.068), 0.023, DARK, sides=6)
        for y in (-0.193, -0.433, -0.673):
            shore.rod((x - 0.19, y, -0.08), (x + 0.19, y, -0.08), 0.023, 0xDAC496, sides=6)
    ring = m.prefab("riverBuoy")
    ring.cube(0, 0.82, 0.058, 0.104, 0.099, 0.125, DARK, base=True)

    def pt(j):
        return (0.186 * math.cos(math.tau * j / 24), 0.77 + 0.186 * math.sin(math.tau * j / 24), 0.127)

    for i in range(24):
        ring.rod(pt(i), pt(i + 1), 0.038, 0xF3EDE0 if i % 6 < 2 else 0xE97834, sides=6, cap=False)


def bake(m, data):
    rails, ports, medians = layout(data)
    data["waterRails"] = rails
    prototypes(m)
    for platform in [gate_apron(data), *medians]:
        if platform.is_empty:
            continue
        base = m.at(platform.centroid.x, platform.centroid.y, "paving")
        base.floor(platform, 0.058, 0xD2D2CC, 4.9)
        base.walls(platform, -0.16, 0.058, 0xA6ADA6)
        data["steps"].append(
            [[[round(x, 3), round(z, 3)] for x, z in platform.exterior.coords[:-1]], 0.086]
        )
    joints = {}
    total = 0.0
    for x, z, X, Z, role in rails:
        angle = math.atan2(Z - z, X - x)
        length = math.hypot(X - x, Z - z)
        total += length
        n = max(1, round(length / (2.41 if role else 2.67)))
        name = NAMES[role]
        for j in range(n):

            def point(t):
                return (x + (X - x) * t / n, z + (Z - z) * t / n)

            a, b = point(j + 0.5)
            m.place(name, a, 0, b, angle, length / (2 * n), 1.0, 1.0)
            if j:
                a, b = point(j)
                m.place(name + "Post", a, 0, b, angle)
        for pt in ((x, z), (X, Z)):
            joints.setdefault(pt, []).append((role, angle))
    for (x, z), ends in joints.items():
        role, angle = ends[0]
        terminal = len(ends) != 2 or role != ends[-1][0]
        m.place("riverPier" if terminal else NAMES[role] + "Post", x, 0, z, angle)
    for q, angle, r in ports:
        m.place("riverLanding", q.x, 0, q.y, angle)
        x, z = min(joints, key=lambda p: math.dist(p, xz(q.x, q.y, angle, r, 0.18)))
        if math.dist((x, z), (q.x, q.y)) < r + 0.25:
            m.place("riverBuoy", x, 0, z, angle)
    print("Waterfront", len(rails), "colliders,", round(total, 1), "m,", len(ports), "access points")
