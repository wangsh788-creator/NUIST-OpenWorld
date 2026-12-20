"""China Meteorological Valley. ENU in metres, massing ordered from Gaoxin Road.
Heights, storeys, roof setbacks, terraces and the two connectors follow the
Jiangbei New Area 2024 public amendment sheets 5–10. At game scale the atrium,
shop signage, paving, landscape planting and window subdivisions are suggestions.
Existing entrance streets and six OSM ground rings are preserved in campus.py.
"""

from geometry import *
from shapely.geometry import box as rectangle, LineString, Point
from shapely.geometry.polygon import orient
from shapely.affinity import rotate, translate
from shapely.ops import unary_union
import random

sys.path.insert(1, str(base.parents[1] / "tools"))
from source_map import shape

# The built envelopes are linked by reference to the original OSM data so
# there is only one alignment for map, facade, ground route and collision.
SITES = [
    ("1424945038", 9, 3, 21.40),
    ("1424945036", 22, 8, 34.95),
    ("1424945037", 22, 8, 34.95),
    ("1424945039", 8.7, 8, 34.95),
    ("1424945040", 8.7, 5, 22.35),
    ("1316305740", 8.7, 5, 22.35),
]
# The school map labels the buildings from west to east. Keep the existing
# mesh order and construction variants so saved collisions remain stable.
# Source: map.nuist.edu.cn, directory IDs 10340–10345.
BUILDING_NUMBERS = (6, 3, 2, 1, 4, 5)
center = (-1921.0, 492.0)
limestone = mat("PaleSandstone", "e6e3db")
side = mat("SandstoneReveal", "a6a69e")
zinc = mat("AnodisedSilver", "cccfd0", "metal")
light = mat("SilverScreen", "edf1ea", "metal")
cool = mat("SlateBand", "64737b", "metal")
wall = mat("PodiumStone", "373f45")
deep = mat("Recess", "162631")
ash = mat("ShadowGap", "354652")
bronze = mat("AluminiumChampagne", "b58c64", "metal")
ochre = mat("OchreShutter", "8e694d")
glass = [
    mat("ValleyGlass" + str(i), c, "glass")
    for i, c in enumerate(
        ["355363", "405f72", "5d7887", "8da4ab", "9aafb2", "233f4d", "45687a", "6f8e98"]
    )
]
turf = mat("Pistacia", "5f7d48")
hedge = mat("TeaTree", "40623c")
chartreuse = mat("Privet", "839549")
tree = mat("TreeBark", "69513c")
umbr = mat("BlackFrame", "2a353f", "metal")
white = mat("EnamelLetter", "f7f7ea")
led = mat("WindowLight", "ffe4ad", "glow")
cyan = mat("BrandBlue", "14749b")
sky = mat("WeatherLine", "78d0e4", "glow")
slate = mat("Bluestone", "808787")
navy = mat("CobaltPanels", "19405b")
mist = mat("BrushedPearl", "cdd0ce")
stone = mat("LightGranite", "d8d6d1")
roof = mat("PaleMembrane", "969b9b")
path = mat("Boardwalk", "b8a58b")
amber = mat("GuideLight", "ffcf8c", "glow")
walnut = mat("Iroko", "9b6640")
char = mat("TerracePost", "576771")
bold = "msyhbd.ttc"
rng = random.Random(320111)


def unit(x, y):
    return x / hypot(x, y), y / hypot(x, y)


def corners(pg):
    return list(orient(pg, sign=1).exterior.coords)[:-1]


def sweep(m, pg):
    pts = corners(pg)
    for (x, y), (a, b) in zip(pts, pts[1:] + pts[:1]):
        if hypot(a - x, b - y) < 0.015:
            continue
        yield m.place((x + a) * 0.5, (y + b) * 0.5, 0, atan2(b - y, a - x)), hypot(a - x, b - y)


def slab(m, g, h, thick, colour, soffit=False):
    m.prism(colour, corners(g), h, thick, True, soffit)


