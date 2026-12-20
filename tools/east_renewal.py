"""Buildings along the north road, the two wings of the training centre,
and the former dining lanes. Coordinates refer to the in-game street plan.
The campus guide and photographs identify massing, not construction heights.
"""

from math import pi, sin, cos
from shapely.geometry import LineString, Polygon, Point, box
from shapely.ops import unary_union
from geometry import tint
from survey_frame import Frame, contact, move_fixtures
from north_campus import light, sheet, cap, MIST, INK, CONCRETE

# West to east. Low pitched roofs step down from block 1 to the trackside annex.
LABS = [
    ("862952684", "科创1号楼", -1586.9, -64.1, -0.224, 72.0, 11.0, 4, 0xD0ACA1),
    ("862952683", "南气宾馆餐饮部", -1457.5, -90.2, -0.172, 94.0, 10.7, 3, 0xC3B399),
    ("862952681", "科创3号楼", -1341.15, -110.68, -0.13, 69.1, 10.8, 3, 0xCB9F91),
    ("862952679", "科创4号楼", -1237.28, -123.1, -0.082, 64.3, 11.0, 1, 0xD8BEA0),
]
REPLACES = {k: 4.87 + 3.33 * (n - 1) for k, _, _, _, _, _, _, n, _ in LABS}
REPLACES.update(
    {
        "478391050": 17.75,
        "1316175146": 18.37,
        "862952682": 20.73,
        "1316305739": 9.45,
        "1316305741": 11.54,
        "1316307762": 19.56,
        "1316307763": 19.56,
        "1114843837": 19.74,
        "1316302535": 13.05,
        "1057168414": 17.95,
    }
)


def hip(f, u, v, w, d, base, rise, color, *, seams=False):
    """Five-sided ridge cover, short hipped ends and a continuous rain gutter."""
    a, b = w / 2 + 0.34, d / 2 + 0.32
    ridge = max(0.29, a - b * 0.82)
    for side in (-1, 1):
        p = (u - a * side, v + side * b, base)
        q = (u + a * side, v + side * b, base)
        r = (u + ridge * side, v, base + rise)
        t = (u - ridge * side, v, base + rise)
        f.quad(p, q, r, t, color)
        f.batch().tri(f.pos(*q), f.pos(q[0], v - side * b, base), f.pos(*r), tint(color, 1.09))
        f.line(p, q, 0.091, 0xA6A9A9)
        f.line(p, t, 0.087, tint(color, 1.13))
        f.line(q, r, 0.087, tint(color, 1.10))
        if seams:
            for i in range(1, round(2 * ridge)):
                x = u - ridge + i * ridge * 2 / round(2 * ridge)
                f.line(
                    (x, v, base + rise + 0.012),
                    (x, v + side * b, base + 0.012),
                    0.025,
                    tint(color, 1.13),
                    sides=4,
                )
    f.line((u - ridge, v, base + rise), (u + ridge, v, base + rise), 0.144, tint(color, 1.11))
    for index in range(3):
        f.barrier(
            u,
            v,
            w - (index + 0.5) * d * 0.19,
            d * (5 - index * 2) / 6,
            base - 0.10,
            base + rise * (index + 1) / 3,
        )


