"""Bake the campus map from OpenStreetMap + locally surveyed details.
© OpenStreetMap contributors. Map database licensed ODbL 1.0.
"""

from source_map import *
from geometry import *
from shapely import prepare, contains_xy, intersects_xy, segmentize, get_coordinates
from shapely.ops import substring
from shapely.affinity import translate, scale
import re, time, sys
import site_layout, wenchang, wenda
import facade_skin
import survey_sites

assets = ROOT / "Play/assets"
core = unary_union([shape("93553391"), shape("589632384")])
extent = box(-3970, -1620, 180, 2200)
corebuf = core.buffer(150)
rng = random.Random(219)
m = MapPack()
D = dict(
    copyright="© OpenStreetMap contributors | ODbL 1.0 | https://www.openstreetmap.org/copyright",
    projection=[*C, 94285, 110891],
    campus=[],
    roads=[],
    buildings=[],
    obstacles=[],
    circles=[],
    water=[],
    fields=[],
    pois=[],
    tunnels=[],
    trees=[],
    lamps=[],
    signs=[],
)


def coords(g):
    return [[round(x, 2), round(z, 2)] for x, z in g.coords]


def outline(g):
    return coords(g.exterior)[:-1]


def po(name, x, z, kind="spot", yaw=0):
    D["pois"].append([name, round(x, 2), round(z, 2), kind, round(yaw, 4)])


def circle(x, z, r, h=8, b=0):
    D["circles"].append([round(x, 2), round(z, 2), round(r, 2), round(h, 2), round(b, 2)])


def block(pts, h=12, b=0):
    D["obstacles"].append([[[round(x, 2), round(z, 2)] for x, z in pts], round(h, 2), round(b, 2)])


def sign(name, x, y, z, w, h, yaw, kind="campus", sub=""):
    D["signs"].append([name, round(x, 3), round(y, 3), round(z, 3), w, h, round(yaw, 5), kind, sub])