def skydeck(m, base, top, h, story):
    # Clipped gardens only on the newly exposed faces of a receding floor.
    for frame, w in sweep(m, base):
        if w < 5:
            continue
        p = frame.xyz((0, 1.36, 0))
        tx, ty, tz = m.rot[:3]
        c, s = m.rot[3:]
        x, y = p[0] - tx, p[1] - ty
        if top.distance(Point(c * x + s * y, c * y - s * x)) < 0.4:
            continue
        frame.box(char, 0, 0.145, h + 0.16, w, 0.088, 0.076)
        frame.box(light, 0, 0.145, h + 1.02, w, 0.063, 0.062)
        for x in span(max(2, round(w / 1.8)), w / max(2, round(w / 1.8))):
            frame.box(zinc, x, 0.15, h, 0.054, 0.065, 1.07)
        for j in range(int((w - 2.0) / 5.2)):
            x = 4.0 + 5.2 * j - w * 0.5
            frame.box(side, x, 0.61, h, 3.84, 0.71, 0.43)
            frame.box(
                hedge if j % 3 else turf, x, 0.61, h + 0.42, 3.67, 0.601, 0.29 + rng.random() * 0.22
            )


def floorplan(pg, no, k):
    if not k:
        return pg
    a, b, c, d = pg.bounds
    if no == 1:
        # A low, faceted exchange hall with a deep top-storey overhang.
        return pg.buffer((-0.72 if k == 1 else -0.15), join_style="mitre")
    if no <= 4:
        # 8F buildings along Longshan have a smooth street face. The ends
        # and garden facades recede by an extra bay on the upper floors.
        l = 1.43 * max(0, k - 1) if no in (2, 4) else 0.12 * k
        r = 1.57 * max(0, k - 1) if no == 3 else 0.08 * k
        hi = 1.35 * max(0, k - 1) + 0.38 * k
        return pg.intersection(rectangle(a + l, b - 0.02, c - r, d - hi)).simplify(0.09)
    lo = 2.55 * k if no == 6 else 0.63 * k
    return pg.intersection(
        rectangle(a + lo, b + 0.47 * k, c - 1.04 * k, d - (3.42 * k if no == 5 else 0.87 * k))
    ).simplify(0.09)


def windows(frame, w, h, t, k, no, portal):
    if w < 0.48:
        frame.panel(side, 0, 0, h, w, t)
        return
    # Continuous spandrels, shadow gaps, clear glass, fins and operable vents.
    ground = k == 0
    count = max(1, round(w / (1.92 if no == 1 else 1.76 if ground else 1.63)))
    cell = w / count
    sill = 0.24 if ground else 0.93 if no in (2, 3, 4) else 0.64
    ha = t - sill - 0.27
    frame.panel(ash, 0, -0.005, h, w, t)
    frame.box(wall if ground else cool, 0, -0.016, h, w, 0.043, sill)
    frame.box(
        zinc if ground else limestone, 0, -0.089, h + t - 0.245, w + 0.013, 0.197, 0.245, True, True
    )
    if not ground:
        frame.panel(light if no != 1 else bronze, 0, -0.083, h + 0.05, w, sill - 0.09)
        frame.panel(ash, 0, -0.086, h + sill * 0.31, w, 0.042)
    for j in range(count):
        u = (j + 0.5) * cell - w * 0.5
        if portal and abs(u) < 3.25 and ground:
            continue
        grade = min(7, max(0, (3 if k > 4 else 2 if k else 1) + rng.choice([-1, 0, 0, 0, 1])))
        gl = glass[grade] if not ground else glass[rng.choice([0, 1, 5, 5, 6])]
        if j % 11 == 1 and k and (k + no * 5 + j) % 7 == 1:
            gl = led
        frame.panel(gl, u, -0.055, h + sill, cell - 0.051, ha)
        frame.panel(ash, u, -0.062, h + t - 0.98, cell - 0.028, 0.054)
        if not ground and (j + k) % 7 == 1:
            frame.panel(umbr, u, -0.076, h + sill, cell - 0.055, 0.45)
            for n in range(3):
                frame.panel(cool, u, -0.083, h + sill + 0.116 * n + 0.063, cell - 0.06, 0.026)
        if ground:
            if j % 3 == 0:
                frame.box(stone, u - cell * 0.5, -0.101, h, 0.33, 0.397, t - 0.27)
            else:
                frame.panel(zinc, u - cell * 0.5, -0.064, h, 0.061, t - 0.261)
            frame.panel(mist, u, -0.088, h + 1.04, cell - 0.032, 0.056)
        elif no in (2, 3, 4):
            # Alternating vertical ventilation fins, paired like the 3# elevation.
            if j % 2 == k % 2:
                wide = 0.21 if j % 4 < 2 else 0.117
                frame.box(light, u - cell * 0.5, -0.126, h + 0.078, wide, 0.325, t - 0.158, True, True)
                frame.panel(ash, u - cell * 0.5 + 0.162, -0.092, h + 0.22, 0.077, t - 0.57)
            else:
                frame.panel(zinc, u - cell * 0.5, -0.07, h + 0.15, 0.063, t - 0.35)
        elif no == 1:
            frame.box(
                bronze if j % 3 else limestone, u - cell * 0.5, -0.16, h, 0.19, 0.32, t, True, True
            )
            frame.panel(ash, u, -0.085, h + sill + 0.29, cell - 0.015, 0.073)
        else:
            frame.panel(zinc, u - cell * 0.5, -0.092, h, 0.072, t)
            if j % 3 == 0:
                frame.box(white, u - cell * 0.5, -0.136, h, 0.136, 0.296, t)
    if portal and ground:
        frame.box(deep, 0, -0.091, h, 7.72, 0.18, t - 0.37)
        for u in span(6, 1.164):
            frame.panel(glass[1], u, -0.193, h + 0.08, 1.095, 2.85)
            frame.box(zinc, u - 0.556, -0.216, h + 0.055, 0.062, 0.047, 2.93)
            frame.box(zinc, u + (0.422 if u < 0 else -0.422), -0.274, h + 0.773, 0.048, 0.063, 0.853)
            frame.panel(white, u, -0.205, h + 1.24, 1.11, 0.061)
        frame.box(umbr, 0, -1.0, h + 3.525, 9.61, 2.46, 0.164, True, True)
        frame.box(led, 0, -2.241, h + 3.578, 9.54, 0.03, 0.045)
        frame.text(white, f"{BUILDING_NUMBERS[no - 1]:02d}", 0, -0.222, h + 3.207, 0.354, 0.371, 0.297, bold)
        if t > 4.5:
            frame.text(
                zinc,
                "气象谷美食城" if BUILDING_NUMBERS[no - 1] == 5 else "中国气象谷",
                0,
                -0.217,
                h + 4.14,
                0.566,
                0.538,
                0.769,
                bold,
            )
        for u in (-4.23, 4.23):
            frame.tube(zinc, (u, -0.19, h + 4.34), (u, -1.91, h + 3.61), 0.04, 5)