def laboratory(f, k, name, w, d, n, wall):
    top = REPLACES[k]
    block4 = n == 1
    a = 8.3 if block4 else 9.14
    z = d / 2
    f.mass(0, 0, w, d, -0.11, top, wall)
    f.box(0, 0, w + 0.173, d + 0.19, 0.05, 1.04, 0x857B76, block=True)
    f.box(0, 0, w + 0.42, d + 0.45, top - 0.45, top + 0.02, MIST, block=True)
    for side in [-1, 1]:
        g = f.wing(0, 0, 0 if side == 1 else pi)
        for j in range(n):
            y = 0.8 if j == 0 else 4.97 + (j - 1) * 3.33
            bays = round(w / 3.46)
            for i in range(bays):
                x = (i - (bays - 1) * 0.5) * w / bays
                if abs(x) < a / 2 + 0.82 and side == 1:
                    continue
                light(g, x, z, 1.78, y + 0.54, 2.11, i + j * 17, True)
                g.box(x, z + 0.072, 2.18, 0.263, y + 0.42, y + 0.556, 0xDCD8CE)
            if j:
                g.box(0, z + 0.035, w + 0.28, 0.19, y - 0.49, y - 0.27, MIST)
        for end in [-1, 1]:
            g.box((w / 2 - 0.46) * end, z + 0.085, 0.65, 0.224, 0.26, top - 0.32, 0xE5D5C1)
            g.line(
                ((w / 2 - 0.83) * end, z + 0.237, 0.18),
                ((w / 2 - 0.83) * end, z + 0.237, top - 0.31),
                0.073,
                0x635E58,
            )
        tip = f.wing(side * w / 2, 0, -side * pi / 2)
        for j in range(n):
            for u in (-2.28, 2.28):
                light(tip, u, 0, 1.38, 1.62 + 3.31 * j, 1.89, j + int(k), True)
    hip(f, 0, 0, w, d, top + 0.03, 1.93 if n == 1 else 2.46, 0x655552 if n > 1 else 0x665C55, seams=True)
    f.mass(0, z + 0.69, a, 1.51, -0.06, top + 0.13, tint(wall, 1.04))
    f.box(0, z + 1.03, a + 0.32, 1.92, top + 0.12, top + 0.29, MIST, block=True)
    for j in range(1, n):
        for x in [-2.49, 0, 2.49]:
            f.pane(x, z + 1.47, 2.11, 5.43 + 3.33 * (j - 1), 7.76 + 3.33 * (j - 1), deep=True)
    f.door(0, z + 1.47, name, width=5.5 if not block4 else 4.86, tall=2.39 if block4 else 2.89)
    for side in (-1, 1):
        f.box(side * 3.55, z + 1.56, 0.57, 0.48, 0.09, top + 0.05, MIST, block=True)
    if k == "862952683":
        f.sign("科创2号楼", w * 0.316, z + 0.141, 4.22, 5.21, 0.86)
        f.box(w * 0.316, z + 0.064, 5.44, 0.137, 3.68, 4.71, INK)


