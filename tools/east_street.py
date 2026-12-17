"""Dongyuan pedestrian street, Shuoyuan 5 and the two pairs in Huiyuan.

The campus plan and local aerial survey establish the two east-facing common
entrances and the different window profiles. Street photographs supply details
and colours only. They are never read at build time. Keep all five mapped
south entrances, collision keys and approaches. The top 512 rows of the
streetscape atlas are reserved for the shops.
"""

from itertools import pairwise
from math import atan2, ceil, cos, dist, hypot, pi, sin
from random import Random

from shapely.geometry import LineString, Point, Polygon
from shapely.geometry.polygon import orient
from geometry import tint
from street_detail import Face
import facade_design as style

MARKET = "1316175152"
RESIDENCE = "862952686"
HUIYUAN = {"862952677": 9, "862952676": 10, "862952675": 11, "862952674": 11}
PAIRS = {"862952676": "862952677", "862952674": "862952675"}
STEEL, DARK, IVORY = 0xA5ABAD, 0x2A363E, 0xE7E5DA
GREEN, WINE, TANGERINE = 0x1F4842, 0x9F3140, 0xC66C42

# Rectangles include a four-texel gutter at each edge. Separate commercial
# graphics from the glass, metal, rails and stock produced in the mesh pass.
CELLS = {
    "hotpot": (0, 0, 640, 120),
    "market": (640, 0, 488, 120),
    "pastry": (1128, 0, 456, 120),
    "motto": (1584, 0, 464, 120),
    "pot": (0, 120, 384, 112),
    "snacks": (384, 120, 348, 112),
    "tea": (732, 120, 304, 112),
    "rice": (1036, 120, 276, 112),
    "fruit": (1312, 120, 240, 112),
    "noodles": (1552, 120, 264, 112),
    "buns": (1816, 120, 232, 112),
    "orange": (0, 232, 376, 280),
    "yam": (376, 232, 204, 280),
    "caution": (580, 232, 168, 280),
    "menu": (748, 232, 512, 142),
    "candy": (748, 374, 354, 138),
    "open": (1102, 374, 158, 138),
    "pastries": (1260, 232, 440, 280),
    "steel": (1700, 232, 168, 112),
    "hui": (1700, 344, 168, 72),
    "862952677": (1700, 416, 84, 48),
    "862952676": (1784, 416, 84, 48),
    "862952675": (1700, 464, 84, 48),
    "862952674": (1784, 464, 84, 48),
    "stock": (1868, 232, 180, 280),
}