def build(m, no):
    oid, rot, floors, H = SITES[no - 1]
    pg = shape(oid)
    x, z = round(pg.centroid.x), round(pg.centroid.y)
    pg = rotate(translate(pg, -x, -z), rot, origin=(0, 0))
    pg = Polygon([(a, -b) for a, b in pg.exterior.coords])
    local = m.place(x - center[0], center[1] - z, 0, rot * pi / 180)
    levels = [floorplan(pg, no, k) for k in range(floors)]
    gnd = 6.21 if no == 1 else 4.95
    hd = (H - gnd - 0.98) / (floors - 1)
    for k, p in enumerate(levels):
        bh = 0.034 if not k else gnd + (k - 1) * hd
        t = gnd - 0.034 if not k else hd
        slab(local, p.buffer(0.138, join_style="mitre"), bh, 0.122, side, True)
        for frame, w in sweep(local, p):
            windows(frame, w, bh, t, k, no, w > 26.1 if no != 1 else w > 23.4)
        if k + 1 < floors:
            skydeck(local, p, levels[k + 1], bh + t, k)
    p = levels[-1]
    top = H - 0.98
    slab(local, p.buffer(0.22, join_style="mitre"), top, 0.33, limestone, True)
    slab(local, p.buffer(0.06, join_style="mitre"), top + 0.33, 0.20, roof)
    for edge, w in sweep(local, p):
        edge.box(zinc, 0, 0.01, top + 0.32, w, 0.229, 0.655)
        edge.box(light, 0, 0.01, H - 0.044, w + 0.04, 0.289, 0.072)
    # The mechanical roof is pulled back behind the parapet.
    c = p.centroid
    size = min(25.5, (p.bounds[2] - p.bounds[0]) * 0.57)
    local.box(cool, c.x, c.y, H - 0.57, size, 6.85, 0.56)
    local.box(ash, c.x, c.y, H - 0.01, size, 6.76, 0.21)
    for u in span(max(2, int(size / 2.41)), 2.35, c.x):
        local.box(zinc, u, c.y, H + 0.21, 1.912, 5.9, 0.169)
        for j in (-1, 1):
            local.cyl(ash, u, c.y + 1.48 * j, H + 0.379, 0.732, 0.067, n=9)
    # A large readable tower number, positioned halfway up a public wall.
    sidewalls = [f for f, w in sweep(local, pg) if w > 16.0]
    for f in sidewalls[:2]:
        f.box(navy, -5.14, -0.318, 0.54, 1.93, 0.144, 3.84)
        f.text(white, f"{BUILDING_NUMBERS[no - 1]:02d}", -5.14, -0.399, 3.19, 0.761, 0.954, 0.734, bold)
        f.text(white, "气象谷", -5.14, -0.398, 2.07, 0.401, 0.385, 0.48, bold)
        f.box(amber, -5.14, -0.401, 1.708, 1.186, 0.038, 0.045)
    return pg