def training_wing(f, key, name, w, d, levels=5):
    z = d / 2
    edge = REPLACES[key]
    f.mass(0, 0, w, d, -0.12, edge, 0xE0E7E8)
    f.box(0, 0, w + 0.21, d + 0.18, 0.08, 0.86, 0x7A898D, block=True)
    f.box(0, 0, w + 0.87, d + 0.91, edge - 0.19, edge + 0.21, MIST, block=True)
    south = key == "1316175146"
    for corner in (-1, 1):
        face = f.wing(0, 0, 0 if corner == 1 else pi)
        front = (corner > 0) == south
        bays = 2 * round(w / 8.5) + 1
        pitch = w / bays
        for j in range(levels):
            y = 0.74 if not j else 4.32 + 3.275 * (j - 1)
            for b in range(bays):
                i = b - bays // 2
                u = i * pitch
                if front and abs(i) <= 1:
                    continue
                light(face, u, z, pitch * 0.737, y + 0.36, 2.08, 3 * b + j, True)
                face.box(u, z + 0.182, pitch * 0.892, 0.39, y + 0.183, y + 0.353, 0xD9DBDA)
                if j in (1, 2, 3, 4):
                    sheet(face, u, z + 0.015, pitch * 0.7, y - 0.619, 0.69, 0xA8BFCD)
            face.box(0, z + 0.17, w + 0.42, 0.57, y - 0.419, y - 0.272, MIST)
        for k in range(bays + 1):
            u = k * pitch - w / 2
            face.box(u, z + 0.32, 0.276, 0.652, 0.06, edge + 0.08, MIST, block=k in (0, bays))
        if front:
            face.box(0, z + 0.31, pitch * 3 - 0.23, 0.81, 4.17, edge - 0.5, 0x1F4D74, block=True)
            for i in range(-3, 4):
                u = i * pitch * 0.411
                for j in range(4):
                    sheet(face, u, z + 0.749, pitch * 0.392, 4.26 + j * 3.164, 3.08, 0x32628A, "window")
                face.box(u + pitch * 0.194, z + 0.819, 0.082, 0.161, 4.18, edge - 0.5, INK)
            for s in (-1, 1):
                face.box(s * pitch * 1.51, z + 0.59, 0.78, 1.29, 0.088, edge + 0.29, MIST, block=True)
            face.door(0, z + 0.15, name, width=6.86, tall=2.97)
            face.box(0, z + 1.26, pitch * 3.31, 3.36, 3.29, 3.48, 0x7A8E9C, block=True)
            if south:
                face.box(0, z + 0.91, 8.72, 0.22, 13.48, 15.07, 0x24496A)
                face.sign("国际教育学院", 0, z + 1.03, 14.273, 8.47, 1.52)
        g = f.wing(corner * w / 2, 0, -corner * pi / 2)
        g.box(0, 0.041, d * 0.35, 0.12, 0.2, edge - 0.29, 0xADBDC4)
        for b in (-1, 0, 1):
            for j in range(levels):
                light(g, b * d * 0.28, 0.112, 2.69, 1.17 + 3.33 * j, 1.95, j + b * 3)
        for i in range(3):
            u = corner * w * (0.214 + i * 0.104)
            f.box(u, 0.36, 4.03, d * 0.69, edge + 0.23, edge + 0.39, 0xADB9BD)
            for row in range(6):
                f.box(u, (row - 2.5) * d * 0.094, 3.05, d * 0.077, edge + 0.39, edge + 0.53, 0x75888D)
    for u in (-w * 0.197, w * 0.197):
        cap(f, u, -0.14, 6.52, 4.65, edge + 0.09, 1.91, MIST)


def rotunda(f):
    """A drum with a transparent band and an oval coffered roof joining the two bars."""
    u, v = 18.87, 16.49
    h = 15.78

    def p(i, r=1.0):
        a = 2 * pi * i / 44
        return u * r * cos(a), v * r * sin(a)

    def point(i, r, y):
        return (*p(i, r), y)

    perimeter = f.polygon([p(i) for i in range(44)])
    f.physical.append(contact(perimeter, -0.09, h))
    f.batch().floor(perimeter, h, 0xC8CFD0)
    for i in range(44):
        for j in range(4):
            a, b = 0.03 + j * 3.78, 3.83 + j * 3.78
            f.quad(
                point(i, 1, a),
                point(i, 1, b),
                point(i + 1, 1, b),
                point(i + 1, 1, a),
                0x2E577A if j else 0x264461,
                "window",
            )
            f.quad(
                point(i, 1.009, b - 0.24),
                point(i, 1.009, b),
                point(i + 1, 1.009, b),
                point(i + 1, 1.009, b - 0.24),
                0xA5BAC2,
            )
        f.line(point(i, 1.002, 0.09), point(i, 1.002, h), 0.089, 0xB9CDCF)
        f.quad(
            point(i, 1.025, h - 0.67),
            point(i, 1.025, h),
            point(i + 1, 1.025, h),
            point(i + 1, 1.025, h - 0.67),
            MIST,
        )
        for j in range(3):
            a = 1.025 - j * 0.233
            b = a - 0.233
            low = h + (1 - a * a) * 1.8
            high = h + (1 - b * b) * 1.8
            f.quad(point(i, a, low), point(i, b, high), point(i + 1, b, high), point(i + 1, a, low), 0xDBE0DE)
            if i % 2 == 0:
                f.line(point(i, a, low + 0.02), point(i, b, high + 0.02), 0.068, 0x98A6AE)
        f.batch().tri(
            f.pos(*point(i, 0.326, h + 1.61)),
            f.pos(0, 0, h + 1.74),
            f.pos(*point(i + 1, 0.326, h + 1.61)),
            0x668BA0,
        )
    return perimeter