def paint(image, x, y, width, height):
    """Draw original shop plates at 2x sampling. Leave the other rows alone."""
    from PIL import Image, ImageDraw, ImageFont

    if (x, y, width, height) != (0, 0, 2048, 512):
        raise ValueError("Check East Street atlas coordinates")
    paper = "#fff4d7"
    face = "msyhbd.ttc"
    brush = "simkai.ttf"
    latin = "arialbd.ttf"
    rng = Random(94851)
    for key, (left, top, w, h) in CELLS.items():
        cell = Image.new("RGB", (w * 2, h * 2))
        pen = ImageDraw.Draw(cell)

        def box(a, b, r, t, fill, radius=0):
            pen.rounded_rectangle((2 * a, 2 * b, 2 * r, 2 * t), radius * 2, fill=fill)

        def dot(a, b, rx, ry, fill):
            pen.ellipse((2 * (a - rx), 2 * (b - ry), 2 * (a + rx), 2 * (b + ry)), fill=fill)

        def line(points, fill, size=2):
            pen.line([(a * 2, b * 2) for a, b in points], fill, size * 2, joint="curve")

        def title(s, a, b, size, fill=paper, font=face, weight=0):
            f = ImageFont.truetype("C:/Windows/Fonts/" + font, round(size * 2))
            l, low, r, high = pen.textbbox((0, 0), s, f)
            pen.text(
                (2 * a - (l + r) / 2, 2 * b - (low + high) / 2), s, fill, f, stroke_width=2 * weight
            )

        def bun(a, b, radius, colour):
            dot(a + 0.04 * radius, b + 0.22 * radius, radius, radius * 0.7, "#7b4027")
            dot(a, b, radius, radius * 0.71, colour)
            dot(a - radius * 0.1, b, radius * 0.84, radius * 0.59, "#f8c073")
            for j in range(14):
                angle = j * 2.4
                r = (0.12 + 0.67 * rng.random()) * radius
                dot(
                    a + cos(angle) * r,
                    b + sin(angle) * r * 0.6,
                    0.067 * radius,
                    0.036 * radius,
                    "#592e1c" if j % 3 else "#fff0aa",
                )

        if key == "hotpot":
            cell.paste("#a62236", (0, 0, w * 2, h * 2))
            title("杜 姐 重 庆 麻 辣", 270, 60, 56, "#fff2db", brush, 2)
            dot(557, 60, 45, 45, "#fbeacf")
            title("烫", 557, 59, 65, "#9d2437", brush, 1)
        elif key == "market":
            box(0, 0, w, h, "#302833")
            line([(33, 66), (33, 23), (79, 23), (79, 62)], "#f8ecda", 8)
            line([(52, 45), (52, 75), (65, 91), (91, 91), (103, 76), (103, 48)], "#74aa46", 10)
            title("购好超市", 293, 47, 74, "#fffbed")
            title("S U P E R M A R K E T", 298, 98, 16, "#e5dfd7", latin)
        elif key == "pastry":
            box(0, 0, w, h, "#1c403b")
            title("泸溪河桃酥", w / 2, 58, 75, "#fffce2", brush, 2)
        elif key == "motto":
            box(0, 0, w, h, "#302833")
            title("美好生活   尽在购好", 209, 63, 39, "#d1cfbe")
            for a, b, r in [(437, 29, 25), (416, 63, 12), (442, 92, 19)]:
                dot(a, b, r * 0.75, r, "#a8a4a0")
        elif key == "pot":
            box(0, 0, w, h, "#7d3037")
            title("煲仔饭", 123, 53, 61)
            line([(235, 20), (235, 87)], "#ebb8a2")
            title("现点现煲", 307, 43, 27)
            title("CLAYPOT RICE", 309, 76, 15, paper, latin)
        elif key == "snacks":
            box(0, 0, w, h, "#f0c54b")
            title("便利店", 136, 45, 46, "#352e28")
            title("CONVENIENCE STORE", 138, 85, 16, "#423328", latin)
            # Simple tea cup pictogram, independent of any merchant logo.
            line([(274, 27), (284, 86), (310, 86), (319, 27), (274, 27)], "#3a302b", 5)
            line([(296, 58), (306, 15), (324, 13)], "#3a302b", 5)
            for i in range(4):
                dot(288 + 6 * i, 77 - 4 * (i % 2), 2, 2, "#472b1a")
        elif key in ("tea", "rice", "fruit", "noodles", "buns"):
            s, base, col = {
                "tea": ("手作茶饮", "#9b4137", paper),
                "rice": ("石锅拌饭", "#b95335", paper),
                "fruit": ("鲜 果", "#3e5b38", "#fada78"),
                "noodles": ("米 线", "#233f4c", paper),
                "buns": ("面 点", "#ebd4a6", "#753223"),
            }[key]
            box(0, 0, w, h, base)
            title(s, w / 2, 54, 52 if len(s) == 4 else 61, col)
        elif key == "orange":
            box(0, 0, w, h, "#c24b1c")
            dot(314, 210, 147, 147, "#ec8421")
            dot(293, 195, 121, 121, "#fff4bf")
            dot(293, 195, 110, 110, "#faa02b")
            for i in range(10):
                a = pi * i / 5
                line([(293, 195), (293 + 112 * cos(a), 195 + 112 * sin(a))], "#fff3d0", 5)
            dot(293, 195, 17, 16, "#ffebac")
            dot(315, 54, 46, 16, "#537c38")
            title("果子熟了", 130, 74, 47)
            title("无糖茶", 106, 139, 47)
            title("TEA   /   0 SUGAR", 103, 201, 16, "#fbd590", latin)
        elif key == "yam":
            box(0, 0, w, h, "#b5352a")
            title("烤红薯", w / 2, 47, 47)
            dot(100, 153, 67, 44, "#703527")
            dot(95, 135, 57, 39, "#a64721")
            dot(95, 134, 53, 34, "#ffa825")
            for j in range(3):
                a = 68 + j * 26
                line([(a, 106), (a - 6, 91), (a, 78)], "#fff7ce", 3)
            title("香  甜  软  糯", w / 2, 234, 22)
        elif key == "caution":
            box(0, 0, w, h, "#f4ca38")
            title("小心地滑", 84, 52, 28, "#452d1f")
            line([(84, 78), (24, 186), (144, 186), (84, 78)], "#462b20", 6)
            dot(95, 116, 8, 8, "#462b20")
            line([(91, 130), (74, 150), (96, 155), (107, 170)], "#462b20", 6)
            line([(75, 150), (60, 141), (51, 152)], "#462b20", 5)
            line([(67, 122), (83, 138), (108, 130)], "#462b20", 4)
            title("WET FLOOR", 84, 223, 19, "#452d1f", latin)
        elif key == "candy":
            box(0, 0, w, h, "#f7ebce")
            title("冰糖葫芦", w / 2, 67, 65, "#b83022", brush, 1)
        elif key == "open":
            box(0, 0, w, h, "#883024")
            title("营业中", w / 2, 53, 36)
            title("OPEN", w / 2, 99, 18, paper, latin)
        elif key == "menu":
            box(0, 0, w, h, "#ece0bf")
            for k, label in enumerate(("桃酥", "蛋黄酥", "绿豆糕", "泡芙", "麻薯")):
                bun(58 + k * 99, 49, 31 + 4 * (k % 2), ("#bd7233", "#c37d3b", "#bdaa51")[k % 3])
                title(label, 58 + k * 99, 110, 20, "#522f21")
        elif key == "pastries":
            box(0, 0, w, h, "#40342b")
            for row in range(3):
                for k in range(7):
                    bun(
                        37 + k * 61,
                        50 + row * 89 + rng.uniform(-4, 4),
                        rng.uniform(21, 29),
                        ("#c57938", "#cb6229", "#f9c17a")[(k + row) % 3],
                    )
                box(0, 78 + row * 89, w, 85 + row * 89, "#e9d1a1")
        elif key == "hui":
            box(0, 0, w, h, "#595752")
            title("晖  园", 85, 38, 44, "#43372a", brush, 1)
            title("晖  园", 83, 35, 44, "#e2c589", brush, 1)
        elif key in HUIYUAN:
            box(0, 0, w, h, "#39567a")
            title(style.LINKS[key]["name"][2:], w / 2, h / 2, 26, "#f9f4dc")
        elif key == "stock":
            box(0, 0, w, h, "#272f31")
            for row in range(3):
                base = 92 + row * 88
                box(0, base - 5, w, base + 5, "#a9a495")
                for k in range(7):
                    a = 9 + k * 24
                    c = ("#d29641", "#649a83", "#a7513d", "#e7d7b2", "#5396af")[(row + k // 3) % 5]
                    if row == 1:
                        box(a + 4, base - 55, a + 15, base - 46, "#c45732", 2)
                        box(a, base - 47, a + 19, base - 6, c, 5)
                        box(a, base - 37, a + 19, base - 11, "#eedbba", 2)
                        dot(a + 10, base - 22, 7, 7, "#c56524")
                    else:
                        high = base - 56 + row * 5
                        box(a, high, a + 19, base - 6, c, 1)
                        box(a + 2, high + 4, a + 16, high + 7, "#ffefd3")
                        line([(a + 4, high + 20), (a + 13, high + 15)], "#fbf1ca", 3)
                        box(a + 6, high + 29, a + 15, high + 32, "#b15737")
                    if k % 3 == 1:
                        box(a - 3, base - 1, a + 22, base + 7, "#e8c056")
        else:
            # Seven pressed ribs with a dark fold, a highlight and light
            # rain marks. Geometry supplies the corner castings and wide seams.
            for i in range(w):
                a = (i % 24) / 24
                value = (
                    217
                    if a < 0.16
                    else 248
                    if a < 0.25
                    else 228
                    if a < 0.68
                    else 175
                    if a < 0.80
                    else 192
                ) + rng.randint(-4, 4)
                box(i, 0, i + 1, h, (value, value, value))
        image.paste(cell.resize((w, h), Image.Resampling.LANCZOS), (x + left, y + top))


def _texture(f, x, d, y, w, h, key, col=0xFFFFFF):
    u, v, width, height = CELLS[key]
    uv = style.uv((u + 4, v + 4, width - 8, height - 8))
    left, right = x - w / 2, x + w / 2
    f.mesh("streetscape").quad(
        f.p(left, d, y), f.p(right, d, y), f.p(right, d, y + h), f.p(left, d, y + h), col, uv
    )


def _surface(f, x, d, y, w, h, slot, col, mat="office"):
    a, b = x - w / 2, x + w / 2
    f.mesh(mat).quad(
        f.p(a, d, y), f.p(b, d, y), f.p(b, d, y + h), f.p(a, d, y + h), col, style.uv(style.tile(slot))
    )


def _faces(pack, poly):
    pts = list(orient(poly, sign=1).exterior.coords)
    centre = poly.centroid
    for a, b in pairwise(pts):
        ang = pi - atan2(b[1] - a[1], b[0] - a[0])
        yield Face(pack, (a[0] + b[0]) / 2, (a[1] + b[1]) / 2, ang, (centre.x, centre.y)), dist(a, b)


def _pressed(f, x, d, y, w, h, colour):
    """Pressed panels between raised, load-bearing perimeter posts."""
    n = max(1, round(w / 1.62))
    for j in range(n):
        _texture(f, x + ((j + 0.5) / n - 0.5) * w, d, y, w / n, h, "steel", colour)
        if j:
            f.box(x + (j / n - 0.5) * w, d + 0.018, y, 0.068, 0.081, h, tint(colour, 0.74))


def _plate(f, key, x, d, y, w):
    h = w * 58 / 250
    l, r = x - w / 2, x + w / 2
    f.mesh("college").quad(
        f.p(l, d, y),
        f.p(r, d, y),
        f.p(r, d, y + h),
        f.p(l, d, y + h),
        0xFFFFFF,
        style.uv(style.plate(key)),
    )


def _entry(f, key=None):
    """Rebuild the entrance on the original door, handle and canopy solids."""
    house = key is not None
    cap, trim = (0x646968, 0xB3AFA5) if house else (0x334248, 0x737C7E)
    y = 0.45 if key == RESIDENCE else 0.065
    f.box(0, 0.22, 0.02, 8, 0.4, 3.715, DARK)
    for s in (-1, 1):
        g = f.at(s * 1.789, 0.431)
        _surface(g, 0, 0, y, 3.28, 3.65 - y, style.DOOR, 0xF8F9F8, "college")
        # Fixed side lights, rubber seals, etched visibility stripe and brass pulls.
        g.panel(0, 0.012, 1.38, 3.28, 0.128, 0x65A3AC if house else 0xB7BAA2)
        g.panel(0, 0.015, 1.342, 3.28, 0.024, IVORY)
        f.box(3.6 * s, 0.48, 0.018, 0.49, 0.33, 3.719, cap)
        f.panel(3.6 * s, 0.654, 0.052, 0.41, 3.64, tint(cap, 0.81), upper=trim)
        for k in range(1, 11):
            f.panel(s * 3.6, 0.658, k * 0.348, 0.429, 0.016, tint(cap, 0.56))
        f.box(s * 0.23, 0.52, 0.99, 0.079, 0.08, 1.10, 0xD1B681, "metal")
        for h in (1.01, 2.03):
            f.box(s * 0.23, 0.47, h, 0.074, 0.12, 0.052, STEEL, "metal")
    f.box(0, 0.48, 0.02, 0.16, 0.33, 3.72, trim)
    f.box(0, 1.04, 3.795, 8.82, 2.4, 0.33, cap)
    for j in range(-4, 5):
        f.box(j * 0.94, 1.21, 3.77, 0.056, 1.99, 0.026, DARK)
        f.tiletop(j * 0.94, 1.53, 3.763, 0.472, 0.102, 0xFFEED4, "glow", down=True)
    f.box(0, 1.18, 4.115, 8.86, 2.13, 0.071, trim)
    f.box(0, 2.08, 4.132, 8.27, 0.16, 1.162, 0x283D49)
    for j in (-3.64, -1.2, 1.2, 3.64):
        f.box(j, 1.07, 4.96, 0.092, 2.04, 0.11, cap)
    f.box(0, 0.50, 4.095, 8.5, 0.30, 1.25, cap)
    f.panel(0, 2.164, 4.149, 8.19, 0.035, 0xC0A475)
    # The campus plate from stage.py still sits at d=2.175 m.
    if house:
        _plate(f, key, 2.58, 0.454, 2.30, 1.16)


def _awning(f, x, y, w, reach, colour):
    """A sloping canvas, folded scallops and triangular tubular brackets."""
    edge, top = reach, 0.20
    a, b = x - w / 2, x + w / 2
    roof = [(a, edge, y), (b, edge, y), (b, top, y + 0.38), (a, top, y + 0.38)]
    f.quad(*roof, colour, shade=(colour, colour, tint(colour, 0.77), tint(colour, 0.77)))
    f.quad(*reversed(roof), tint(colour, 0.66))
    f.box(x, edge, y - 0.038, w, 0.053, 0.069, tint(colour, 0.68))
    for u in (a + 0.13, b - 0.13):
        for d, h in ((0.09, y - 0.45), (0.09, y + 0.34)):
            f.mesh("metal").rod(f.p(u, d, h), f.p(u, edge, y - 0.021), 0.021, STEEL, sides=5, cap=False)
    n = round(w / 0.274)
    for k in range(n):
        l, r = a + w * k / n, a + w * (k + 1) / n
        c = tint(colour, 1 if k % 2 else 0.965)
        f.quad((l, edge, y - 0.117), (r, edge, y - 0.117), (r, edge, y), (l, edge, y), c)
        f.quad(
            (l, edge, y - 0.117),
            (l + 0.07, edge, y - 0.182),
            (r - 0.07, edge, y - 0.182),
            (r, edge, y - 0.117),
            c,
        )


def _shop_glass(f, l, r, y, high, seed, depth=0.14, upper=False):
    """A glazed shop bay with stock and light strips behind the outer glass."""
    w = r - l
    x = (l + r) / 2
    h = high - y
    frame = 0x454E52 if upper else 0x3B3A3A
    # The back plate is inside the building. The outer window stays at its
    # contact plane, so displays never put a blocking wall out in the lane.
    f.panel(x, -0.8, y, w, h, 0x293331, upper=0x565752)
    for side, sign in ((l, 1), (r, -1)):
        f.at(side, 0, sign * pi / 2).panel(sign * (0.81 - depth) * 0.5, 0, y, 0.81 + depth, h, 0x535954)
    f.tiletop(x, (depth - 0.8) / 2, high, w, 0.8 + depth, 0x575960, down=True)
    f.tiletop(x, (depth - 0.8) / 2, y, w, 0.8 + depth, 0x594D43)
    n = max(2, round(w / 1.18))
    step = w / n
    for j in range(n):
        u = l + (j + 0.5) * step
        f.panel(
            u,
            -0.624,
            y + 0.117,
            step - 0.092,
            h - 0.293,
            0x26343C,
            "window" if (j + seed) % 4 == 1 else "solid",
            0x637580,
        )
        if upper or j % 3 == 0:
            f.box(u, -0.42, high - 0.182, step * 0.78, 0.117, 0.039, 0xFFEFCD, "glow")
        if not upper and j not in (n // 2 - 1, n // 2):
            _texture(
                f,
                u,
                -0.074,
                y + 0.113,
                step - 0.069,
                1.263,
                "stock",
                (0xFBF9EC, 0xD1E1DE, 0xEAD2C3, 0xE6E2C0)[(seed + j) % 4],
            )
            for row in range(3):
                f.box(u, -0.116, y + 0.118 + row * 0.398, step - 0.076, 0.172, 0.031, 0xB9AD8E)
        elif upper:
            # The deep upper sashes reflect the opposing grey residence.
            f.panel(u, -0.439, y + 0.071, step - 0.105, 0.462, 0x333B43, upper=0x444749)
            if (j + seed) % 3 == 1:
                f.panel(u, -0.393, y + 0.284, 0.51, 0.571, 0x55302D, upper=0x944733)
                for k in range(4):
                    f.panel(u, -0.374, y + 0.38 + k * 0.109, 0.336 - 0.03 * k, 0.021, 0xC9AD7B)
        if j:
            f.box(l + j * step, depth, y, 0.052, 0.093, h, frame)
        f.panel(u, depth, y, step, h, 0x718895, "glass")
    f.box(x, depth + 0.006, y - 0.015, w, 0.113, 0.077, frame)
    f.box(x, depth + 0.006, high - 0.075, w, 0.113, 0.077, frame)
    f.box(x, depth + 0.018, high - 0.46, w, 0.084, 0.041, frame)


def _upper(f, l, r, colour, header=None):
    x, w = (l + r) / 2, r - l
    _shop_glass(f, l + 0.075, r - 0.075, 4.12, 6.84, round(x), 0.163, True)
    f.box(x, 0.078, 4.011, w, 0.27, 0.163, 0x403B40)
    f.box(x, 0.118, 6.811, w, 0.28, 0.186, tint(colour, 0.70))
    _pressed(f, x, 0.272, 6.962, w, 1.41, colour)
    f.box(x, 0.124, 8.365, w, 0.381, 0.096, tint(colour, 0.7))
    for u in (l + 0.051, r - 0.051):
        f.box(u, 0.128, 4.119, 0.109, 0.318, 4.32, tint(colour, 0.75))
        for y in (4.19, 8.17):
            f.panel(u, 0.298, y, 0.078, 0.124, DARK)
    if header:
        board = min(w - 0.512, 7.65 if header == "hotpot" else 5.54)
        u = x + 1.45 if header == "hotpot" else x
        f.box(u, 0.284, 7.01, board + 0.092, 0.145, 1.276, tint(colour, 0.61))
        _texture(f, u, 0.365, 7.055, board, 1.184, header)
    # Occasional red uprights are visible through the continuous railing.
    for k in range(1, ceil(w / 4.1)):
        u = l + k * w / ceil(w / 4.1)
        f.box(u, -0.241, 4.12, 0.187, 0.333, 2.76, tint(colour, 0.76))
    f.box(x, 0.363, 4.12, w, 0.48, 0.068, 0x484B4A)
    f.box(x, 0.54, 5.22, w, 0.057, 0.055, 0x373A40)
    f.panel(x, 0.545, 4.19, w, 1.03, 0x667580, "glass")
    n = max(2, round(w / 1.42))
    for k in range(n):
        f.box(l + (k + 0.5) * w / n, 0.54, 4.167, 0.045, 0.044, 1.09, 0x393C42)


def _store(f, l, r, colour, name, poster=None):
    w, x = r - l, (l + r) / 2
    f.box(x, 0.082, 3.05, w, 0.357, 1.03, colour)
    if name:
        bw = min(w - 0.217, 5.1 if name in ("market", "motto") else 3.68)
        _texture(f, x, 0.268, 3.08, bw, 0.956, name)
    for u in (l + 0.081, r - 0.081):
        f.box(u, 0.072, 0.02, 0.162, 0.331, 3.081, tint(colour, 0.94))
    f.panel(x, 0, 0, w, 1.06, 0x484842)
    _shop_glass(f, l + 0.133, r - 0.133, 1.045, 3.064, round(x))
    # Below the existing 11 cm plinth, set the shopfront in front of the stone.
    f.box(x, 0.097, 0.063, w - 0.32, 0.164, 0.996, tint(colour, 0.68))
    if poster and name != "motto":
        _texture(f, x - w * 0.318, 0.186, 0.106, min(2.29, w * 0.297), 0.91, poster)
        f.panel(x + w * 0.318, 0.186, 0.206, w * 0.23, 0.061, 0xAC9B78)
    for s in (-1, 1):
        u = x + s * 0.546
        f.panel(u, 0.198, 0.085, 1.062, 2.50, 0x2B3638, upper=0x46545A)
        f.panel(u, 0.226, 0.085, 1.062, 2.50, 0x92A09F, "glass")
        f.box(x + s * 1.078, 0.225, 0.058, 0.07, 0.125, 2.56, STEEL, "metal")
        f.box(x + s * 0.101, 0.29, 0.91, 0.038, 0.042, 0.666, 0xD8C8AA, "metal")
    f.box(x, 0.229, 0.051, 0.048, 0.122, 2.56, STEEL, "metal")
    f.panel(x, 0.271, 1.19, 2.18, 0.10, tint(colour, 1.22))
    f.box(x, 0.214, 2.583, 2.24, 0.127, 0.086, 0x827D77)
    f.tiletop(x, 0.562, 0.052, 1.937, 0.615, 0x34473E)
    if name == "motto":
        _texture(f, x - w * 0.296, 0.216, 0.172, w * 0.31, 1.999, poster)
    else:
        _texture(f, x + 0.584, 0.259, 1.52, 0.399, 0.311, "open")
    if name in ("market", "motto", "fruit", "rice", "tea"):
        _awning(
            f,
            x,
            2.67,
            min(w - 0.26, 5.67),
            1.35,
            0xDAB8AD if name in ("market", "motto") else tint(colour, 1.26),
        )


# The left end of the green kiosk faces the west approach. Its upper terrace
# projects over the service window and keeps clear of OSM footway 1316175151.
BAKERY = (-21.46, -15.52, 2.31)


def _bakery(f):
    l, r, reach = BAKERY
    x, w = (l + r) / 2, r - l
    f.box(x, reach / 2, 0.05, w, reach, 3.965, GREEN)
    for side, length in (
        (f.at(x, reach), w),
        (f.at(l, reach / 2, -pi / 2), reach),
        (f.at(r, reach / 2, pi / 2), reach),
    ):
        width = length - 0.32
        side.box(0, 0.045, 3.016, length + 0.091, 0.151, 0.978, tint(GREEN, 0.72))
        _texture(side, 0, 0.131, 3.068, min(4.12, width), 0.87, "pastry")
        for u in (-width / 2, width / 2):
            side.box(u, 0.056, 0.039, 0.108, 0.129, 3.019, 0x24453C)
        inner = min(4.53, width - 0.19)
        side.panel(0, 0.016, 0.94, inner, 1.957, 0x353334, upper=0x201C1D)
        side.box(0, 0.122, 0.931, inner + 0.142, 0.284, 0.081, 0xB3ADA1)
        side.box(0, 0.05, 2.753, inner, 0.097, 0.056, 0xFFE8B6, "glow")
        n = 2 if length > 3 else 1
        for k in range(n):
            _texture(
                side,
                (k - 0.5 * (n - 1)) * inner / n,
                0.025,
                1.062,
                inner / n - 0.065,
                1.194,
                "pastries",
            )
        side.panel(0, 0.103, 1.025, inner, 1.74, 0x445955, "glass")
        side.box(0, 0.101, 2.28, inner, 0.077, 0.06, STEEL)
        _texture(side, 0, 0.044, 0.155, min(inner, 3.309), 0.655, "menu")
        side.box(0, 0.127, 4.00, length + 0.267, 0.343, 0.132, 0x3E4D4B)
        side.box(0, 0.123, 5.168, length + 0.243, 0.048, 0.05, DARK)
        for j in range(1, round(length / 1.24) + 1):
            u = (j / round(length / 1.24) - 0.5) * length
            side.box(u, 0.123, 4.117, 0.051, 0.044, 1.084, DARK)
        side.panel(0, 0.123, 4.138, length, 1.02, 0x728784, "glass")
    f.tiletop(x, reach / 2, 4.102, w, reach, 0x666866)


def _hawker(f, x):
    """Glazed hawthorn display case with three shelves and bamboo skewers."""
    f.box(x, 0.473, 0.045, 2.61, 0.811, 0.577, IVORY)
    _texture(f, x, 0.891, 0.101, 1.435, 0.456, "candy")
    for k in range(3):
        y = 0.635 + 0.225 * k
        f.box(x, 0.47, y, 2.56, 0.757, 0.039, STEEL)
        for j in range(11):
            u = x + (j - 5) * 0.211
            f.box(u, 0.42, y + 0.084, 0.019, 0.56, 0.017, 0xC5A772)
            for n in range(3):
                f.mesh("solid").rod(
                    f.p(u, 0.448 + n * 0.117, y + 0.074),
                    f.p(u, 0.551 + n * 0.117, y + 0.074),
                    0.057,
                    0xA82A21 if (k + j) % 3 else 0xC5631F,
                    sides=6,
                )
    for side in (-1, 1):
        f.box(x + 1.265 * side, 0.818, 0.608, 0.048, 0.046, 0.764, STEEL, "metal")
        g = f.at(x + 1.275 * side, 0.461, side * pi / 2)
        g.panel(0, 0, 0.63, 0.746, 0.668, 0x809699, "glass")
        f.box(x + 1.265 * side, 0.108, 0.608, 0.048, 0.046, 0.764, STEEL, "metal")
    f.panel(x, 0.839, 0.67, 2.534, 0.629, 0x789995, "glass")
    f.box(x, 0.466, 1.294, 2.62, 0.823, 0.066, 0xA7B3B2, "metal")


def _shops(f, w):
    a, b = -w / 2, w / 2
    l, r, _ = BAKERY
    for left, right, c, key in (
        (a, -31.04, WINE, "hotpot"),
        (-31.04, l, 0x943E42, "pot"),
        (l, r, 0xC5B7A3, None),
        (r, -4.48, 0xB6725B, None),
        (-4.48, 4.48, 0x8C8B82, None),
        (4.48, 12.62, 0xA74837, "tea"),
        (12.62, 21.42, 0xD4B184, None),
        (21.42, 29.1, 0x626653, "noodles"),
        (29.1, b, 0xBD5939, None),
    ):
        _upper(f, left, right, c, key)
    for left, right, c, key, poster in (
        (a, -38.42, 0xE3B54C, "snacks", None),
        (-38.42, -30.24, 0x302833, "market", "orange"),
        (-30.24, l, 0x302833, "motto", "orange"),
        (r, -10.05, 0x9C4531, "tea", None),
        (-10.05, -4.48, 0x314A52, "noodles", None),
        (4.48, 11.18, 0x465E41, "fruit", "orange"),
        (11.18, 18.44, 0xB85532, "rice", None),
        (18.44, 24.35, 0xDDC590, "buns", None),
        (24.35, 33.80, 0x654A3D, "pot", None),
        (33.8, b, 0x36434C, "noodles", None),
    ):
        _store(f, left, right, c, key, poster)
    _awning(f, -37.02, 6.54, 7.52, 0.978, 0xBD3D45)
    _awning(f, -41.57, 6.51, 1.53, 0.975, 0xDEB35E)
    _hawker(f, -41.25)
    _bakery(f)
    # Bench beneath the tea poster and the single camera above the west case.
    for j in range(4):
        f.box(
            -28.36,
            0.336 + j * 0.111,
            0.411,
            2.35,
            0.098,
            0.072,
            (0x90502E, 0x9E5830, 0x9E5327, 0x915333)[j],
        )
    for s in (-1, 1):
        f.box(-28.36 + 0.94 * s, 0.506, 0.048, 0.12, 0.396, 0.377, 0x453630)
    f.box(-38.117, 0.344, 3.163, 0.076, 0.241, 0.088, STEEL)
    lens = f.at(-38.117, 0.552, -1.08)
    lens.box(0, 0, 3.17, 0.126, 0.29, 0.113, IVORY)
    lens.box(0, 0.151, 3.188, 0.111, 0.016, 0.077, DARK)
    _entry(f)
    _pressed(f, 0, 0, 0.026, 8.96, 4.03, 0x6B6B65)
    return 11


def _market_end(f, w):
    """Service elevation, including the shop-row identification at the west end."""
    n = max(1, round(w / 6.56))
    pitch = w / n
    for k in range(n):
        x = (k + 0.5 - n / 2) * pitch
        for j, y in enumerate((-0.12, 4.07)):
            c = (0xA44739, 0xB05F39, 0x735454, 0xBEAC95, 0x844945)[(k + 2 * j) % 5]
            _pressed(f, x, 0, y, pitch, 4.191 if not j else 4.29, c)
            f.box(x, 0.02, y + 0.123, pitch, 0.158, 0.129, tint(c, 0.78))
            for sx in (x - pitch * 0.5 + 0.048, x + pitch * 0.5 - 0.048):
                f.box(sx, 0.03, y + 0.061, 0.096, 0.149, 4.078, tint(c, 0.78))
            if j or k % 3:
                f.box(x, 0.041, y + 1.27, pitch * 0.66, 0.116, 1.411, DARK)
                _surface(f, x, 0.105, y + 1.283, pitch * 0.647, 1.37, 6, 0xE7E2D9, "college")
            else:
                f.panel(x, 0.079, 1.046, 2.51, 1.51, 0x445259)
                for row in range(9):
                    f.panel(x, 0.086, 1.113 + row * 0.157, 2.37, 0.081, 0x717D7B)
    f.box(0, 0.083, 7.44, w, 0.247, 0.63, DARK)
    _pressed(f, 0, 0.211, 7.45, w, 0.607, 0xAA553E)
    f.box(0, 0.027, 8.348, w, 0.269, 0.116, 0x674340)
    if f.s < -0.82:
        f.box(0, 0.138, 2.889, w - 0.29, 0.144, 1.094, 0x302833)
        _texture(f, -1.97, 0.221, 2.97, 4.438, 0.935, "market")
        _texture(f, 2.397, 0.221, 2.97, 3.69, 0.935, "motto")


def _stone(f, x, w, top):
    n = max(1, round(w / 4.2))
    for j in range(n):
        _surface(f, x + ((j + 0.5) / n - 0.5) * w, 0.012, 0.02, w / n, top - 0.02, style.TILE, 0x96918B)
    for j in range(1, round(top / 0.313)):
        f.panel(x, 0.017, 0.315 * j, w, 0.016, 0x6A6B66)
    for j in range(1, round(w / 0.568)):
        f.panel(x + (j / round(w / 0.568) - 0.5) * w, 0.018, 0.02, 0.014, top - 0.02, 0x73726F)


def _bow(f, cx, pitch, h, n, index):
    """An eight-sash enclosed bay. Put the facet seams under actual mullions."""
    from qinyuan_halls import arc, POSTS
    from facade_skin import appliance

    width = pitch - 2.057
    top, low = h * n - 0.12, h - 0.12
    # The dark base rises just past the first floor. Ground windows sit
    # behind bars. The mapped building has no individual ground-floor ACs.
    _stone(f, cx, pitch, low + 0.14)

    for s in (-1, 1):
        x = cx + s * width * 0.25
        _surface(f, x, 0.043, 0.12, width * 0.5, low, 7, 0xD8CABE, "dorm")
        u = cx + s * (width + pitch) * 0.25
        for k in range(1, n):
            y = k * h - 0.12
            _surface(f, u, 0, y, (pitch - width) / 2, h, style.TILE, 0xFFF7E7)
            f.panel(u, 0.016, y + 1.09, 0.537, 1.84, 0x454E53, upper=0x888B87)
            f.panel(u, 0.023, y + 2.395, 0.543, 0.073, IVORY)
            if k % 2:
                for j in range(6):
                    f.panel(u, 0.034, y + 2.489 + j * 0.067, 0.52, 0.036, 0xCFCAC1)
            appliance(f, u - s * 0.05, y + 0.368, 0.928)
            f.box(u - s * 0.038, 0.145, y + 0.307, 0.864, 0.397, 0.069, 0x84877F, "metal")
        f.box(u + s * 0.418, 0.068, 1.052, 0.082, 0.133, top - 1.08, 0xABA99E)
    for j in range(28):
        u = cx + width * ((j + 0.5) / 28 - 0.5)
        f.panel(u, 0.083, 1.055, 0.025, low - 1.085, 0x595C58, upper=0x83847E)
    f.panel(cx, 0.087, 2.18, width, 0.052, 0x76786F)
    ul, vb, ur, _, _, vt, _, _ = style.uv(style.tile(7))
    for j, ((x, d), (u, v)) in enumerate(pairwise(arc(width))):
        a, b = cx + x, cx + u
        s, t = POSTS[j % 4 : j % 4 + 2]
        m = ul + (ur - ul) * s / 504
        q = ul + (ur - ul) * t / 504
        glass = f.at(a, d, -atan2(v - d, u - x))
        length = hypot(u - x, v - d)
        for k in range(1, n):
            y = k * h - 0.12
            seed = k * 7 + j * 3 + index * 101
            shade = (0xFFF9EB, 0xFFF5E4, 0xFFF7E8)[(index + k) % 3]
            f.mesh("dorm").quad(
                f.p(a, d, y),
                f.p(b, v, y),
                f.p(b, v, y + h),
                f.p(a, d, y + h),
                shade,
                (m, vb, q, vb, q, vt, m, vt),
            )
            edge = y + h * 0.341
            f.quad(
                (a, d + 0.059, edge),
                (b, v + 0.059, edge),
                (b, v + 0.059, edge + 0.101),
                (a, d + 0.059, edge + 0.101),
                0x9D958C,
                shade=(0x8C8A81, 0x8C8A81, IVORY, IVORY),
            )
            f.quad((a, d, edge), (b, v, edge), (b, v + 0.059, edge), (a, d + 0.059, edge), 0x7F7B73)
            f.quad(
                (a, d + 0.059, edge + 0.101),
                (b, v + 0.059, edge + 0.101),
                (b, v, edge + 0.101),
                (a, d, edge + 0.101),
                IVORY,
            )
            glass.panel(0.02, 0.021, y + 1.18, 0.048, h - 1.42, 0xD1D0C9, upper=IVORY)
            # Match the active pane to the atlas gasket, leaving the mullion
            # and raised sill exposed. Each night panel is a single quad.
            if seed % 9 in (0, 2, 5):
                u0 = (16 + 118 * (j % 4) + 11 - s) / (t - s)
                pane = length * 96 / (t - s)
                glass.panel(
                    u0 * length + pane * 0.5,
                    0.010,
                    y + 0.397 * h,
                    pane,
                    0.374 * h,
                    (0x525956, 0x475253, 0x46545A)[k % 3],
                    "window",
                    0x989993,
                )
        for y, down, c in ((low, True, 0x9D998F), (top, False, 0xCCCBC1)):
            pts = [f.p(a, d, y), f.p(b, v, y)]
            if v > 0.0001:
                pts.append(f.p(b, 0, y))
            if d > 0.0001:
                pts.append(f.p(a, 0, y))
            if down:
                pts.reverse()
            batch = f.mesh("solid")
            (batch.tri if len(pts) == 3 else batch.quad)(*pts, c)
        f.quad(
            (a, d + 0.048, low),
            (b, v + 0.048, low),
            (b, v + 0.048, low + 0.135),
            (a, d + 0.048, low + 0.135),
            0xA0988E,
        )
    # A deep horizontal eave over each stack. Its stepped return is visible
    # from the gable at the southeast street corner.
    f.box(cx, 0.388, top - 0.077, width + 0.477, 1.03, 0.174, IVORY)
    f.box(cx, 0.445, top + 0.097, width + 0.526, 1.04, 0.076, 0x9B998C)
    f.box(cx, 0.462, top + 0.17, width + 0.581, 1.071, 0.081, IVORY)


def _hui_bays(key, w):
    count = HUIYUAN[key]
    pitch = w / count
    for j in range(count):
        yield pitch * (j + 0.5 - count / 2), pitch


def _hui_front(f, w, n, h, key):
    """Continuous rows of bowed bays, including over the south entrance."""
    for j, (x, pitch) in enumerate(_hui_bays(key, w)):
        _bow(f, x, pitch, h, n, j)
    _entry(f, key)
    return HUIYUAN[key], 2 * (n - 1) * HUIYUAN[key]


def _solar(f, top):
    """Paired banks of tilted tubes, silver tanks and brackets on the ridge."""
    for side in (-1, 1):
        for j in range(12):
            x = -2.15 + side * (2.37 + 2.23 * j)
            g = f.at(x, -10.58)
            a, b = -1.02, 0.76
            g.mesh("metal").rod(
                g.p(-1.06, a, top + 3.52), g.p(1.06, a, top + 3.52), 0.161, 0xCAC9BD, sides=8
            )
            for u in (-0.84, 0.84):
                g.box(u, a, top + 2.21, 0.065, 0.069, 1.28, STEEL)
                g.box(u, b, top + 2.27, 0.061, 0.066, 0.386, STEEL)
            g.quad(
                (-1, b, top + 2.63),
                (1, b, top + 2.63),
                (1, a, top + 3.48),
                (-1, a, top + 3.48),
                0x365367,
                "metal",
            )
            for k in range(13):
                u = k / 6 - 1
                g.quad(
                    (u - 0.012, b, top + 2.65),
                    (u + 0.012, b, top + 2.65),
                    (u + 0.012, a, top + 3.50),
                    (u - 0.012, a, top + 3.50),
                    0x7091AC,
                )
            g.box(0, b, top + 2.584, 2.04, 0.112, 0.092, STEEL)


def _shuo_front(f, w, n, h):
    """Flat pairs of windows set between recessed grey service shafts."""
    from facade_skin import appliance

    count = 11
    pitch = w / count
    for j in range(count):
        x = (j + 0.5 - count / 2) * pitch
        g = f.at(x, 0)
        _stone(g, 0, pitch, h + 0.15)
        if abs(x) > 4:
            for s in (-1, 1):
                a = s * (pitch * 0.247 + 0.02)
                g.box(a, 0.088, 0.046, pitch * 0.472, 0.175, 2.88, 0x46525A)
                _surface(g, a, 0.181, 0.093, pitch * 0.438, 2.72, style.DOOR, 0xA4ADB2, "college")
                g.panel(a, 0.197, 1.134, pitch * 0.437, 0.056, 0x8EABA7)
                g.box(a, 0.086, 2.892, pitch * 0.475, 0.24, 0.245, 0x586365)
                g.box(a, 0.386, 3.144, pitch * 0.5, 0.967, 0.116, 0xA19D92)
                g.tiletop(a, 0.628, 3.134, pitch * 0.26, 0.089, 0xFFDFB7, "glow", down=True)
        for level in range(1, n):
            y = level * h - 0.12
            for s in (-1, 1):
                a = s * (pitch - 1.35) * 0.25
                _surface(g, a, 0, y, (pitch - 1.35) / 2, h, 2, 0xF5F1EA, "dorm")
                g.box(a, 0.069, y + 1.179, pitch * 0.347, 0.196, 0.07, 0xC6C4B9)
                if (j + 3 * level + s) % 5 == 2:
                    g.panel(a + 0.305, 0.019, y + 1.264, 0.52, 0.899, 0x485862, "window", 0x9B9C91)
                u = s * (pitch / 2 - 0.3375)
                g.panel(u, 0, y, 0.675, h, 0x4D555B, upper=0x788083)
                g.box(s * (pitch / 2 - 0.68), 0.159, y, 0.138, 0.367, h, 0xCCC8BD)
                g.panel(u, 0.016, y + 1.042, 0.553, 1.53, 0x384851, upper=0x5E7784)
                g.box(u, 0.087, y + 0.914, 0.676, 0.245, 0.089, 0x7D7F7D)
                for k in range(3):
                    g.panel(u, 0.229, y + 1.19 + k * 0.266, 0.675, 0.042, 0x8C9696)
            if j:
                appliance(g, -pitch * 0.5, y + 0.23, 0.864)
        g.box(0, 0.098, h * n - 0.276, pitch, 0.581, 0.199, 0xD6D4CC)
    _entry(f, RESIDENCE)
    _solar(f, h * n - 0.12)
    return count * 2, (n - 1) * (count - 1)


def _hip_roof(pack, g, x, z, key, height):
    from facade_skin import roof

    pts = [(a, height + 0.64, b) for a, b in list(g.minimum_rotated_rectangle.exterior.coords)[:4]]
    if dist(pts[0], pts[1]) < dist(pts[1], pts[2]):
        pts = pts[1:] + pts[:1]
    roof(pack, g, x, z, key, height, pts, 0x57565C if key == RESIDENCE else 0x754C46, hipped=True)


def _is_stair(f, w):
    return abs(f.s) > 0.9 and w > 14.8


def _balconies(g, n, h):
    """Open stair landings rise in a stack above the side service entrance."""
    for k in range(n):
        y = k * h - 0.12
        g.panel(0, 0.037, y + 0.177, 2.87, 2.48, 0x464E52, upper=0x858984)
        g.panel(-0.308, 0.054, y + 0.191, 0.072, 2.45, IVORY)
        g.panel(0, 0.055, y + 2.23, 2.91, 0.067, IVORY)
        if not k:
            for s in (-1, 1):
                g.box(1.52 * s, 0.234, 0.025, 0.142, 0.533, 3.23, 0x908E81)
            _surface(g, 0, 0.134, 0.066, 2.856, 2.55, style.DOOR, 0xDCDAD4, "college")
            g.box(0, 0.164, 0.068, 0.062, 0.043, 2.554, STEEL)
            g.box(0, 0.6, 2.722, 3.223, 1.265, 0.154, 0x777D7A)
            continue
        g.box(0, 0.651, y, 3.462, 1.483, 0.162, 0xBAB7AB)
        g.box(0, 1.323, y + 0.124, 3.458, 0.151, 1.03, IVORY)
        g.box(0, 1.324, y + 1.136, 3.55, 0.187, 0.085, 0x9A998F)
        for side in (-1, 1):
            g.box(1.66 * side, 0.612, y + 0.159, 0.156, 1.35, 0.978, 0xE2DFD3)
            g.box(1.66 * side, 0.62, y + 1.145, 0.178, 1.365, 0.074, 0xA29E93)
            g.box(1.47 * side, 0.586, y - 0.109, 0.144, 1.36, 0.144, 0xAAA79B)
        g.tiletop(0, 0.712, y - 0.014, 0.263, 0.252, 0xAAA69A, down=True)
    g.box(0, 0.69, n * h - 0.228, 3.889, 1.739, 0.21, IVORY)
    g.box(0, 0.706, n * h - 0.021, 3.963, 1.767, 0.094, 0x9B988C)


def _home_other(f, w, n, h, key):
    """The street-facing rear is flat with grey, regular window bands."""
    north = f.c < -0.8 and w > 50
    count = max(1, round(w / 3.25))
    pitch = w / count
    for j in range(count):
        x = pitch * (j + 0.5 - count / 2)
        for level in range(n):
            y = h * level - 0.12
            _surface(f, x, 0, y, pitch, h, style.TILE, 0xF9F7EF if level else 0x878784)
            if north:
                f.panel(x, 0.021, y + 1.079, pitch * 0.73, 1.94, 0x485860, upper=0x8F9DA5)
                for s in (-1, 1):
                    f.panel(x + pitch * 0.127 * s, 0.031, y + 1.078, 0.055, 1.951, 0xD7D6CF)
                f.panel(x, 0.046, y + 2.541, pitch * 0.75, 0.061, IVORY)
                f.box(x, 0.048, y + 1.033, pitch * 0.778, 0.11, 0.082, 0xBABAB6)
                if (j + 3 * level) % 5 == 1:
                    f.panel(x, 0.057, y + 1.138, pitch * 0.224, 1.39, 0x4B535C, "window", 0x83979D)
        if north:
            f.box(x - pitch / 2 + 0.057, 0.036, 1.047, 0.103, 0.186, n * h - 1.35, 0xCDCEC7)
    if not north:
        _stone(f, 0, w, h + 0.263)
    for k in range(1, n):
        f.panel(0, 0.029, k * h - 0.115, w, 0.028, 0xA4A49C)
    if w > 3.0:
        f.box(0, 0.17, n * h - 0.252, w + 0.179, 0.559, 0.213, 0xF0EEE7)
    if _is_stair(f, w):
        _balconies(f, n, h)
        f.box(-w / 2 + 2.163, 0.051, h + 0.602, 1.369, 0.074, 0.721, 0x555C66)
        _texture(f, -w / 2 + 2.163, 0.093, h + 0.626, 1.32, 0.673, key)
    elif key == RESIDENCE and abs(f.s) > 0.88 and w > 9.3:
        for j in range(n):
            y = j * h + 0.62
            _surface(f, -1.52, 0.055, y, 1.24, 1.813, 7, 0xD0CFCF, "dorm")
            f.box(-1.52, 0.101, y + 1.79, 1.37, 0.18, 0.062, 0xB5B0A6)
    return count


def elevation(pack, g, x, z, i, name, kind, height, n, stats):
    """Apply these profiles at the existing, collision-adjusted footprints."""
    if i not in (MARKET, RESIDENCE) and i not in HUIYUAN:
        return False
    market = i == MARKET
    if n != (2 if market else 6):
        raise ValueError("Check the East Street height at " + i)
    bays = units = 0
    for f, w in _faces(pack, g):
        front = f.c > 0.9 and w > 50
        if market:
            if front:
                bays += _shops(f, w)
            else:
                _market_end(f, w)
        elif front:
            h = (height + 0.12) / n
            count, units = _shuo_front(f, w, n, h) if i == RESIDENCE else _hui_front(f, w, n, h, i)
            bays += count
        else:
            bays += _home_other(f, w, n, (height + 0.12) / n, i)
    if not market:
        _hip_roof(pack, g, x, z, i, height)
    stats[i] = dict(
        name=name,
        kind="college" if market else "dorm",
        row=style.style(i, name, kind)[1],
        level=n,
        bays=bays,
        ac=units,
        porch=True,
    )
    if i in HUIYUAN:
        stats[i]["curved"] = HUIYUAN[i]
    return True


def _ring(f, points):
    return [[round(x, 5), round(z, 5)] for x, _, z in (f.p(u, d, 0) for u, d in points)]


def _rect(f, l, r, a, b):
    return _ring(f, ((l, a), (r, a), (r, b), (l, b)))


def _solid(data, f, l, r, a, b, top, low=-0.07):
    data.setdefault("siteSolids", []).append([_rect(f, l, r, a, b), round(top, 4), round(low, 4)])


def _pavers(f, l, r, a, b, h, c, period):
    u, v = (r - l) / period, (b - a) / period
    f.mesh("slabs").quad(
        f.p(l, b, h), f.p(r, b, h), f.p(r, a, h), f.p(l, a, h), c, (0, 0, u, 0, u, v, 0, v)
    )


def _flags(f, l, r, a, b, h):
    """Cool, wide paving courses contrast with the red shop and lobby aprons."""
    from qinyuan_halls import _tile

    _tile(f, l, r, a, b, "college", style.PAVERS, 0xBFCAD3, h, 5.73)


def _board(f, data, text):
    """Double-faced, folded pavement board, inclined on both sides."""
    caution = text == "caution"
    c = 0xEECB38 if caution else 0x9FA69F
    w, h = (0.327, 0.617) if caution else (0.659, 1.051)
    for side in (-1, 1):
        g = f.at(0, 0, pi if side < 0 else 0)
        for u in (-w * 0.5, w * 0.5):
            g.mesh("solid").rod(g.p(u, 0.214, 0.046), g.p(u, 0, h + 0.128), 0.026, c, sides=5)
        a, b, t, r = CELLS[text]
        uv = style.uv((a + 4, b + 4, t - 8, r - 8))
        g.mesh("streetscape").quad(
            g.p(-w / 2, 0.211, 0.118),
            g.p(w / 2, 0.211, 0.118),
            g.p(w / 2, 0.019, h + 0.075),
            g.p(-w / 2, 0.019, h + 0.075),
            0xFFFFFF,
            uv,
        )
        g.box(0, 0.203, 0.099, w + 0.016, 0.044, 0.051, c)
    f.box(0, 0, h + 0.066, w + 0.057, 0.078, 0.071, c)
    _solid(data, f, -w / 2 - 0.02, w / 2 + 0.02, -0.226, 0.226, h + 0.136)


def park_cycles(f, data, x, d, marks):
    """Park bikes along a local row, with '-' marking an empty 1.013 m bay."""
    if not marks or not set(marks) <= set("012-"):
        raise ValueError("Check parked cycle row")
    # The parked bike meshes are registered once by west_square.park(). Use
    # the identical placement frame for each bike's narrow collision outline.
    for k, key in enumerate(marks):
        u = x + k * 1.013
        f.tiletop(u - 0.50, d, 0.057, 0.032, 1.973, 0xEADED0)
        if key == "-":
            continue
        g = f.at(u, d + 0.056 * sin(k * 13 + x), 0.109 * sin(u * 0.85))
        f.pack.place("parkCycle" + key, g.x, 0.051, g.z, -g.angle)
        _solid(data, g, -0.335, 0.335, -0.813, 0.846, 1.167)
    f.tiletop(u + 0.506, d, 0.057, 0.032, 1.973, 0xEADED0)


def _cart(f, data):
    """Small covered delivery tricycle along the dorm side of the lane."""
    pink = 0xBC8A95
    f.box(0, 0, 0.383, 2.748, 1.173, 0.145, 0x363C3F)
    f.box(0, 0, 0.492, 2.742, 1.23, 0.76, pink)
    for s in (-1, 1):
        g = f.at(0, 0, pi if s < 0 else 0)
        for u in (-0.987, 0.987):
            g.mesh("solid").rod(g.p(u, 0.524, 0.346), g.p(u, 0.681, 0.346), 0.294, 0x242A2D, sides=12)
            g.mesh("metal").rod(g.p(u, 0.68, 0.346), g.p(u, 0.696, 0.346), 0.166, STEEL, sides=10)
        g.panel(0, 0.621, 1.243, 2.671, 0.602, 0x303F4A, upper=0x62727B)
        for u in (-1.33, -0.328, 1.33):
            g.box(u, 0.608, 1.21, 0.073, 0.074, 0.691, IVORY)
        for h in (0.741, 0.964, 1.209):
            g.box(0, 0.626, h, 2.726, 0.031, 0.045, 0xD8B0BA)
        end = f.at(s * 1.37, 0, s * pi / 2)
        end.panel(0, 0, 1.244, 1.24, 0.6, 0x455562, upper=0x677F8C)
        end.box(0, 0.029, 1.161, 1.229, 0.062, 0.088, IVORY)
        end.panel(0, 0.011, 0.609, 1.018, 0.361, 0xD0C7B9)
        for k in range(10):
            end.panel(0, 0.017, 0.625 + k * 0.033, 0.97, 0.011, 0x5E666D)
        for u in (-0.456, 0.456):
            end.box(u, 0.025, 0.527, 0.175, 0.044, 0.092, 0xA13C32)
        end.box(0, 0.048, 0.432, 1.38, 0.114, 0.091, 0x42484B)
        end.panel(0, 0.015, 1.242, 0.045, 0.589, IVORY)
    # Narrow curved roof with closed end caps.
    rim = [(cos(j * pi / 10) * 0.668, 1.837 + 0.191 * sin(j * pi / 10)) for j in range(11)]
    for (d, y), (e, t) in pairwise(rim):
        f.quad((-1.403, d, y), (1.403, d, y), (1.403, e, t), (-1.403, e, t), 0xE5E1D6)
        for side in (-1, 1):
            a, b = ((d, y), (e, t)) if side < 0 else ((e, t), (d, y))
            f.mesh("solid").tri(
                f.p(side * 1.403, *a), f.p(side * 1.403, *b), f.p(side * 1.403, 0, 1.802), 0xC4C6C2
            )
    _solid(data, f, -1.411, 1.411, -0.683, 0.683, 2.046, 0.067)


def _street(f, w, data):
    # Grey pedestrian paving and a warm brick strip at the shop thresholds.
    l, r = -w / 2, w / 2
    _flags(f, l - 11.07, r + 5.26, -0.066, 9.28, 0.043)
    _pavers(f, l, r, -0.054, 3.04, 0.047, 0xF6DDC7, 2.415)
    for d in (0.42, 2.85, 3.055, 6.353):
        f.tiletop(0, d, 0.052, w, 0.065, 0x797E80)
    for u in (-39.1, -27.04, -13.5, 3.64, 18.87, 32.32):
        f.tiletop(u, 1.446, 0.052, 0.291, 2.994, 0x888889)
    park_cycles(f, data, -37.71, 7.398, "0101")
    park_cycles(f, data, -24.88, 7.51, "-02-1")
    park_cycles(f, data, 12.44, 7.61, "01-2")
    _cart(f.at(-30.55, 7.563, pi), data)
    _board(f.at(-38.396, 1.024, -0.914), data, "yam")
    _board(f.at(-36.028, 2.092, -1.282), data, "caution")
    _board(f.at(-14.422, 0.987, -0.779), data, "menu")
    _board(f.at(10.419, 1.674, -0.92), data, "orange")
    # Physical display case, shopfront, canopy and raised balcony outlines.
    _solid(data, f, -42.56, -39.94, 0.035, 0.90, 1.365)
    _solid(data, f, -29.535, -27.185, 0.273, 0.733, 0.483)
    for a, b in ((l, -4.48), (4.48, r)):
        _solid(data, f, a, b, 0.012, 0.265, 3.051)
    _solid(data, f, BAKERY[0] - 0.175, BAKERY[1] + 0.175, 0.014, BAKERY[2] + 0.17, 5.19)
    _solid(data, f, l, r, 0.01, 0.572, 5.276, 4.017)
    for x, w in ((-34.33, 5.67), (-25.85, 5.67), (-12.785, 5.21), (7.83, 5.67), (14.81, 5.67)):
        _solid(data, f, x - w / 2, x + w / 2, 0.087, 1.377, 3.10, 2.48)


def _steps(f, data, margin=4.073):
    """Stone entrance steps with a 1.38-metre sloping lane at the side."""
    split = margin - 1.437
    for a, b, rise in ((0, 1.43, 0.444), (1.43, 1.779, 0.311), (1.779, 2.128, 0.179)):
        right = margin if a == 0 else split
        c = 0xACA89C
        f.box((right - margin) / 2, (a + b) / 2, 0.032, margin + right, b - a, rise - 0.032, c)
        f.tiletop((right - margin) / 2, b - 0.052, rise + 0.003, margin + right, 0.084, 0xD9D2C3)
        data["steps"].append([_rect(f, -margin, right, a, b), rise + 0.006])
    _pavers(f, -margin, margin, 0.647, 1.336, 0.449, 0xE6D4BE, 3.865)
    f.tiletop(0, 0.997, 0.456, 2.196, 0.653, 0x434C4C)
    a, b = 1.43, 5.83
    l, r = split, margin
    f.quad((l, b, 0.05), (r, b, 0.05), (r, a, 0.444), (l, a, 0.444), 0xB3B0A7)
    for u, s in ((l, -1), (r, 1)):
        p = [(u, a, 0.047), (u, b, 0.047), (u, b, 0.05), (u, a, 0.444)]
        f.quad(*(p if s < 0 else reversed(p)), 0x858076)
        for d, y in ((a, 0.444), (b, 0.05)):
            f.mesh("metal").rod(f.p(u, d, y), f.p(u, d, y + 0.7), 0.026, STEEL, sides=6)
        f.mesh("metal").rod(f.p(u, a, 1.144), f.p(u, b, 0.75), 0.03, STEEL, sides=6)
        _solid(data, f, u - 0.027, u + 0.027, a, b, 1.144)
    x = (l + r) / 2
    data.setdefault("siteFloors", []).append(
        [*f.p(x, a, 0)[::2], 0.45, *f.p(x, b, 0)[::2], 0.056, r - l]
    )


def _ball(f, data):
    """Stone bollard on a short plinth, including its thin reflective stripe."""
    b = f.mesh("solid")
    b.rod(f.p(0, 0, 0.053), f.p(0, 0, 0.145), 0.177, 0x817F79, sides=10)
    for k in range(8):
        a = (k - 4) * pi / 8
        t = (k - 3) * pi / 8
        r, q = max(0.018, 0.247 * cos(a)), max(0.018, 0.247 * cos(t))
        b.rod(
            f.p(0, 0, 0.35 + 0.246 * sin(a)),
            f.p(0, 0, 0.35 + 0.246 * sin(t)),
            r,
            0xA84238 if k == 4 else 0xB5B2A9,
            rb=q,
            sides=10,
            cap=False,
        )
    _solid(data, f, -0.204, 0.204, -0.204, 0.204, 0.595)


def _court(f, w, data):
    """Keep the entire existing central route and both sides of its steps."""
    _pavers(f, -6.18, 5.87, 0.05, 11.279, 0.046, 0xF5DDC4, 2.639)
    _flags(f, 5.87, w / 2 + 0.168, 0.023, 6.6, 0.045)
    _flags(f, w / 2 + 0.168, w / 2 + 3.02, -9.21, 6.60, 0.045)
    _flags(f, 5.87, w / 2 + 3.02, 6.60, 8.25, 0.045)
    for u in (6.88, 12.99, 20.42, 27.16, 34.69, 39.93):
        f.tiletop(u, 7.425, 0.051, 0.16, 1.66, 0xB4A090)
    f.tiletop(24.53, 8.223, 0.051, 37.254, 0.1, 0xB6AD99)
    _steps(f, data)
    for u in (-5.05, -2.99, 3.11, 5.27):
        _ball(f.at(u, 9.78), data)
    for u in (6.50, 15.03, 22.068):
        f.box(u, 4.418, 0.035, 1.212, 1.068, 0.614, 0x948C81)
        f.box(u, 4.418, 0.643, 1.275, 1.131, 0.089, 0xC6B9A8)
        f.tiletop(u, 4.418, 0.737, 1.161, 1.011, 0x4E4939)
        f.pack.place("shrub", *f.p(u, 4.418, 0.691), 0.22 * u, 1.24, 1.351, 1.117, 0xC4E0A6)
        _solid(data, f, u - 0.625, u + 0.625, 3.856, 4.98, 0.733)
    park_cycles(f, data, 6.491, 1.598, "01-02")
    park_cycles(f, data, 31.646, 1.604, "0-011-2")
    for j in range(10):
        f.pack.place(
            "shrub", *f.p(16 + j * 1.12, 1.765, 0.074), 1.18 * j, 0.912, 1.116, 0.877, 0xBED09D
        )
    # Small low-voltage post, short arm and down-facing fixture.
    g = f.at(28.908, 3.364, -0.643)
    g.mesh("metal").rod(g.p(0, 0, 0.045), g.p(0, 0, 2.975), 0.046, IVORY, sides=7)
    g.box(0, 0.111, 1.959, 0.336, 0.192, 0.301, IVORY)
    g.box(0, 0.157, 2.91, 0.081, 0.343, 0.066, STEEL)
    g.box(0, 0.353, 2.864, 0.147, 0.28, 0.148, IVORY)
    g.box(0, 0.494, 2.888, 0.108, 0.036, 0.093, DARK)
    _solid(data, g, -0.075, 0.075, -0.062, 0.1, 3.003)
    _board(f.at(-2.435, 3.318, -0.083), data, "caution")


# East-facing entrances on the north building's south frame. The centres of
# the two open passages follow the original 12 approach and footpath 1316175157.
# The footprints end at different longitudes, as in the aerial survey.
_HALL = {
    "862952676": (27.35, 9.25, -12.68, 9.32, 11.105),
    "862952674": (35.25, 12.15, -8.98, 12.25, 20.92),
}


def _lobby_roof(g, data, left, right):
    """A stone-tiled bow with a projecting drip edge and recessed downlights."""
    arc = [(left + (right - left) * j / 20, 0.77 + 1.99 * sin(j * pi / 20)) for j in range(21)]
    for (x, d), (u, v) in pairwise(arc):
        for y, sign, c in ((3.68, -1, 0x85837D), (5.077, 1, 0x777472)):
            pts = [(x, d, y), (u, v, y), (u, -7.16, y), (x, -7.16, y)]
            g.quad(*(pts if sign > 0 else reversed(pts)), c)
        for low, high, off, c in (
            (3.68, 3.79, 0.055, 0x9A9790),
            (3.79, 4.97, 0, 0x69655E),
            (4.97, 5.077, 0.049, 0xADA593),
        ):
            g.quad((x, d + off, low), (u, v + off, low), (u, v + off, high), (x, d + off, high), c)
        for y in (4.07, 4.36, 4.65):
            g.quad(
                (x, d + 0.006, y),
                (u, v + 0.006, y),
                (u, v + 0.006, y + 0.019),
                (x, d + 0.006, y + 0.019),
                0x55524E,
            )
        g.box(x, d, 3.786, 0.018, 0.022, 1.19, 0x534F4A)
        g.tiletop((x + u) * 0.5, 0.541, 3.672, 0.245, 0.128, 0xFFE7BC, "glow", down=True)
    g.box((left + right) / 2, -7.12, 3.68, right - left, 0.122, 1.397, 0x716C64)
    for x in (left, right):
        g.box(x, -3.19, 3.68, 0.092, 7.934, 1.397, 0x716C64)
    _texture(g, (left + right) / 2, 2.79, 3.85, 3.46, 1.06, "hui")
    outline = [(left, -7.17), (right, -7.17), *reversed(arc)]
    data["siteSolids"].append([_ring(g, outline), 5.08, 3.669])


def _lobby_wing(g, data, key, side, end):
    """Glazed vestibule alongside the public through-passage."""
    inner = 2.38 * side
    a, b = sorted((inner, end))
    w = b - a
    x = side * 4.96
    g.box((a + b) / 2, -3.495, 0.039, w, 6.974, 3.65, 0x656864)
    _solid(data, g, a, b, -7.02, 0.115, 3.689)
    for f in (g, g.at(0, -7.002, pi)):
        u = x if f is g else -x
        for s in (-1, 1):
            _surface(f, u + s * 1.156, 0.024, 0.449, 2.286, 3.15, style.DOOR, 0xE7E8E3, "college")
            f.box(u + s * 0.122, 0.069, 1.248, 0.06, 0.075, 0.763, 0xC2B08E, "metal")
        f.panel(u, 0.048, 1.461, 4.58, 0.113, 0x5D9393)
        f.panel(u, 0.052, 1.592, 4.58, 0.018, 0xE4E6D2)
        f.box(u, 0.042, 0.447, 0.087, 0.089, 3.149, STEEL)
        f.box(u, 0.088, 2.752, 2.546, 0.092, 0.634, 0x435658)
        _plate(f, key, u, 0.141, 2.783, 2.49)
    _steps(g.at(x, 0), data, 2.75)
    for u in (x - 2.46, x + 2.46):
        g.box(u, 0.046, 0.058, 0.221, 0.125, 3.571, 0xB2AEA1)
        for k in range(10):
            g.panel(u, 0.113, 0.379 + k * 0.326, 0.227, 0.018, 0x74716C)
    outer = side * 7.615
    g.panel((end + outer) / 2, 0.015, 0.746, abs(end - outer), 2.53, 0x313B40, upper=0x76878A)
    g.box((end + outer) / 2, 0.051, 0.703, abs(end - outer), 0.138, 0.092, STEEL)
    for t in (0.1, 0.5, 0.9):
        g.panel(outer + (end - outer) * t, 0.038, 0.771, 0.065, 2.519, 0xADA999)
    # Light and louvred panels face the walkway on both sides.
    wall = g.at(inner, -3.51, -side * pi / 2)
    _stone(wall, 0, 6.98, 3.683)
    for u in (-1.562, 1.562):
        _surface(wall, u, 0.026, 1.057, 2.502, 1.923, 7, 0xD6D1BC, "dorm")
        wall.box(u, 0.063, 1.004, 2.634, 0.134, 0.102, 0xABA899)
        wall.tiletop(u, 0.73, 3.667, 1.165, 0.141, 0xFFDFBC, "glow", down=True)


def _hui_court(f, data, north):
    front, axis, left, right, edge = _HALL[north]
    g = f.at(front, axis, pi / 2)
    _lobby_roof(g, data, left, right)
    _lobby_wing(g, data, north, 1, right)
    _lobby_wing(g, data, PAIRS[north], -1, left)
    _pavers(g, -8.16, 8.16, -0.075, edge, 0.052, 0xE0B79C, 2.96)
    _flags(g, -2.39, 2.39, -8.13, -0.075, 0.051)
    # The upper walk at 12 returns north to the level end of the Wenda
    # retaining wall. Keep the bollards, planter boxes and paving on dry land.
    terrace = north == "862952676"
    bollards = (2.26, 4.01) if terrace else (3.34, 6.46)
    for s in (-1, 1):
        for q in bollards:
            _ball(g.at(q * s, edge - 0.96), data)
        g.tiletop(7.97 * s, edge * 0.50, 0.056, 0.155, edge, 0xB49B7C)
        g.tiletop(1.87 * s, -3.509, 0.055, 0.164, 6.917, 0xBBAD8A)
        u, v = 7.49 * s, 10.64 if terrace else edge - 2.17
        g.box(u, v, 0.049, 1.029, 1.21, 0.523, 0x988E7E)
        g.box(u, v, 0.568, 1.085, 1.266, 0.097, 0xB3A995)
        g.tiletop(u, v, 0.669, 1.032, 1.18, 0x393B2C)
        g.pack.place("shrub", *g.p(u, v, 0.627), 0.732 * s, 0.918, 1.132, 0.962, 0xB7D48F)
        _solid(data, g, u - 0.55, u + 0.55, v - 0.64, v + 0.64, 0.671)
    _board(g.at(-7.164, 3.27, -0.162), data, "caution")
    # Bike bays face away from the lobby steps, clear of the walking line.
    _flags(g, 8.16, 9.08, 0.02, edge, 0.05)
    # The last row runs parallel to the ramp so its full approach remains
    # free even beyond the bottom of the handrails.
    for j in range(3):
        park_cycles(g.at(8.432, 5.287 + j * 2.137), data, 0, 0, str(j))
    _flags(g, -8.737, -8.16, 0.02, edge, 0.05)
    park_cycles(g.at(-7.638, 6.514, pi / 2), data, -3.039, 0, "2-01")
    # A white pole with a hooded light and distribution cabinet.
    post = g.at(8.229, 3.256)
    post.mesh("metal").rod(post.p(0, 0, 0.055), post.p(0, 0, 3.56), 0.059, IVORY, sides=8)
    post.box(0, 0.071, 2.173, 0.429, 0.169, 0.422, 0xDDD9CA)
    post.box(0, 0.162, 3.489, 0.114, 0.432, 0.083, IVORY)
    post.box(0, 0.364, 3.357, 0.237, 0.292, 0.153, 0xB8B6AC)
    post.panel(0, 0.513, 3.376, 0.176, 0.093, DARK)
    _solid(data, post, -0.075, 0.075, -0.071, 0.083, 3.561)


# Keep the same tree slots and pair each moved instance
# with its original cylinder so restoring past trips cannot shift other IDs.
_TRANSPLANTS = {
    (-1663.16, -37.65): (-1696.85, 5.59),
    (-1672.10, -2.61): (-1675.90, -1.86),
    (-1640.70, 0.26): (-1688.87, 4.78),
    (-1627.93, -6.39): (-1680.94, 3.70),
    (-1626.16, -1.05): (-1625.65, -8.76),
    (-1720.71, 132.48): (-1720.83, 114.29),
    (-1718.88, 141.32): (-1716.15, 147.22),
    (-1733.47, 147.97): (-1736.97, 148.34),
    (-1739.06, 137.41): (-1741.08, 135.71),
    (-1768.20, 101.20): (-1772.78, 101.72),
    (-1727.88, 79.63): (-1726.61, 82.23),
    (-1731.87, 53.29): (-1736.55, 50.21),
    (-1731.30, 62.18): (-1738.56, 44.44),
    (-1729.69, 65.28): (-1733.39, 40.41),
}


def _planting(pack, data, drive):
    trees = {tuple(p[:2]): p for p in data["trees"] if tuple(p[:2]) in _TRANSPLANTS}
    for name in ("plane0", "plane1", "osmanthus"):
        for row in pack.instances.get(name, ()):
            key = round(row[0], 2), round(row[2], 2)
            if key not in trees:
                continue
            dest = _TRANSPLANTS[key]
            if drive.distance(Point(dest)) < 0.77:
                raise ValueError("Check East Street planting at " + str(dest))
            row[0], row[2] = dest
            trees.pop(key)[:2] = dest
    if trees:
        raise ValueError("Missing tree mesh at " + str(trees))
    for row in pack.instances.get("shrub", ()):
        if (round(row[0], 2), round(row[2], 2)) == (-1670.90, -5.18):
            row[0], row[2] = -1675.35, -0.54


def bake(pack, data, drive):
    """Append new colliders after the pre-existing v1.1 scene and rails."""
    from qinyuan_halls import arc

    _planting(pack, data, drive)
    solids = data.setdefault("siteSolids", [])
    start = len(solids)
    for _, height, pts, i, _ in data["buildings"]:
        if i not in (RESIDENCE, MARKET) and i not in HUIYUAN:
            continue
        for f, w in _faces(pack, Polygon(pts)):
            if f.c > 0.9 and w > 50:
                if i == MARKET:
                    _street(f, w, data)
                    continue
                if i == RESIDENCE:
                    _court(f, w, data)
                    for a, b in ((-w / 2, -4.48), (4.48, w / 2)):
                        _solid(data, f, a, b, 0, 0.195, 3.09)
                        _solid(data, f, a, b, 0, 0.87, 3.261, 3.139)
                    continue
                if i in PAIRS:
                    _hui_court(f, data, i)
                for x, pitch in _hui_bays(i, w):
                    run = [(x + u, d + 0.055) for u, d in arc(pitch - 2.057)]
                    run += [(run[-1][0], -0.016), (run[0][0], -0.016)]
                    solids.append([_ring(f, run), height + 0.02, (height + 0.12) / 6 - 0.12])
            elif i in HUIYUAN and _is_stair(f, w):
                # Clearance beneath each separate landing, including the
                # ground awning and parapet. Do not seal the open gaps.
                _solid(data, f, -1.611, 1.611, -0.02, 1.23, 2.876, 2.722)
                for k in range(1, 6):
                    y = (height + 0.12) * k / 6 - 0.12
                    _solid(data, f, -1.741, 1.741, -0.02, 1.43, y + 1.224, y - 0.109)
                _solid(data, f, -1.98, 1.98, -0.02, 1.59, height + 0.193, height - 0.108)
                for u in (-1.52, 1.52):
                    _solid(data, f, u - 0.074, u + 0.074, -0.064, 0.504, 3.26)
    # Check both the mapped width of the lane and the campus approach. All
    # pavement extras sit outside their sweeps, including the projecting kiosk.
    walks = [
        LineString(p).buffer(w / 2, quad_segs=4)
        for w, _, _, p, i in data["roads"]
        if i in ("1316175151", "1316175157")
    ]
    for key in (RESIDENCE, *HUIYUAN):
        link = style.LINKS[key]
        walks.append(LineString(link["line"]).buffer(link["radius"]))
    for pts, top, base in solids[start:]:
        shape = Polygon(pts)
        if (
            not shape.is_valid
            or shape.distance(drive) < 0.12
            or (base < 2.1 and any(shape.intersects(walk) for walk in walks))
        ):
            raise ValueError("Check East Street clearance at " + str(shape.centroid))
    print(
        "Dongyuan: glazed shops, two shared halls,",
        sum(HUIYUAN.values()),
        "bowed dorm bays,",
        len(solids) - start,
        "collision outlines",
    )