def frame(m, x, z, a=0):
    return m.place(x - center[0], center[1] - z, 0, a)


def bridge(m, a, b, d):
    x, z = a
    u, v = b
    f = frame(m, (x + u) * 0.5, (z + v) * 0.5, atan2(z - v, u - x))
    w = math.dist(a, b)
    f.extras.setdefault("canopies", []).append([f.rect_world(0, 0, w, d), 5.05, 4.48])
    f.box(zinc, 0, 0, 4.74, w, d, 0.31, True, True)
    f.box(cool, 0, 0, 4.48, w, d - 0.72, 0.264, True, True)
    for side in (-1, 1):
        f.box(white, 0, side * d * 0.5, 4.64, w, 0.16, 0.435, True, True)
        f.box(led, 0, side * (d * 0.5 - 0.51), 4.444, w, 0.163, 0.051, True, True)
    for x in span(round(w / 0.62), w / round(w / 0.62)):
        f.box(ochre, x, 0, 4.38, 0.106, d - 0.44, 0.224, True, True)
        f.box(roof, x, 0, 5.05, 0.17, d - 0.284, 0.036)
    for x in (-w * 0.5 + 3.87, w * 0.5 - 3.87):
        for y in (-d * 0.5 + 0.48, d * 0.5 - 0.48):
            f.cyl(white, x, y, 0.06, 0.225, 4.54, 9)
            f.cyl(cool, x, y, 0, 0.24, 0.42, 10)
            f.rect_blocker(x, y, 0.414, 0.414)