def rectangle(x, z, w, d, yaw=0):
    return Polygon(
        [xz(x, z, yaw, a * w / 2, b * d / 2) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
    )


for g in rings(core):
    D["campus"].append(site_layout.map_edge(outline(g)))


def opening(x, z):
    return abs(z - 210) < 11 and abs(x + 1796) < 65


def prep_lands():
    replace = set()
    for f in sorted((ROOT / "Models/Landmarks").glob("*.json")):
        a = json.loads(f.read_text(encoding="utf8"))
        if "origin" not in a or not a.get("parts"):
            continue
        x, z = a["origin"]
        facade_skin.landmark(m, a, f.stem, x, z)
        replace.update(map(str, a.get("replace", [])))
        for o in a.get("columns", []):
            circle(*o, h=10)
        for ps in a.get("blockers", []):
            block(ps, h=5)
        for ps, top, bottom in a.get("overheads", []) + a.get("canopies", []):
            block(ps, h=top, b=bottom)
        if a.get("buildingBlockers") or a.get("overheads"):
            D.setdefault("noCollision", []).extend(map(str, a.get("replace", [])))
            for ps in a.get("buildingBlockers", []):
                block(ps, h=a.get("collisionHeight", 79 if f.stem == "technology" else 32))
        D.setdefault("steps", []).extend(a.get("steps", []))
    return replace


def roadwidth(i, t, inside):
    rt = t["highway"]
    if i in (
        "682188372",
        "971606037",
        "971606038",
        "404874360",
        "586028697",
        "586028701",
        "1498513299",
    ):
        return 11.8
    if i in ("971602872", "971602873", "590302086", "682188177", "682188170", "404874362", "971602085"):
        return 9.8
    if i in ("1424946422", "1057165358"):
        return 7.8
    if i in ("1498513298", "1498513300"):
        return 6.4
    if t.get("name") == "盘城新街":
        return 9.4
    if t.get("name") == "龙山北路":
        return 9.5
    if rt in ("primary", "motorway", "trunk"):
        return 12.4
    return dict(
        secondary=10.6,
        tertiary=8.4,
        residential=6.3,
        unclassified=7.2,
        service=7.5 if inside else 5.8,
        footway=2.7 if inside else 2.2,
        steps=3,
        path=2.5,
        cycleway=3.5,
        pedestrian=4.8,
    ).get(rt, 6)


tunholes = []
tunTop = []
tundrives = []


def bake_tunnels():
    wenda.bake(sys.modules[__name__])
    # Keep the small northern passage separate from the Wenda crossing.
    for i, L, w, h in [("1498513298", 13.2, 3.28, 4.25)]:
        a, b = points(i)
        x = (a[0] + b[0]) * 0.5
        z = (a[1] + b[1]) * 0.5
        yaw = atan2(b[1] - a[1], b[0] - a[0])
        half = math.dist(a, b) / 2
        if i == "1498513298":
            half = 10.85
            L = 13.2
        D["tunnels"].append([round(x, 3), round(z, 3), round(yaw, 6), round(half, 3), L, w, h])

        def p(u, v, y):
            return pair(xz(x, z, yaw, u, v), y)

        def profile(u):
            t = min(1, max(0, (abs(u) - half) / L))
            return 0.045 - h * (1 - t * t * (3 - 2 * t))

        hole = rectangle(x, z, (half + L) * 2, w * 2, yaw)
        tunholes.append(hole)
        tunTop.append(rectangle(x, z, half * 2, w * 2 + 0.5, yaw))
        road = m.at(x, z, "tarmac")
        con = m.at(x, z, "cement")
        trim = m.at(x, z)
        light = m.at(x, z, "glow")
        us = sorted(
            set([-half, half, 0] + [s * (half + j * L / 12) for j in range(13) for s in (-1, 1)])
        )
        for u, v in zip(us, us[1:]):
            t = profile(u)
            q = profile(v)
            shade = 0x9299A3 if max(abs(u), abs(v)) <= half + 0.01 else 0xDDDDDD
            road.quad(
                p(u, -w, t),
                p(u, w, t),
                p(v, w, q),
                p(v, -w, q),
                shade,
                (u / 7, 0, u / 7, w / 3.5, v / 7, w / 3.5, v / 7, 0),
            )
            for s in (-1, 1):
                r = w * s
                # Below the cross street, the wall stops under the deck. Do
                # not project a raised strip through the surface pavement.
                cap = -0.12 if max(abs(u), abs(v)) <= half + 0.01 else 0.25
                left = [p(u, r, t - 0.08), p(u, r, cap), p(v, r, cap), p(v, r, q - 0.08)]
                if s == -1:
                    left.reverse()
                con.quad(
                    *left, 0xB5B7B4, (u / 3, 0, u / 3, (0.35 - t) / 3, v / 3, (0.35 - q) / 3, v / 3, 0)
                )
                for offset, sz, dy, c in [(0, 0.32, 0, 0xC6C9C9), (0.4, 0.12, 0.015, 0xF8F4DB)]:
                    k = r - s * offset
                    j = k - s * sz
                    vs = [
                        p(u, k, t + 0.02 + dy),
                        p(u, j, t + 0.02 + dy),
                        p(v, j, q + 0.02 + dy),
                        p(v, k, q + 0.02 + dy),
                    ]
                    if s == 1:
                        vs.reverse()
                    trim.quad(*vs, c)
        trim.cube(x, -0.28, z, 2 * half, 0.62, 2 * w + 0.12, 0x969897, yaw, True)
        for s in (-1, 1):
            for a in (-1, 1):
                k = xz(x, z, yaw, s * (half + L / 2), a * (w + 0.12))
                trim.cube(k[0], 0.34, k[1], L, 0.68, 0.24, 0xB4B7B6, yaw, True)
                trim.rod(
                    p(s * half, a * (w + 0.1), 0.96),
                    p(s * (half + L), a * (w + 0.1), 0.96),
                    0.047,
                    0x637589,
                    sides=6,
                )
                for n in range(11):
                    k1 = p(s * (half + n * L / 10), a * (w + 0.1), 0.62)
                    trim.rod(k1, plus(k1, (0, 0.34, 0)), 0.055, 0x718397, sides=5)
            k = xz(x, z, yaw, s * half, 0)
            trim.cube(k[0], -0.33, k[1], 0.75, 0.8, 2 * w + 0.75, 0xACAEAC, yaw, True)
            for i2 in range(-4, 5):
                k = xz(x, z, yaw, i2 * 4.5, w * 0.68 * s)
                light.cube(k[0], -0.65, k[1], 2.4, 0.1, 0.34, 0xFFEBC5, yaw, True)
    wenchang.bake(sys.modules[__name__])


roads = []


def collect_roads():
    rt = []
    walk = []
    drive = []
    gates = []
    for i, (tags, ns) in W.items():
        if tags.get("highway") in (None, "construction", "proposed", "elevator") or len(points(i)) < 2:
            continue
        if i in wenchang.REPLACED:
            continue
        seq = points(i)
        if i == "682188153":
            # The approach ends just outside the east track's kerb.
            seq = seq[:-1] + [(seq[-1][0], seq[-1][1]+.66)]
        if i == "586028697":
            seq = seq[:-1] + [wenchang.uv(-63.0, -1.0)]
        a = LineString(seq)
        if not extent.intersects(a):
            continue
        if (
            tags.get("layer") == "1"
            and tags.get("highway") in ("footway", "steps")
            and (a.distance(Point(-1116, 438)) < 65 or a.distance(Point(-775, -915)) < 65)
        ):
            continue
        for line in lines(a.intersection(extent)):
            inside = line.intersects(core)
            w = roadwidth(i, tags, inside)
            rt.append((i, line, w, tags.get("name", ""), tags.get("highway", ""), inside))
    for i, p, w, n, typ in wenchang.drives():
        rt.append((i, LineString(p), w, n, typ, True))
    # Main gate island and south gate interchange, plus a photographic forecourt.
    for i, p, w in [
        ("eastin", [(-1155, 126.9), (-1130, 112.6), (-1116.4, 111.4), (-1084, 107)], 9.1),
        ("eastout", [(-1158.5, 126.91), (-1137, 137.7), (-1122.71, 139.88), (-1098, 152)], 9.1),
        ("square", [(-1534, 232), (-1529.2, 270.1)], 13.6),
        ("library", [(-2382.5, 414), (-2373.4, 483.4)], 15.3),
        ("gatewalk", [(-1170.2, 462.8), (-1180, 465.7), (-1225, 459), (-1346, 442.5)], 3.3),
    ]:
        rt.append(
            (
                i,
                LineString(p),
                w,
                "",
                "footway" if i in ["square", "library", "gatewalk"] else "service",
                True,
            )
        )
    # The service drive along the old gate stays open east-west. The public
    # forecourt has a separate walk through the gate towards Longshan North.
    for i, w, p in [
        (
            "valley-promenade",
            7.2,
            [
                (-1884.68, 405.14),
                (-1879.04, 440.77),
                (-1876.5, 457.7),
                (-1854.8, 458.4),
                (-1820.8, 460.4),
                (-1803.5, 491.8),
                (-1797.69, 520.91),
            ],
        ),
        (
            "valley-passage",
            5.8,
            [
                (-1876.5, 457.7),
                (-1874.7, 467.9),
                (-1901.6, 490.6),
                (-1922.1, 495.6),
                (-1954.7, 495.4),
                (-1983.5, 511.2),
                (-2000.1, 517.1),
                (-2036.5, 521.6),
                (-2064.3, 527.7),
            ],
        ),
        (
            "valley-court",
            5.8,
            [(-1901.6, 490.6), (-1905.71, 499), (-1892.7, 532.1), (-1885.61, 557.13)],
        ),
        ("north-walk", 4.74, [(-1879.58, 79.12), (-1875.2, 77.44), (-1870.65, 77.34)]),
        ("sports-plaza", 10.0, [(-1314.1, 111.7), (-1317.02, 92.17), (-1319.83, 73.44)]),
    ]:
        rt.append((i, LineString(p), w, "", "footway", i == "sports-plaza"))
    for i, line, w, n, typ, inside in rt:
        line, w = site_layout.lane(i, line, w)
        pg = line.buffer(w / 2, quad_segs=4)
        paved = typ not in ["path", "steps", "footway", "cycleway", "pedestrian"]
        # Below-grade paths already have their own paving and road markings.
        # Do not imprint them on the street above at a false intersection.
        if i not in (wenchang.STAIR, wenchang.XING):
            (drive if paved else walk).append(pg)
        D["roads"].append([round(w, 1), n, typ, coords(line), i])
        roads.append((i, line, w, paved, inside, typ))
    return unary_union(drive), unary_union(walk)


def bake_roads(drive, walk, fields):
    # Remove open trenches while keeping the elevated cross street intact.
    holes = unary_union(tunholes)
    top = unary_union(tunTop)
    slot = holes.difference(top)
    apron = unary_union(
        [
            rectangle(-1532.12, 251.8, 64, 38, -0.139),
            rectangle(-2378.2, 446.9, 43.5, 69, -0.122),
            rectangle(-2387.4, 381.2, 118, 89, -0.122),
            rectangle(-2388, 321.7, 27, 54, -0.122),
            rectangle(-1119.4, 125.65, 26, 56, 0.226),
            rectangle(-1169, 458, 21, 27, 0.16),
            rectangle(-1364.5, 405.8, 44, 13.8, -0.129),
            rectangle(-1885.53, 394, 20.38, 18.7, -0.1304),
            rectangle(-1318.77, 81.24, 64, 58, -0.149),
            rectangle(-1882.4, 424, 23.9, 36.4, -0.149),
            rectangle(-1869.4, 454, 43.2, 22.1, -0.149),
            rectangle(-1816.2, 463.9, 34, 13.0, -0.149),
            rectangle(-1898.8, 511.7, 18.0, 46.1, -0.391),
            rectangle(-2035, 522.0, 30.0, 32.0, -0.149),
        ]
    )
    pavement = (
        unary_union([drive.buffer(2.18, quad_segs=3), walk, apron])
        .difference(drive.buffer(-0.16))
        .difference(slot)
    )
    pavement = pavement.simplify(0.045)
    drive = drive.difference(slot).simplify(0.028)
    m.batch("paving").floor(pavement.difference(wenda.EXCAVATION), 0.023, 0xE7E4DD, 4.9)
    m.batch("asphalt").floor(drive.difference(wenda.EXCAVATION), 0.046, 0xF0F0F0, 7.8)
    # Tiled central library court + concentric compass bands below the radar.
    for x, z, w, d, angle in [(-2378, 446.9, 39, 65, -0.122), (-1532.12, 251.6, 58, 34, -0.139)]:
        b = m.at(x, z, "slabs")
        b.floor(rectangle(x, z, w, d, angle).difference(drive), 0.048, 0xDCDEDB, 6.5)
        b = m.at(x, z)
        if x < -2100:
            continue
        for k in (0, 1, 2):
            r = rectangle(x, z, w - 4 * k, d - 5 * k, angle)
            b.floor(r.difference(r.buffer(-(0.22 if k else 0.52))).difference(drive), 0.056, 0x88877E)
    for x, z, r in [(-1531.7, 252.8, 9.5)]:
        b = m.at(x, z)
        for k, c in [(0, 0xAD7852), (1, 0x676B71), (5, 0xA8875E)]:
            p = Point(x, z).buffer(r - k, quad_segs=24)
            b.floor(p.difference(p.buffer(-0.24)), 0.063, c)
        for k in range(16):
            a = k * pi / 8
            s = 1 if k % 2 == 0 else 0.55
            b.tri(
                (x, 0.068, z),
                pair(xz(x, z, a, 1, -0.65), 0.068),
                pair(xz(x, z, a, (r - 1) * s, 0), 0.068),
                0x605E56,
            )
            b.tri(
                (x, 0.068, z),
                pair(xz(x, z, a, (r - 1) * s, 0), 0.068),
                pair(xz(x, z, a, 1, 0.65), 0.068),
                0xB79865,
            )
    # Keep stop lines out of junctions. The shape of the merged road determines shoulder marks.
    shoulder = drive.buffer(-0.46, quad_segs=3).simplify(0.07)
    white = m.batch("paint")
    for pg in rings(shoulder):
        for ring in [pg.exterior, *pg.interiors]:
            wenda.strike(white, list(ring.coords), 0.066, 0.11, 0xE9E7D8)
    count = 0
    for i, line, w, paved, inside, typ in roads:
        if not paved or w < 7.25:
            continue
        if i in [
            "eastin",
            "eastout",
            "590302086",
            "1498513299",
            "1498513298",
            "1498513300",
            wenchang.XING,
        ]:
            continue
        if i not in ("971606029", "971606030"):
            line = line.difference(holes)
        if line.is_empty:
            continue
        for piece in lines(line):
            if piece.length < 4:
                continue
            b = m.at(*centre(piece), "paint")
            if typ in ("primary", "trunk", "motorway", "secondary", "tertiary"):
                for v in np.arange(0, piece.length - 1, 8.5):
                    for off in [-1.83, 1.83] if w > 10 else [0.0]:
                        l = substring(piece, v, min(v + 3.7, piece.length))
                        c = list(l.coords)
                        a = c[0]
                        e = c[-1]
                        ang = atan2(e[1] - a[1], e[0] - a[0])
                        wenda.strike(b, [xz(x, z, ang, 0, off) for x, z in c], 0.07, 0.13, 0xEAEAE2)
            elif w > 8.5:
                wenda.strike(b, list(piece.coords), 0.07, 0.125, 0xE8B35D)
            elif inside:
                for v in np.arange(3, piece.length - 2, 8):
                    wenda.strike(
                        b,
                        list(substring(piece, v, min(v + 3.4, piece.length)).coords),
                        0.07,
                        0.12,
                        0xEFCA72,
                    )
            if inside and piece.length > 71 and w > 7.2:
                for v in [9.7, piece.length - 10]:
                    a = piece.interpolate(v - 1).coords[0]
                    e = piece.interpolate(v + 1).coords[0]
                    if Point(a).distance(holes) < 10:
                        continue
                    ang = atan2(e[1] - a[1], e[0] - a[0])
                    for o in np.arange(-w / 2 + 0.85, w / 2 - 0.48, 0.84):
                        wenda.strike(
                            b, [xz(*a, ang, -0.5, o), xz(*e, ang, 0.5, o)], 0.078, 0.405, 0xF3F1E5
                        )
                    count += 1
    return unary_union([drive, pavement, apron, holes]).simplify(0.1), drive


def waters():
    ps = []
    for i, (t, n) in W.items():
        if t.get("natural") == "water" or "water" in t:
            g = shape(i).intersection(extent)
            for p in rings(g):
                ps.append(p)
                D["water"].append(outline(p))
                m.batch("water").floor(p, -0.41, 0x548E96, 12)
                m.batch("cement").walls(p, -2.6, 0.02, 0xBCB5A7)
                m.batch("meadow").floor(p, -2.54, 0x637255, 10)
                b = m.batch("cement")
                b.floor(p.buffer(0.55).difference(p), 0.017, 0xD8D6C8, 3.5)
    water = unary_union(ps)
    trench = unary_union(tunholes)
    terrain = (
        box(-6200, -3800, 2600, 4800).difference(water).difference(trench).difference(wenda.EXCAVATION)
    )
    m.batch("grass").floor(terrain, 0, 0xBFFFA1, 12.5)
    return water


def facades(replace, drive):
    import east_hall, oufang_facade, beichen, changwang, qinyuan_lane, jianshan, north_campus, east_renewal, campus_rows

    east_homes = {
        "862952674",
        "862952675",
        "862952676",
        "862952677",
        "862952686",
        "862959377",
        "1114843839",
    }
    handcrafted = {
        "862952691": east_hall.HEIGHT,
        "1114839562": oufang_facade.HEIGHT,
        beichen.SITE: beichen.HEIGHT,
        changwang.SITE: changwang.HEIGHT,
        **qinyuan_lane.SITE,
        **jianshan.REPLACES,
        **north_campus.REPLACES,
        **east_renewal.REPLACES,
        **campus_rows.REPLACES,
    }
    slots = {}
    streets = site_layout.Streets(drive)
    blocks = []
    # Physical trim stays separate from placement masks. Changing a handle
    # must not reroll the whole forest or change the route map silhouette.
    trim = D["facadeSolids"] = []

    def detail(poly):
        # A 16 cm mullion needs the same normal as the full wall. Two
        # decimal places introduce a spurious sideways impulse at speed.
        return [[round(x, 5), round(z, 5)] for x, z in list(poly.exterior.coords)[:-1]]

    for i, (t, ns) in W.items():
        if (
            not t.get("building")
            or i in ("320468339", "1056872859", "1114843846")
            or t.get("building") == "roof"
        ):
            continue
        for g in rings(shape(i)):
            if not extent.intersects(g) or g.area < 4:
                continue
            if i not in replace:
                g = streets.building(i, g)
            # Keep the original planting mask so the shortened Qinyuan
            # gables do not reseed all subsequent trees and lampposts.
            planting = g
            if i not in replace:
                g = site_layout.qinyuan_footprint(i, g)
            x, z = centre(g)
            name = t.get("name", "")
            if abs(x + 1116) < 39 and abs(z - 432) < 61:
                continue
            inside = corebuf.contains(g.centroid)
            dorm = any(w in name for w in ["园", "栋", "幢"]) or t["building"] == "dormitory"
            n = (
                int(float(t.get("building:levels", 0) or 0))
                if re.match(r"^[.0-9]+$", t.get("building:levels", ""))
                else 0
            )
            if not n:
                n = (
                    (6 if dorm else 3 if "食堂" in name else 5 if g.area > 600 else 2)
                    if inside
                    else (
                        rng.choice([6, 7, 9, 12, 15, 17])
                        if 390 < g.area < 2800
                        else 3
                        if g.area > 100
                        else 1
                    )
                )
            if "体育馆" in name:
                n = 5
            if i == "1316175152":
                n = 2
            height = n * (3.26 if dorm else 3.92 if inside else 3.15)
            if i in replace:
                height = {
                    "气象楼": 52,
                    "滨江楼": 29,
                    "信息科技大楼": 76,
                    "图书馆": 33,
                    "逸夫楼": 30,
                    "行政楼": 28,
                }.get(name, height)
            height = {
                "1424945038": 21.40,
                "1424945036": 34.95,
                "1424945037": 34.95,
                "1424945039": 34.95,
                "1424945040": 22.35,
                "1316305740": 22.35,
                "478388467": 23.35,
            }.get(i, height)
            height = handcrafted.get(i, height)
            if i in survey_sites.FACADES:
                site = survey_sites.SITES[i]
                n, height = site["storeys"], site["h"]
            D["buildings"].append([name, round(height, 2), outline(g), i, int(inside)])
            blocks.append(planting)
            if name and inside and not dorm:
                po(name, x, z, "building")
            if i in replace:
                continue
            col = rng.choice(
                [0xF2EFE4, 0xDFE4E3, 0xF8F3ED, 0xF5EAD8, 0xD8D4C9, 0xD8DCE2]
                if inside
                else [0xCED2D3, 0xC7C7C2, 0xD9D1C4, 0xBDB3A3, 0xE7DDD2]
            )
            roof = rng.choice([0x898F91, 0x929393, 0x857E73, 0x977A71])
            if i in survey_sites.VENUES:
                survey_sites.register(i, trim, D, sign)
                # Advance by the former roof draws, preserving subsequent planting.
                for _ in range(min(7, max(2, int(g.area / 400)))):
                    rng.uniform(-2.8, 2.8)
                continue
            if i in handcrafted:
                # Keep the ordering of saved collisions, street signs and all
                # following trees. The unnamed wing has no plaque above its door.
                size = 9 if name else 8
                slots[i] = list(range(len(trim), len(trim) + size))
                trim.extend([None] * size)
                if i in campus_rows.REPLACES and name:
                    campus_rows.plaque(i, g, name, sign)
                if i in qinyuan_lane.SITE and name:
                    qinyuan_lane.register(i, g, name, sign)
                if i == "862952691":
                    east_hall.register(sign)
                if g.area > 210:
                    for _ in range(min(7, max(2, int(g.area / 400)))):
                        rng.uniform(-2.8, 2.8)
                    if dorm and n <= 8:
                        rng.choice([0x7C4A44, 0x85574C, 0x754C46, 0x57565C])
                continue
            if inside:
                facade_skin.elevation(m, g, x, z, i, name, t["building"], height, n)
            else:
                # Keep the suburban repeating UV layout on city.jpg only.
                m.at(x, z, "city").walls(
                    g,
                    -0.12,
                    height,
                    col,
                    step=3.4 * 4,
                    rows=n / 3,
                    shade=(tint(col, 0.69), col, col, tint(col, 0.69)),
                    randomize=True,
                )
            mb = m.at(x, z)
            mb.floor(g, height, roof)
            mb.walls(g, height, height + 0.61, tint(col, 0.95))
            if not inside:
                continue
            plinth = g.buffer(0.11, join_style="mitre")
            facade_skin.plinth(m, plinth, x, z)
            mb.floor(plinth.difference(g), 1.03, 0xABAEA8)
            trim.append([detail(plinth), 1.03, -0.1])
            mb.walls(g.buffer(0.18, join_style="mitre"), height - 0.32, height + 0.14, 0xE4E8E9)
            mb.floor(
                g.buffer(0.18, join_style="mitre").difference(g.buffer(-0.23)), height + 0.62, 0xD6D3CB
            )
            if g.area > 210:
                q = g.minimum_rotated_rectangle
                v = list(q.exterior.coords)
                a, b = max(zip(v, v[1:]), key=lambda t: math.dist(*t))
                yaw = atan2(b[1] - a[1], b[0] - a[0])
                pin = g.representative_point()
                for k in range(min(7, max(2, int(g.area / 400)))):
                    u, l = xz(
                        pin.x,
                        pin.y,
                        yaw,
                        ((k + 1) // 2) * 5 * (1 if k % 2 == 0 else -1),
                        rng.uniform(-2.8, 2.8),
                    )
                    # Consume the original roof seed even on surveyed roofs so
                    # subsequent trees, signs and buildings do not change.
                    if i in survey_sites.SITES or not g.contains(Point(u, l)):
                        continue
                    mb.cube(u, height + 0.68, l, 3.85, 1.37, 3, 0xBBBFBB, yaw)
                    mb.cube(u, height + 1.42, l, 3.96, 0.13, 3.22, 0x83888B, yaw)
                    mb.cube(u, height + 1.58, l, 2.65, 0.2, 1.89, 0x434D57, yaw)
                if dorm and n <= 8:
                    rc = rng.choice([0x7C4A44, 0x85574C, 0x754C46, 0x57565C])
                if dorm and n <= 8 and i not in survey_sites.SITES:
                    r = [pair(k, height + 0.64) for k in v[:4]]
                    if math.dist(v[0], v[1]) < math.dist(v[1], v[2]):
                        r = r[1:] + r[:1]
                    p1, p2, p3, p4 = r
                    top1 = plus(mul(plus(p1, p4), 0.5), (0, 1.92, 0))
                    top2 = plus(mul(plus(p2, p3), 0.5), (0, 1.92, 0))
                    if t.get("building") == "dormitory":
                        if i not in east_homes:
                            facade_skin.roof(m, g, x, z, i, height, r, rc)
                    else:
                        for f in [[p1, p2, top2, top1], [p3, p4, top1, top2]]:
                            if cross(sub(f[1], f[0]), sub(f[2], f[0]))[1] < 0:
                                f.reverse()
                            mb.quad(*f, rc)
                        mb.tri(p1, p4, top1, col)
                        mb.tri(p3, p2, top2, col)
            g = orient(g, sign=1)
            c = list(g.exterior.coords)
            a, b = max(
                zip(c, c[1:]), key=lambda seg: math.dist(*seg) * (1.1 if seg[1][0] < seg[0][0] else 1)
            )
            length = math.dist(a, b)
            if length < 7:
                continue
            yaw = atan2(b[1] - a[1], b[0] - a[0])
            mx = (a[0] + b[0]) * 0.5
            mz = (a[1] + b[1]) * 0.5

            def pos(u, v):
                return xz(mx, mz, yaw, u, -v)

            def box1(u, v, y, w, h, d, c):
                p = pos(u, v)
                if i != "1316175152" and i not in east_homes:
                    mb.cube(p[0], y, p[1], w, h, d, c, yaw, True)
                # Doors and jambs reach ground. Raised fittings get their
                # true underside so walkers can still pass below the awning.
                low = y - 0.5 * h
                trim.append(
                    [
                        detail(rectangle(p[0], p[1], w, d, yaw)),
                        round(y + 0.5 * h, 3),
                        -0.1 if low < 0.04 else round(low, 3),
                    ]
                )

            ww = min(8, length * 0.62)
            box1(0, 0.22, 1.86, ww, 3.75, 0.4, 0x37505C)
            box1(0, 1.04, 3.96, ww + 0.82, 0.33, 2.4, 0xDCD9CC)
            for j in [-1, 0, 1]:
                box1(j * ww * 0.45, 0.48, 1.84, 0.16 if j == 0 else 0.49, 3.8, 0.33, 0xB3B2AB)
            for j in [-1, 1]:
                box1(j * 0.23, 0.52, 1.54, 0.079, 1.1, 0.08, 0xE3BC76)
            if name:
                box1(0, 0.5, 4.72, ww + 0.5, 1.25, 0.3, 0x203F53)
                u, v = pos(0, 0.67)
                sign(name, u, 4.71, v, ww, 1.03, yaw + pi, "campus")
    print("Adjusted", len(streets.revised), "footprints for measured street clearance.")
    return unary_union(blocks), slots