def hotel(f):
    """Inset top floor, pale limestone walls and a canopy over the forecourt."""
    z = 8.55
    top = REPLACES["862952682"]
    f.mass(0, 0, 67.5, 17.1, -0.1, top, 0xD3C4AB)
    f.mass(-32.62, 0.63, 6.3, 19.5, -0.1, 17.46, 0xE4D7C4)
    f.box(0, 0, 67.77, 17.25, 0.05, 1.04, 0x8D857D, block=True)
    for s in [-1, 1]:
        g = f.wing(0, 0, 0 if s == 1 else pi)
        for i in range(-8, 9):
            for j in range(6):
                y = 0.96 + 3.28 * j
                if j == 0 and -3 < i < 1 and s == 1:
                    continue
                light(g, i * 3.86, z, 2.79, y + 0.39, 2.035, j * 11 + i)
                g.box(i * 3.86, z + 0.17, 3.07, 0.39, y + 0.21, y + 0.39, 0xE6DEC6)
        for i in range(-9, 10):
            g.box(i * 3.63, z + 0.122, 0.213, 0.28, 0.48, top - 0.22, MIST)
        g.box(0, z + 0.17, 67.98, 0.59, top - 0.7, top + 0.16, MIST)
        for j in range(6):
            tip = f.wing(s * (33.75 if s == 1 else 35.77), 0, -s * pi / 2)
            for k in [-1, 0, 1]:
                light(tip, k * 4.19, 0, 2.8, j * 3.24 + 1.4, 2.04, k + j)
    for i in [-21.4, -10.12, 13.8]:
        cap(f, i, 0, 6.5, 5.8, top, 2.36, 0xD6C9B3)
    f.mass(28.3, 9.81, 12.95, 3.57, 0, 4.28, 0x44657A)
    f.box(27.4, 10.11, 15.3, 4.6, 4.28, 4.87, 0xDFDAD1, block=True)
    f.box(-3.73, z + 1.94, 13.91, 4.4, 3.28, 3.6, 0x534745, block=True)
    f.door(-3.73, z + 0.37, "南气宾馆", width=7.0)
    for i in [-9.94, 2.3]:
        f.box(i, z + 3.4, 0.5, 0.5, 0.08, 3.41, 0xC2BCB7, block=True)