def planting(f, x, y, w, d, sit=False):
    f.box(slate, x, y, 0.04, w, d, 0.35)
    f.box(mist, x, y, 0.39, w + 0.11, d + 0.08, 0.11)
    f.box(hedge, x, y, 0.5, w - 0.19, d - 0.17, 0.24)
    for j, u in enumerate(span(max(1, int(w // 1.1)), 1.064, x)):
        f.ball(
            turf if j % 3 else chartreuse,
            (u, y, 0.692),
            0.61,
            d * 0.46,
            0.32 + rng.random() * 0.12,
            7,
            3,
        )
    if sit:
        f.box(umbr, x, y - d * 0.5 - 0.214, 0.08, w - 0.31, 0.42, 0.32)
        for j in range(5):
            f.box(walnut, x, y - d * 0.5 - 0.08 - 0.098 * j, 0.4, w - 0.3, 0.082, 0.057)
    f.extras.setdefault("canopies", []).append(
        [f.rect_world(x, y - (0.24 if sit else 0), w, d + (0.48 if sit else 0)), 0.79, 0.038]
    )


def garden_light(f, x, y):
    f.cyl(cool, x, y, 0.047, 0.082, 3.62, 8)
    f.cyl(zinc, x, y, 0.05, 0.125, 0.41, 8)
    f.cyl(led, x, y, 3.65, 0.12, 0.56, 8, 0.145)
    f.cyl(wall, x, y, 4.21, 0.235, 0.066, 9)
    f.extras.setdefault("columns", []).append([*f.uv(x, y), 0.124])


def monument(f):
    # Low, two-sided monument in a planted granite bench. Its approach is a
    # clear line from the gate to the central walk, even at scooter speed.
    f.box(slate, 0, 0, 0.031, 15.67, 2.95, 0.213)
    f.box(wall, 0, 0, 0.243, 14.87, 1.08, 2.43)
    f.box(white, 0, 0, 2.67, 14.93, 1.13, 0.06)
    for face in (f, f.place(angle=pi)):
        face.panel(navy, 0, -0.55, 0.32, 14.74, 2.299)
        face.panel(cyan, 0, -0.551, 0.464, 14.72, 0.08)
        face.panel(sky, 0, -0.552, 2.441, 14.72, 0.044)
        # Original circular motif, three traces above a segmented horizon.
        for j in range(3):
            a = [
                (-5.34 + 0.73 * cos(i * pi / 18), -0.621, 1.54 + 0.73 * sin(i * pi / 18) + 0.133 * j)
                for i in range(-9, 8)
            ]
            face.loop(white if j == 0 else sky, a, 0.041, 6, False)
        for j in range(2):
            face.box(white, -5.49, -0.605, 1.22 + j * 0.188, 1.06, 0.108, 0.071)
        face.text(white, "中国气象谷", 0.82, -0.606, 1.695, 1.164, 1.142, 2.065, bold)
        face.text(
            white,
            "CHINA   METEOROLOGICAL   VALLEY",
            0.87,
            -0.609,
            0.861,
            0.149,
            0.196,
            0.265,
            "arial.ttf",
        )
        for x in (-5.0, -2.1, 0.8, 3.7, 6.4):
            face.box(umbr, x, -0.857, 0.243, 0.624, 0.328, 0.144)
            face.box(led, x, -0.857, 0.389, 0.567, 0.301, 0.016)
    f.extras.setdefault("canopies", []).append([f.rect_world(0, 0, 15.48, 2.87), 2.71, 0.03])
    for side in (-1, 1):
        planting(f, side * 9.84, 0, 3.69, 2.74, True)
        garden_light(f, side * 12.35, 0)


def outdoor(m):
    bridge(m, (-1913.84, 508.9), (-1890.62, 499.16), 6.92)
    bridge(m, (-2032.04, 538.91), (-2037.38, 497.1), 8.36)
    monument(frame(m, -1860.68, 451.13, pi + 0.149))
    monument(frame(m, -1817.4, 513.57, 0.391))
    # Public garden fronts on the two streets. Angular bands pick up the
    # surface of the visitor hall and make the path legible from above.
    p = frame(m, -1880.45, 430.8, 0.149)
    for x in (-4.23, 4.23):
        p.floor(slate, x, 0, 0.045, 0.264, 35.0)
        p.floor(mist, x + 0.288, 0, 0.046, 0.117, 35.0)
    for k in range(12):
        p.floor(stone, 0, 15.92 - 2.92 * k, 0.044, 7.493, 0.086)
    for x in (-5.36, 5.36):
        garden_light(p, x, 12.68)
    court = frame(m, -1876.5, 457.7, 0.149)
    for i in range(3):
        court.ring(slate if i != 1 else mist, 0, 0, 0.052, 3.26 - 0.33 * i, 0.138, 0.007, 36, False)
    for i in range(16):
        f = court.place(angle=i * pi / 8)
        f.floor(navy if i % 4 == 0 else slate, 0, 2.15, 0.055, 0.112, 0.72 if i % 4 == 0 else 0.38)
    for j in (-1, 1):
        for k in range(4):
            f = frame(m, -1894.15, 533, 0.391)
            f.floor(mist, 4.17 * j, -4.95 * k, 0.054, 0.27, 4.84)
            if k % 2 == 0:
                garden_light(f, 5.24 * j, -4.95 * k)
    for x, z, a in [
        (-1843.9, 450.83, 0.149),
        (-1836.81, 452.03, 0.149),
        (-1866.83, 467.54, pi + 0.39),
        (-1998.0, 524.0, 0.297),
        (-2044.0, 515.0, 0.149),
        (-2021.0, 514.0, 0.149),
        (-1924.0, 490.63, 0.081),
        (-1953.0, 489.64, 0.149),
        (-1803.0, 474.64, pi * 0.5 + 0.39),
    ]:
        f = frame(m, x, z, a)
        planting(f, 0, 0, 5.12, 1.39, True)
        garden_light(f, 3.27, 0)
    # Project name as read from across the old gate. On the north wall of
    # building 5, a sign for the food concourse is retained at street level.
    f = frame(m, -1926.0, 453.45, pi + 0.136)
    for x in span(6, 5.8):
        for h in (16.81, 19.79):
            f.box(cool, x, 3.0, h, 0.21, 6.0, 0.23, True, True)
    f.box(umbr, 0, 0, 16.29, 34.22, 0.47, 4.08, True, True)
    f.panel(navy, 0, -0.242, 16.51, 33.95, 3.68)
    f.text(white, "中国气象谷", 0, -0.317, 18.27, 2.36, 2.31, 5.49, bold)
    f.panel(sky, 0, -0.312, 16.53, 33.84, 0.06)


if __name__ == "__main__":
    m = Model("valley", center, 0, [i for i, *_ in SITES])
    for no in range(1, 7):
        build(m, no)
    outdoor(m)
    m.export()
