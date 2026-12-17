"""The walk from the monumental bird in 往昔园 to the first gate in 南气园.

The shop stands east of 明德楼 on the north side of the Wenda approach.
Coordinates are in metres, X east and Z south. The shop is an exterior only.
"""

import math
import random

from shapely.geometry import Point, Polygon, LineString
from shapely.ops import unary_union
from geometry import xz, pair, tint, rings

YAW = -0.125
# Aerial 40 puts the door just east of the T junction, about 13 m north
# of the centre line. Frames 43 and 44 show the gap to the exposed stair
# and the Nanqi landing. Local fit to those landmarks, not surveyed GPS.
SHOP = (-1869.65, 202.25)  # reference 3 m behind the glass doors
FRONT = 3.0
REAR = -8.4
SHOP_DEPTH = FRONT - REAR
SHOP_MIDDLE = (FRONT + REAR) * 0.5
POOL = (-1850.0, 245.0)
STEEL = 0xB6BEC1
STONE = 0xDED6C6
DARK = 0x302E2B


def outline(g):
    return [[round(x, 3), round(z, 3)] for x, z in list(g.exterior.coords)[:-1]]


def patch(x, z, w, d, yaw=YAW):
    return Polygon(
        [xz(x, z, yaw, s * w * 0.5, t * d * 0.5) for s, t in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    )


def shop_point(u, v):
    return xz(*SHOP, YAW, u, v)


def shop_footprint():
    # 碰撞比 9.44 米的墙略宽，沿用旧档判定范围。
    return patch(*shop_point(0.0, SHOP_MIDDLE), 9.46, SHOP_DEPTH + 0.04)


def shop_entry():
    """On the paved forecourt, facing the double doors from 2.8 m away."""
    return shop_point(0.0, 6.0)


def forecourt(m, data, road):
    # A flat, continuous walk from the open east end of Mingde's courtyard
    # to the west landing of the Nanqi Garden ramp (east_arch.approach).
    import east_arch

    def slab(u, v, w, d):
        return patch(*shop_point(u, v), w, d)

    court = [
        shop_point(*p)
        for p in ((-24.42, -12.24), (-18.72, -12.24), (-10.18, -4.9), (-10.18, 6.0), (-6.0, 6.0))
    ]
    west = LineString(court).buffer(1.66, cap_style="flat", quad_segs=5)
    # The courtyard has no road centreline. Join it to the public path
    # around the stair tower, using the same corner points as the paving.
    data["shopPaths"] = [
        [
            2.85,
            "",
            "footway",
            [(-1906.0, 193.27), *court, shop_entry(), shop_point(11.3, 6.0)],
            "mingde-shop-walk",
        ]
    ]
    # The existing 2.18 m sidewalk remains open along the south edge.
    # The flat east landing serves both the ramp and the marked crossing.
    join = east_arch.xy(-20.79, 12.54)
    u, v = xz(0.0, 0.0, -YAW, join[0] - SHOP[0], join[1] - SHOP[1])
    east = slab(u - 1.48, v - 4.18, 3.05, 8.36)
    terrace = slab(-1.83, 2.21, 18.44, 11.62)
    plinth = slab(0.0, REAR * 0.5, 10.45, -REAR + 1.12)
    paved = unary_union([west, east, terrace, plinth]).difference(road)
    assert isinstance(paved, Polygon) and paved.is_valid and not paved.interiors
    assert paved.contains(Point(shop_entry()).buffer(1.85))
    assert paved.contains(shop_footprint())
    data["gardenPaving"].append(outline(paved))
    tiles = m.at(*SHOP, "slabs")
    border = m.at(*SHOP, "solid")
    tiles.floor(paved, 0.055, 0xE6DCD0, 3.35)
    # The inner court paving overlaps the west end and covers the join.
    edge = paved.difference(paved.buffer(-0.129, quad_segs=4))
    edge = edge.difference(slab(u, v - 4.18, 0.49, 8.4)).difference(slab(-0.6, 8.02, 22.0, 0.48))
    border.floor(edge, 0.059, 0x998F83)
    for y in (4.66, 4.84, 7.42):
        border.floor(slab(-0.6, y, 20.0, 0.067), 0.061, 0xB7A795)
    # Two low treads stop short of the through walk. Render and ground
    # queries use the same footprints, up to the height of the door sill.
    for width, front, base, h in ((3.5, 4.08, 0.055, 0.14), (3.28, 3.55, 0.14, 0.225)):
        tread = slab(0.0, (3.02 + front) / 2, width, front - 3.02)
        border.walls(tread, base, h, 0xA7A197)
        tiles.floor(tread, h, 0xDAD6CB, 3.35)
        border.floor(slab(0.0, front - 0.055, width - 0.04, 0.055), h + 0.004, 0xF5EEE1)
        data["steps"].append([outline(tread), h + 0.004])


def bake(m, data, drive):
    rng = random.Random(172840)
    walls = data.setdefault("siteSolids", [])
    solid, metal, windows, light, cement, paving = [
        m.at(*POOL, key) for key in ("solid", "metal", "window", "glow", "cement", "slabs")
    ]
    x, z, a, half, ramp, side, _ = data["tunnels"][0]
    trench = patch(x, z, 2 * (half + ramp) + 0.42, 2 * side + 0.46, a)
    road = drive.intersection(patch(-1861.0, 225.0, 100.0, 129.0)).buffer(0.018).union(trench)

    def block(p, top, base=0.0):
        assert p.is_valid and not p.intersects(road), ("Wangxi / road overlap", p.bounds)
        walls.append([outline(p), top, base])

    def rail(a, b):
        length = math.dist(a, b)
        line = LineString([a, b])
        block(line.buffer(0.047, cap_style=2), 1.126)
        spans = math.ceil(length / 1.47)
        for j in range(5 * spans + 1):
            q = line.interpolate(j / (5 * spans), normalized=True)
            end, rad = (1.09, 0.031) if j % 5 == 0 else (0.963, 0.013)
            metal.rod((q.x, 0.102, q.y), (q.x, end, q.y), rad, STEEL, sides=6)
        for h, r in ((0.21, 0.019), (0.958, 0.019), (1.092, 0.039)):
            metal.rod(pair(a, h), pair(b, h), r, STEEL)

    # Replant the specimens in the garden and on the shop apron.
    # Old saves and the two foliage LODs share the same tree table.
    targets = [
        ((-1861.23, 226.93), (-1834.0, 231.7)),
        ((-1853.08, 239.34), (-1836.6, 241.7)),
        ((-1852.42, 225.8), (-1840.4, 253.8)),
        ((-1862.74, 240.22), (-1864.38, 246.2)),
        ((-1865.08, 231.56), (-1864.64, 236.45)),
        ((-1878.35, 209.69), (-1881.3, 192.1)),
        ((-1872.43, 209.06), (-1876.4, 188.7)),
        ((-1863.76, 206.77), (-1867.6, 190.2)),
        ((-1860.37, 207.30), (-1863.3, 194.6)),
    ]
    data["wangxiTransplants"] = []
    for src, dst in targets:
        (match,) = [t for t in data["trees"] if math.dist(t[:2], src) < 0.015]
        (inst,) = [
            p
            for key in ("plane0", "plane1", "osmanthus")
            for p in m.instances.get(key, [])
            if math.hypot(p[0] - src[0], p[2] - src[1]) < 0.012
        ]
        assert road.distance(Point(dst)) > 1.75
        inst[0], inst[2] = dst
        match[:2] = dst
        data["wangxiTransplants"].append([*src, *dst])
    for key in ("bench", "bin", "shrub"):
        seq = m.instances.get(key, [])
        seq[:] = [p for p in seq if not (-1866.7 < p[0] < -1840.2 and 221.0 < p[2] < 254.0)]
    # Keep the bench and bin together on the verge behind the shop instead
    # of across the walk from the door to the crossing.
    for key, u in (("bench", -1.4), ("bin", 0.4)):
        for p in m.instances.get(key, []):
            if -1866.0 < p[0] < -1863.0 and 209.0 < p[2] < 210.0:
                p[0], p[2] = (round(a, 3) for a in shop_point(u, REAR - 1.62))

    # Pale walkway heading into the replanted campus garden. Stripes continue
    # across the carriageway without raising the driveable surface.
    pool = Point(POOL)
    lane = LineString(
        [(-1854.8, 221.7), (-1854.4, 224.2), (-1851.8, 227.2), (-1849.0, 235.5), (-1849.5, 241.5)]
    )
    route = lane.buffer(2.4, quad_segs=5)
    # South of the road the former storefront is now a through path. Tie
    # the west pavement to the circular walk without paving over its trees.
    fork = LineString([(-1869.0, 231.1), (-1860.68, 229.71), (-1856.0, 231.5), (-1852.0, 236.8)])
    path = unary_union(
        [
            route,
            pool.buffer(6.0, quad_segs=18),
            fork.buffer(1.94, quad_segs=5),
            patch(-1856.26, 237.67, 12.6, 8.84),
            LineString([(-1852.8, 241.0), (-1856.0, 241.9), (-1864.5, 243.1), (-1868.0, 243.6)]).buffer(
                2.25
            ),
            LineString([(-1849.7, 249.0), (-1849.8, 253.0), (-1847.7, 262.0), (-1840.1, 268.5)]).buffer(
                2.53
            ),
            LineString([(-1846.0, 245.0), (-1840.0, 246.9), (-1833.3, 252.8), (-1830.9, 265.0)]).buffer(
                1.9
            ),
        ]
    )
    path = path.buffer(0.76, quad_segs=4).buffer(-0.76, quad_segs=4).difference(road)
    data["gardenPaving"] = [outline(g) for g in rings(path)]
    paving.floor(path, 0.078, 0xDDD5C5, 3.35)
    solid.floor(path.difference(path.buffer(-0.157, quad_segs=3)), 0.082, 0xA5A095, 3.0)
    for n in (3.025, 3.258, 4.87, 5.04):
        solid.floor(
            pool.buffer(n + 0.058, quad_segs=21).difference(pool.buffer(n, quad_segs=21)),
            0.086,
            0x94857A,
        )
    for t in range(12):
        yaw = t * math.pi / 6
        solid.floor(patch(*xz(*POOL, yaw, 4.09, 0), 1.54, 0.044, yaw), 0.084, 0xAB9A8D)
    for j in range(2, 15, 2):
        p = lane.interpolate(j)
        n = lane.interpolate(j + 0.15)
        yaw = math.atan2(n.y - p.y, n.x - p.x)
        solid.floor(patch(p.x, p.y, 0.3, 4.48, yaw).intersection(path), 0.083, 0xA29A8D)
    for j in range(-6, 7):
        x, z = xz(-1855.7, 216.1, YAW, 0, j * 0.75)
        solid.floor(patch(x, z, 3.8, 0.385).intersection(road), 0.073, 0xE8E5D9)
    # Full-width approach to the sculpture and two independent handrail runs.
    for a, b in [
        ((-1854.85, 239.11), (-1851.6, 238.65)),
        ((-1844.13, 235.65), (-1838.6, 229.61)),
        ((-1855.55, 241.9), (-1858.73, 242.37)),
        ((-1846.79, 232.91), (-1848.39, 228.91)),
    ]:
        rail(a, b)
    for k in range(9):
        x, z = xz(-1854.08, 238.29, YAW, 0.285 * k, 0.0)
        m.place("shrub", x, 0.07, z, rng.random() * math.tau, 0.65, 0.59, 0.76, 0xF3D59A)
    for k in range(17):
        a = -0.85 + k * 0.078
        x, z = xz(*POOL, a, 6.52 + rng.uniform(-0.16, 0.19), 0)
        m.place(
            "shrub",
            x,
            0.01,
            z,
            rng.random() * math.tau,
            0.75,
            0.76,
            0.81,
            rng.choice((0xE5E7B4, 0xF0C387, 0xE1F4BC)),
        )
    # A broad-carved boulder and the low stone verge to the left of the pool.
    verge = Polygon(
        [
            (-1860.25, 245.83),
            (-1857.39, 244.74),
            (-1855.15, 246.15),
            (-1854.92, 248.93),
            (-1856.49, 250.02),
            (-1859.94, 248.76),
        ]
    )
    verge = verge.buffer(-0.81, quad_segs=4).buffer(0.96, quad_segs=6)
    cement.walls(verge, 0.015, 0.388, 0xA79F94)
    solid.floor(verge, 0.391, 0xC2BEB9)
    solid.floor(verge.buffer(-0.16), 0.404, 0x79A04D)
    block(verge, 0.39)
    rock = (-1857.65, 246.5)
    cement.rod(pair(rock, 0.37), pair((-1857.8, 246.63), 1.09), 0.78, 0x898173, 0.52, 7)
    cement.rod(pair((-1857.8, 246.63), 1.09), pair((-1857.99, 246.73), 1.42), 0.53, 0x90897F, 0.22, 7)
    block(Point(rock).buffer(0.72, quad_segs=3), 1.40)
    for n in range(21):
        x, z = rng.uniform(-1860.0, -1855.0), rng.uniform(245.0, 250.0)
        if verge.buffer(-0.27).contains(Point(x, z)) and math.dist(rock, (x, z)) > 1.0:
            m.place(
                "shrub",
                x,
                0.388,
                z,
                rng.random() * math.tau,
                0.57,
                0.33,
                0.57,
                rng.choice((0xF3A6A3, 0xF3D18B, 0xAFE6BD)),
            )

    # Keep shop meshes in their own terrain tile north of the avenue. The
    # pool and shop collision indices keep their original order for saves.
    forecourt(m, data, road)
    # Join the new courtyard path to the road graph at the existing zebra.
    # A near miss at the kerb left the court unreachable from the S8.
    data["shopPaths"].append(
        [
            2.5,
            "",
            "footway",
            [shop_point(11.3, 6.0), (-1857.9, 209.37), (-1855.7, 216.1), *list(lane.coords)[:3]],
            "mingde-crossing",
        ]
    )
    # 水池和旧址先写入，店面和伞座后写入。旧存档沿用这个碰撞顺序。
    _shop(m, data, block, rng)


def _shop(m, data, block, rng):
    solid, metal, windows, light = [m.at(*SHOP, key) for key in ("solid", "metal", "window", "glow")]

    def shop_cube(u, v, y, w, d, h, col, batch=solid):
        batch.cube(*pair(shop_point(u, v), y), w, h, d, col, YAW, base=True)

    def panel(text, u, v, y, w, h):
        x, z = shop_point(u, v)
        data["signs"].append([text, round(x, 3), y, round(z, 3), w, h, YAW, "coffee", ""])

    # Hold the photographed threshold fixed as the ridge extends into the court.
    shop = shop_footprint()
    block(shop, 4.08)
    data["wangxiShop"] = outline(shop)

    def vertex(u, v, y):
        return pair(shop_point(u, v), y)

    depth, mid = SHOP_DEPTH, SHOP_MIDDLE
    shop_cube(0, mid, 1.922, 9.44, depth, 3.81, 0xE9E6DD)
    shop_cube(0, mid + 0.07, 0.146, 9.49, depth + 0.11, 0.172, 0x928C81)
    for direction in (1, -1):
        v = FRONT if direction > 0 else REAR
        face = [vertex(-4.72, v, 3.81), vertex(4.72, v, 3.81), vertex(0, v, 5.13)]
        solid.tri(*(face if direction > 0 else face[::-1]), 0xF8F5EE)
        u = direction * 4.94
        # Weathered red metal roof with a pale gable trim and raised seams.
        for k in range(18):
            va = 3.24 - (depth + 0.42) * k / 18
            vb = 3.24 - (depth + 0.42) * (k + 1) / 18
            roof = [vertex(0, va, 5.17), vertex(u, va, 3.82), vertex(u, vb, 3.82), vertex(0, vb, 5.17)]
            solid.quad(*(roof if direction > 0 else roof[::-1]), (0xBE553C, 0xC15B40, 0xBD533D)[k % 3])
            if k:
                solid.rod(roof[0], roof[1], 0.023, 0xE27B5E, sides=5)
        for eave in (3.24, REAR - 0.18):
            metal.rod(vertex(0, eave, 5.17), vertex(u, eave, 3.82), 0.081, 0xD0D0C7)
        shop_cube(direction * 4.87, mid, 3.774, 0.15, depth + 0.33, 0.15, 0xC3775C)
        shop_cube(direction * 4.43, 3.023, 1.562, 0.18, 0.19, 3.03, 0x514641)
        # Pale render, a rain pipe and small dark casement on each side.
        x = direction * 4.753
        shop_cube(x, mid, 3.59, 0.116, depth + 0.09, 0.152, 0xE0DDD5)
        shop_cube(x, mid, 0.315, 0.104, depth + 0.09, 0.208, 0xBAB7AE)
        for j in (0, 1):
            shop_cube(x, mid + (j - 0.5) * 5.81, 1.98, 0.088, 0.124, 3.13, 0xDAD8CF)
        metal.rod(vertex(x, REAR + 0.42, 0.24), vertex(x, REAR + 0.42, 3.76), 0.052, 0xAFB2AC)
        shop_cube(x, mid - 0.52, 1.83, 0.086, 2.36, 1.46, 0xBEBEB7)
        shop_cube(x + direction * 0.048, mid - 0.52, 1.83, 0.046, 2.22, 1.32, 0x465762, windows)
        for offset in (-0.39, 0.39):
            shop_cube(
                x + direction * 0.088, mid - 0.52 + offset, 1.83, 0.053, 0.056, 1.36, 0x383C3C, metal
            )
        shop_cube(x + direction * 0.094, mid - 0.52, 1.105, 0.225, 2.49, 0.093, 0xDAD9CD)
    solid.rod(vertex(0, 3.24, 5.17), vertex(0, REAR - 0.18, 5.17), 0.084, 0xCE694C)
    shop_cube(0, 3.048, 3.29, 9.54, 0.32, 1.0, 0x302A2A)
    shop_cube(0, 3.201, 2.802, 9.55, 0.048, 0.04, 0x554C46, metal)
    for u in (-1.61, 1.61):
        shop_cube(u, 3.21, 3.29, 0.025, 0.029, 0.92, 0x4D4442)
    panel("luckin coffee", -3.16, 3.224, 3.282, 2.91, 0.82)
    panel("德克士", 0.0, 3.224, 3.282, 3.08, 0.826)
    panel("元气森林", 3.16, 3.224, 3.282, 2.91, 0.81)

    def star_point(index):
        angle = index * math.pi / 5
        radius = 0.416 if index % 2 == 0 else 0.185
        return vertex(math.sin(angle) * radius, 3.028, 4.399 + math.cos(angle) * radius)

    center = vertex(0, 3.028, 4.399)
    for j in range(10):
        solid.tri(center, star_point(j + 1), star_point(j), 0xE3332F)
    for i in range(8):
        u = (i - 3.5) * 1.08
        shop_cube(
            u, 3.003, 1.48, 1.066, 0.048, 2.556, rng.choice((0x324450, 0x475963, 0x45525D)), windows
        )
        shop_cube(u - 0.524, 3.045, 1.48, 0.051, 0.094, 2.597, DARK, metal)
        shop_cube(u, 3.053, 2.25, 1.092, 0.081, 0.077, DARK)
        shop_cube(u, 3.055, 2.669, 0.91, 0.025, 0.032, 0xFFE1B9, light)
        if i in (3, 4):
            shop_cube((i - 3.5) * 0.305, 3.128, 1.27, 0.031, 0.07, 0.66, STEEL, metal)
        elif i in (0, 1, 6, 7):
            shop_cube(u, 3.045, 1.398, 0.77, 0.036, 0.926, 0xFDF1D6)
            shop_cube(u, 3.066, 1.717, 0.693, 0.019, 0.218, 0xBE3632 if i % 2 else 0x418858)
            for k in range(3):
                shop_cube(u, 3.07, 1.143 + k * 0.145, 0.565 - k * 0.05, 0.009, 0.057, 0x634533)
    for u, v in [(5.82, 2.93), (5.87, 0.31)]:
        pos = shop_point(u, v)
        block(Point(pos).buffer(0.51, quad_segs=3), 0.78)
        metal.rod(pair(pos, 0.095), pair(pos, 2.77), 0.039, 0xD0C9BB)
        metal.rod(pair(pos, 0.12), pair(pos, 0.17), 0.28, DARK)
        solid.rod(pair(pos, 0.689), pair(pos, 0.766), 0.493, 0xB99C75, sides=12)
        solid.rod(pair(pos, 2.21), pair(pos, 2.286), 1.21, 0x203C63, sides=10)
        solid.rod(pair(pos, 2.286), pair(pos, 2.766), 1.21, 0x326AA3, 0.059, 10)
        for k in (-1, 1):
            q = shop_point(u + 0.15, v + k * 0.802)
            block(Point(q).buffer(0.212, quad_segs=2), 0.473)
            solid.rod(pair(q, 0.085), pair(q, 0.435), 0.171, 0x534538, 0.136)
            solid.rod(pair(q, 0.429), pair(q, 0.475), 0.226, 0x925F46, sides=10)


def shop_planters(m, data, drive):
    """Keep the two new planter contacts after the older scenery IDs."""
    solid = m.at(*SHOP, "solid")
    for side in (-1, 1):
        u = side * 3.13
        box = patch(*shop_point(u, 3.55), 2.46, 0.733)
        assert not box.intersects(drive)
        data["siteSolids"].append([outline(box), 0.688, 0.041])
        solid.walls(box, 0.06, 0.62, 0x80513C)
        solid.walls(box.buffer(0.022, join_style=2), 0.59, 0.669, 0xB47A53)
        solid.floor(box.buffer(0.022, join_style=2), 0.669, 0xB47A53)
        solid.floor(box.buffer(-0.074, join_style=2), 0.675, 0x47372C)
        for t in range(12):
            p = shop_point(u - 1.095 + t * 0.199, 3.922)
            solid.cube(*pair(p, 0.342), 0.018, 0.49, 0.02, 0x5E3F30, YAW)
        for t in range(6):
            x, z = shop_point(u - 1.0 + 0.4 * t, 3.55)
            m.place(
                "shrub",
                x,
                0.648,
                z,
                t * 1.23,
                0.33,
                0.32 + 0.06 * (t % 2),
                0.31,
                (0xF5EEAD, 0xD8EFC5, 0xE3E696)[t % 3],
            )