def lizheng(f):
    """Grid of tall projecting piers with two low blue entry porches."""
    z = 7.33
    y = REPLACES["1057168414"]
    w = 47.38
    f.mass(0, 0, w, z * 2, -0.08, y, 0xDBDAD5)
    f.box(0, 0, w + 0.57, z * 2 + 0.68, y - 0.26, y + 0.19, MIST, block=True)
    f.box(0, 0, w + 0.20, z * 2 + 0.20, 0.03, 0.73, 0x9B9991, block=True)
    pitch = w / 14
    for s in [-1, 1]:
        g = f.wing(0, 0, pi if s < 0 else 0.0)
        for i in range(15):
            u = (i - 7) * pitch
            g.box(u, z + 0.21, 0.49, 0.69, -0.06, y, 0xEDECE4, block=True)
            g.box(u, z + 0.58, 0.17, 0.07, 0.25, y - 0.32, 0xB5ACA0)
            if i == 14:
                continue
            for j in range(5):
                if j == 0 and s == 1 and i in (5, 8):
                    continue
                h = 1.02 + j * 3.41
                light(g, u + pitch / 2, z, 2.68, h, 1.94, i + j)
                g.box(u + pitch / 2, z + 0.15, 2.89, 0.35, h - 0.43, h - 0.11, 0xA99172)
                g.box(u + pitch / 2, z + 0.22, 2.89, 0.48, h - 0.11, h + 0.03, MIST)
        g.box(0, z + 0.19, 47.75, 0.68, y - 0.44, y + 0.11, MIST)
        # A broad slab with a vertical stairwell in each gable.
        t = f.wing(s * w / 2, 0, -s * pi / 2)
        t.box(0, 0.11, 2.54, 0.3, 0.31, y - 0.1, 0xABB8C0)
        for j in range(5):
            light(t, 0, 0.27, 1.54, 1.36 + 3.41 * j, 2.18, j)
        u = s * 1.5 * pitch
        f.box(u, z + 0.53, 5.32, 1.17, 0.02, 3.06, 0x25608A, block=True)
        f.box(u, z + 1.47, 6.74, 3.43, 3.07, 3.41, MIST, block=True)
        if s == -1:
            f.door(u, z + 1.14, "理政楼", width=3.65, tall=2.58)
        else:
            f.pane(u, z + 1.19, 3.41, 0.13, 2.89, bars=3)
        cap(f, s * 18.72, 0, 3.16, 4.45, y + 0.17, 0.73, CONCRETE)
    f.slab(0, z + 3.08, 46.2, 4.49, 0.079, 0xACC1A4)
    for i in range(-7, 8):
        f.slab(i * 3.17, z + 3.08, 0.118, 4.49, 0.082, 0xD9DDC9)


def talent(f):
    """Two offset wings with stepped red cornices, facing the valley."""
    for index, (u, v, w, d, n) in enumerate([(-14.08, -1.73, 16.44, 13.1, 6), (8.21, 1.44, 28.2, 12.26, 5)]):
        g = f.wing(u, v)
        e = n * 3.24
        g.mass(0, 0, w, d, -0.05, e, 0xF0E8D9)
        g.box(0, 0, w + 0.47, d + 0.52, e - 0.48, e + 0.21, 0x9A4747, block=True)
        g.box(0, 0, w + 0.78, d + 0.75, e + 0.21, e + 0.39, MIST, block=True)
        g.box(0, 0, w + 0.22, d + 0.23, 0, 0.9, 0x908F87, block=True)
        pitch = w / (4 if not index else 7)
        z = d / 2
        for s in [-1, 1]:
            a = g.wing(0, 0, pi if s < 0 else 0.0)
            for i in range(round(w / pitch)):
                x = (i + 0.5) * pitch - w / 2
                if index and s == 1 and i in (2, 3):
                    continue
                a.box(x, z + 0.022, 2.2, 0.061, 1, e - 0.72, 0xB4C0C4)
                for j in range(n):
                    light(a, x, z + 0.06, 1.82, 1.04 + 3.184 * j, 1.72, i + j)
                    a.box(x, z + 0.11, 2.35, 0.31, 0.84 + 3.184 * j, 1.02 + 3.184 * j, MIST)
                a.box(x - pitch * 0.5, z + 0.29, 0.37, 0.66, 0.28, e + 0.22, 0xE1E0D6, block=True)
            tip = g.wing((-1 if not index else 1) * w * 0.5, 0, pi / 2 if not index else -pi / 2)
            for j in range(n):
                light(tip, 2.35 * s, 0, 1.32, 1.06 + j * 3.19, 1.62, j + index)
        if index:
            g.mass(-pitch * 0.5, z + 0.61, 7.92, 1.33, -0.11, e + 0.31, 0xDED4BF)
            for j in range(1, 5):
                g.pane(
                    -pitch * 0.5,
                    z + 1.31,
                    5.74,
                    3.86 + j * 3.12 - 2.89,
                    3.86 + j * 3.12 - 0.61,
                    0x41758C,
                    bars=3,
                )
            g.door(-pitch * 0.5, z + 1.32, "高端人才工作站", width=5.28, tall=2.65)
            g.pin("涉外楼", pitch * 2.54, z + 2.78)
            g.box(12.6, 0.2, 4.27, 9.58, -0.03, 12.9, 0xE9DDCF, block=True)
        cap(g, 0, -0.67, w * 0.68, d * 0.64, e + 0.32, 1.39, 0xDDD9CF)
        g.box(0, -0.67, w * 0.7, d * 0.68, e + 1.54, e + 1.92, 0xAA4745, block=True)
        g.box(0, -0.67, w * 0.71, d * 0.69, e + 1.92, e + 2.02, MIST)


def clinic(f):
    """Brick ground floor, blue gable and set-back windows behind the forecourt."""
    brick = 0x984F3F
    z = 12.05
    f.mass(0, 0, 32.11, 24.1, -0.09, 4.12, brick)
    f.mass(0.56, -1.58, 27.60, 20.04, 4.12, 9.31, 0x5E6872)
    f.box(0, 0, 32.43, 24.43, 0.08, 0.63, 0x8F877E, block=True)
    f.box(0, 0, 32.41, 24.39, 3.91, 4.23, 0x76392D, block=True)
    f.box(0.56, -1.58, 28, 20.4, 9.21, 9.56, MIST, block=True)
    f.mass(-3.13, -0.74, 16.7, 21.86, 4.2, 10.59, 0x346793)
    for s in (-1, 1):
        g = f.wing(0, 0, pi if s < 0 else 0)
        for i in range(-3, 4):
            if i in (-1, 0) and s == 1:
                continue
            g.pane(i * 4.48, z, 3.58, 0.78, 3.47, glass=0x6392A6, deep=True)
        for x in (-7.93, 1.69, 11.48):
            g.box(x, z + 0.065, 0.37, 0.25, 0.05, 3.94, brick, block=True)
        t = f.wing(s * 16.06, 0, -s * pi / 2)
        for i in range(-2, 3):
            t.pane(i * 4.47, 0, 3.08, 0.87, 3.35, deep=True)
        t.box(0, 0.42, 24.97, 1.33, 3.68, 3.89, 0xDADEDD, block=True)
        for j in range(4):
            light(f.wing(s * 13.8 + 0.56, -1.58, -s * pi / 2), j * 4.68 - 7.03, 0, 3.27, 5.22, 3.27, j)
        h = f.wing(-3.13, -0.74, pi if s < 0 else 0.0)
        for b in range(-7, 8):
            h.box(b * 1.09, 11.01, 0.089, 0.24, 4.27, 12.93 - abs(b) * 0.313, 0x29628D, "metal")
        h.batch().tri(
            h.pos(-8.35, 10.953, 10.58), h.pos(8.35, 10.953, 10.58), h.pos(0, 10.953, 13.05), 0x3B6B9C
        )
        for b in range(2):
            light(g, s * (8.03 + 3.74 * b), 8.45 if s > 0 else 11.61, 3.0, 5.16, 3.37, b, True)
        x = -3.13 + 8.65 * s
        f.quad((-3.13, -12, 13.05), (-3.13, 10.62, 13.05), (x, 10.62, 10.56), (x, -12, 10.56), 0xCCD0D1)
        f.line((x, -12, 10.56), (x, 10.62, 10.56), 0.164, MIST)
        f.line((-3.13, 10.62, 13.05), (x, 10.62, 10.56), 0.134, MIST)
    f.barrier(-3.13, -0.74, 10.57, 21.86, 10.49, 12.23)
    f.door(-2.24, z, "综合门诊部", width=5.94, tall=2.78)
    f.pin("医务室", 7.0, z + 3.07)
    for width, height in ((2.47, 0.68), (0.68, 2.47)):
        f.box(-3.13, 11.17, width, 0.16, 8.16 - height / 2, 8.16 + height / 2, 0xF4F7ED)
    f.box(-3.13, 10.61, 3.29, 0.92, 6.56, 9.78, 0x25604B)


def quarters(f, code, name, w, d):
    """Two low ridges meeting a square stair lantern on Qinyuan 30."""
    double = code == "1316307763"
    z = d / 2
    top = REPLACES[code]
    paint = 0xE9DFC8 if double else 0xDAD2BB
    f.mass(0, 0, w, d, -0.10, top, paint)
    f.box(0, 0, w + 0.33, d + 0.38, -0.08, 1.13, 0x706B66, block=True)
    f.box(0, 0, w + 0.58, d + 0.58, top - 0.19, top + 0.34, MIST, block=True)
    if double:
        for side in [-1, 1]:
            hip(f, side * (w / 4 + 1.75), 0, w / 2 - 3.86, d - 2.8, top + 0.33, 2.57, 0xB55542, seams=True)
        cap(f, 0, 0, 7.43, d - 0.94, top + 0.21, 1.78, MIST)
    else:
        hip(f, 0, 0, w - 1.22, d - 0.94, top + 0.32, 1.78, 0xAA503D, seams=True)
    for s in [-1, 1]:
        g = f.wing(0, 0, 0 if s == 1 else pi)
        bays = 20 if double else 8
        pitch = (w - 6.49) / bays
        for i in range(bays):
            side = i >= bays // 2
            u = (i + 0.5 - bays / 2) * pitch + (3.245 if side else -3.245)
            balcony = i % 3 != 2 if double else i in [0, 3, 4, 7]
            for j in range(6):
                y = 0.36 + j * 3.209
                light(g, u, z, min(pitch * 0.78, 2.48), y + 0.48, 2.01, i + j * 4)
                if balcony:
                    g.box(u, z + 0.29, pitch * 0.93, 0.78, y - 0.18, y + 0.02, 0xECE1CD, block=j == 0)
                    g.box(u, z + 0.64, pitch * 0.93, 0.097, y, y + 0.54, 0x586B7C)
                    g.box(u, z + 0.64, pitch * 0.93, 0.117, y + 0.89, y + 0.973, 0x293F53, "metal")
                    for k in (-1, 0, 1):
                        g.box(u + k * pitch * 0.41, z + 0.64, 0.054, 0.063, y + 0.53, y + 0.91, INK, "metal")
                else:
                    g.box(u, z + 0.12, pitch * 0.85, 0.35, y + 0.33, y + 0.46, 0xC4B499)
            if balcony:
                g.box(u + pitch * 0.447, z + 0.355, 0.17, 0.74, 0.07, top - 0.12, 0x3D4755, block=True)
        g.box(0, z + 0.053, 6.52, 0.23, 0.09, top - 0.15, 0xBEB9A9)
        for j in range(1, 6):
            y = 3.33 * j
            g.pane(0, z + 0.185, 3.55, y + 0.77, y + 2.73, bars=2, deep=True)
            g.box(0, z + 0.31, 4.21, 0.49, y + 0.51, y + 0.64, MIST)
        if s == 1:
            g.door(0, z + 0.19, name, width=4.27, tall=2.43)
        else:
            g.pane(0, z + 0.19, 3.06, 0.2, 2.92, bars=2, deep=True)
        t = f.wing(s * w / 2, 0, -s * pi / 2)
        for i in (-1, 1):
            t.box(i * z * 0.52, 0.07, 2.4, 0.19, 0.08, top - 0.31, 0xCCBCA2)
            for j in range(6):
                light(t, i * z * 0.52, 0.17, 1.63, j * 3.21 + 1.27, 1.31, j + i)
                t.box(i * z * 0.52, 0.32, 1.9, 0.37, j * 3.21 + 1.02, j * 3.21 + 1.23, MIST)
    f.path("steps-" + code, [(0, z + 0.78), (0, z + (39.86 if double else 21.73))], 2.25)


def bake(pack, data, slots, roads):
    import dining_lanes

    root = Frame(pack, data, 0.0, 0.0, 0.0)
    footprints = []
    paths = []
    names = set()

    def register(f, key, name, plan=None):
        footprints.append(f.register(key, name, REPLACES[key], slots[key], plan=plan))
        paths.extend(f.paths)
        names.add(name)

    for key, name, x, z, yaw, w, d, n, color in LABS:
        f = root.site(x, z, yaw)
        laboratory(f, key, name, w, d, n, color)
        if key == "862952683":
            f.pin("科创2号楼", w * 0.316, d / 2 + 2.66)
        register(f, key, name)
    for key, x, z, yaw, name, build in [
        ("862952682", -1444.0, -50.0, -0.139, "南气宾馆", hotel),
        ("1057168414", -1961.0, 348.9, -0.154, "理政楼", lizheng),
        ("1114843837", -1943.5, 430.2, -0.144, "高端人才工作站", talent),
        ("1316302535", -2307.0, 704.0, -0.492, "综合门诊部", clinic),
    ]:
        f = root.site(x, z, yaw)
        build(f)
        register(f, key, name)

    # Split the outline at the connecting drum, but use one contact surface
    # for its glass wall, keeping the saved identity of both wings.
    oval = root.site(-1303.0, 196.83, -0.12)
    drum = rotunda(oval)
    data["siteSolids"].extend(oval.physical)
    for key, x, z, a, w, d, name in [
        ("478391050", -1307.5, 170.5, -0.12, 56.0, 23.0, "雷丁学院"),
        ("1316175146", -1294.6, 225.6, -0.127, 67.0, 28.0, "培训楼"),
    ]:
        f = root.site(x, z, a)
        training_wing(f, key, name, w, d)
        south = key == "1316175146"
        if south:
            f.pin("国际教育学院", 14.65, d / 2 + 3.18)
        f.footprints.append(drum.intersection(oval.rect(0, 20 if south else -20, 48, 40)))
        register(f, key, name)
    for key, name, x, z, yaw, w, d in [
        ("1316307762", "青教公寓6幢", -2210.76, 598.09, -0.022, 30.8, 12.6),
        ("1316307763", "沁园30栋", -2141.83, 586.9, -0.016, 78.65, 24.56),
    ]:
        f = root.site(x, z, yaw)
        quarters(f, key, name, w, d)
        register(f, key, name)
    footprints.extend(dining_lanes.lane(root, slots))
    paths.extend(root.paths)
    names.update(["中苑美食城", "1960街区", "医务室", "涉外楼", "国际教育学院", "科创2号楼"])
    doorsteps = [Point(x, z).buffer(2.36) for n, x, z, *_ in data["pois"] if n in names or "街区" in n]
    clear = unary_union([unary_union(footprints).buffer(1.24), unary_union(paths).buffer(0.35), *doorsteps])
    bounds = box(-2380, -202, -1140, 750)
    walk = unary_union(
        [
            LineString(p).buffer(w / 2 + 0.86)
            for w, n, t, p, k in data["roads"] + data["landmarkPaths"]
            if LineString(p).intersects(bounds)
        ]
    )
    protected = unary_union(
        [
            clear.buffer(0.76),
            walk,
            *[Polygon(p).buffer(2.5) for p in data["water"] if Polygon(p).intersects(bounds)],
            *[Polygon(p).buffer(2.25) for _, _, p, *_ in data["buildings"] if Polygon(p).intersects(bounds)],
            *[Polygon(p).buffer(3.25) for _, p in data["fields"] if Polygon(p).intersects(bounds)],
        ]
    )
    candidates = []
    for g in footprints:
        x, z = g.centroid.coords[0]
        for i in range(-60, 61, 6):
            for k in range(-42, 43, 6):
                candidates.append((round(x) + i, round(z) + k))
    move_fixtures(pack, data, clear, protected, candidates, "East buildings and dining lanes")
    print("Campus east and centre:", len(footprints), "matched volumes")
