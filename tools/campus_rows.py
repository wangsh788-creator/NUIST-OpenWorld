"""Street elevations worked from the school plan, entrance data and campus photos.

All coordinates run along the original wall with positive v looking out
through the doorway. Preserve the F position in TeachingPlan and CommonsSites.
"""

from math import cos, sin, dist, atan2, radians, pi
from random import Random

from shapely.geometry import Polygon, box
from shapely.ops import unary_union
from shapely.geometry.polygon import orient

from survey_frame import Frame, contact, contour, move_fixtures
from geometry import xz

LECTURE = "862952688"
OFFICE = "862959351"
OLD = "1308936469"
NEW = "862959361"
STAFF = "862952698"
RESIDENCES = ("862952685", "862952686", "1114843834", "1316148869")
BLUE_ROOF = "1424986306"
REPLACES = {
    LECTURE: 7.84,
    OFFICE: 7.84,
    OLD: 10.42,
    NEW: 12.64,
    STAFF: 9.62,
    **{i: 19.56 for i in RESIDENCES if i != RESIDENCES[1]},
    BLUE_ROOF: 7.84,
}

IVORY = 0xEAE6DC
BUFF = 0xC6B6A1
ASH = 0x627179
BRICK = 0x9A493E
INK = 0x1B384F
GLASS = (0x577893, 0x446884, 0x345574, 0x50758C, 0x7292AA)


def _frame(shape, code):
    if code == LECTURE:
        a = -radians(10.45)
        return (*xz(-1971.59, 267.4325, a, 0, 14.207 / 2), a)
    if code == BLUE_ROOF:
        return (*shape.centroid.coords[0], -0.1347)
    q = list(orient(shape, sign=1.0).exterior.coords)
    left, right = max(zip(q, q[1:]), key=lambda seg: dist(*seg) * (1.1 if seg[1][0] < seg[0][0] else 1))
    return (
        (left[0] + right[0]) / 2,
        (left[1] + right[1]) / 2,
        atan2(right[1] - left[1], right[0] - left[0]) + pi,
    )


def _span(code):
    # The left-hand doors of the auditorium are the interactable ones.
    return (-9.22, 4.17) if code == LECTURE else (0, 5.65 if code == OFFICE else 8.0)


def plaque(code, shape, name, sign):
    x, z, a = _frame(shape, code)
    u, w = _span(code)
    xx, zz = xz(x, z, a, u, 0.67)
    sign(name, xx, 4.71, zz, w, 1.03, a)


def _threshold(g, key):
    u, w = _span(key)
    f = g.wing(u, 0)

    # The saved break sites refer to the plinth, doors, canopy, three
    # uprights, handles and plaque in this order. Preserve the old yaw and
    # five-decimal corners so that a replay hits the identical surface.
    def trim(outline, low, high):
        corners = [[round(x, 5), round(z, 5)] for x, z in list(outline.exterior.coords)[:-1]]
        f.physical.append([corners, high, low])

    def fitting(x, z, dx, dz, lo, hi, col, kind="solid"):
        f.box(x, z, dx, dz, lo, hi, col, kind)
        trim(f.rect(x, z, dx, dz, -pi), lo, hi)

    base = g.footprints[0].buffer(0.11, join_style="mitre")
    trim(base, -0.1, 1.03)
    g.batch().walls(base, -0.1, 1.03, 0x969696)
    g.batch().floor(base.difference(g.footprints[0]), 1.03, 0xCEC7B5, 3.2)
    fitting(0, 0.22, w, 0.4, -0.1, 3.735, INK)
    fitting(0, 1.04, w + 0.82, 2.4, 3.795, 4.125, 0xCDCDC1)
    for side in (1, 0, -1):
        fitting(side * w * 0.45, 0.48, 0.49 if side else 0.16, 0.33, -0.1, 3.74, BUFF if side else 0x7794A4)
    for side in (1, -1):
        fitting(side * 0.23, 0.52, 0.079, 0.08, 0.99, 2.09, 0xE3BC76, "metal")
        if key in RESIDENCES:
            # Keep the original steel door leaves distinct from the glazed stairwell.
            f.box(side * w * 0.22, 0.448, w * 0.403 - 0.14, 0.058, 0.14, 3.695, 0x3F596D, "metal")
            f.box(side * w * 0.22, 0.484, 0.073, 0.047, 0.13, 3.702, 0x7A8B99, "metal")
            f.box(side * w * 0.22, 0.479, w * 0.403 - 0.14, 0.041, 2.94, 3.62, 0x2B414E, "metal")
            for j in range(7):
                y = 2.97 + 0.089 * j
                f.box(side * w * 0.22, 0.511, w * 0.39, 0.049, y, y + 0.022, 0x7F8E99, "metal")
            for j in (0.69, 1.31, 1.94, 2.56):
                f.box(side * w * 0.22, 0.481, w * 0.403 - 0.14, 0.018, j, j + 0.026, 0x34495B, "metal")
        else:
            f.pane(side * w * 0.22, 0.421, w * 0.403 - 0.14, 0.14, 3.695, 0x2E5876, bars=1, metal=0x819299)
        f.box(side * (w * 0.45), 0.651, 0.113, 0.04, 2.33, 2.84, 0xF9E6AD)
    fitting(0, 0.5, w + 0.5, 0.3, 4.095, 5.345, INK)
    f.box(0, 2.25, w + 0.93, 0.085, 3.91, 4.09, ASH, "metal")
    f.slab(0, 1.7, w + 1.0, 3.41, 0.079, 0xC9C6BB)


def _shell(g, outline, h, color, roof=0xC4C9CA):
    g.footprints.append(outline)
    g.physical.append(contact(outline, -0.11, h))
    b = g.batch()
    b.walls(outline, -0.11, h, color)
    b.floor(outline, h, roof, 4.28)
    edge = outline.buffer(0.045, join_style="mitre")
    inside = outline.buffer(-0.25, join_style="mitre")
    b.walls(edge, h - 0.22, h + 0.13, IVORY)
    b.walls(inside, h - 0.01, h + 0.13, ASH)
    b.floor(edge.difference(inside), h + 0.13, IVORY, 4.0)
    b.walls(outline.buffer(0.036, join_style="mitre"), -0.1, 0.41, ASH)


def _faces(g, shape):
    path = list(orient(shape, sign=1.0).exterior.coords)
    for p, q in zip(path, path[1:]):
        length = dist(p, q)
        yaw = atan2(q[1] - p[1], q[0] - p[0]) + pi
        mid = ((q[0] + p[0]) / 2, (q[1] + p[1]) / 2)
        x, z = xz(0.0, 0.0, -g.yaw, mid[0] - g.x, mid[1] - g.z)
        yield g.wing(x, z, yaw - g.yaw), length, abs(z) < 0.12 and cos(yaw - g.yaw) > 0.992


def _hip(g, w, d, height, rise, color):
    e = w * 0.5 + 0.43
    a, b = -d - 0.44, 0.44
    p = (-e, a, height), (e, a, height), (e, b, height), (-e, b, height)
    l = (-e + d * 0.46, -d * 0.5, height + rise)
    r = (e - d * 0.46, -d * 0.5, height + rise)
    for t in ((*p[:2], r, l), (*p[2:], l, r)):
        g.quad(*reversed(t), color)
    for i, j, ridge in [(1, 2, r), (3, 0, l)]:
        g.batch().tri(g.pos(*p[j]), g.pos(*p[i]), g.pos(*ridge), color)
        g.line(p[i], ridge, 0.071, 0x59464B)
        g.line(p[j], ridge, 0.071, 0x59464B)
    g.line(l, r, 0.104, 0x625256)
    for side in (-1, 1):
        g.box(side * (e - 0.42), -d / 2, 0.31, d + 0.77, height - 0.2, height + 0.027, IVORY)
    for x in (-w * 0.27, w * 0.21):
        g.box(x, -d * 0.54, 1.17, 1.05, height + 0.14, height + rise + 0.43, BUFF)
        g.box(x, -d * 0.54, 1.33, 1.15, height + rise + 0.43, height + rise + 0.61, ASH)


def _dorm(g, key, shape, h):
    residence = key == RESIDENCES[-1]
    index = RESIDENCES.index(key)
    color = (0xDBD0BC, 0xDCCEBB, 0xF6F3E9, BRICK)[index]
    floors = 5 if residence else 6
    _shell(g, shape, h, color)
    rng = Random(int(key))
    for face, w, front in _faces(g, shape):
        if w < 6:
            continue
        top = w > 37
        count = max(1, round(w / 3.36)) if top else 1
        bay = w / count
        for j in range(count):
            x = -w / 2 + bay * (j + 0.5)
            entry = front and abs(x) < 5.29
            if top and j % 3 == 0 and not entry:
                face.box(
                    x - bay * 0.48, 0.068, 0.216, 0.18, 0.4, h - 0.12, 0xA04739 if residence else 0xFBF7EE
                )
            for k in range(floors):
                y = k * h / floors
                if entry and k < 2:
                    continue
                base = y + (0.93 if residence or not top else 0.69)
                pane = min(bay * 0.64, 2.12) if top else 1.18
                face.pane(
                    x,
                    0.047,
                    pane,
                    base,
                    y + h / floors - 0.53,
                    rng.choice(GLASS),
                    bars=1,
                    metal=0xB8C4C7,
                    deep=front,
                )
                if top and not residence and k > 0 and j % 3 == 1 and not entry:
                    face.box(x, 0.26, pane + 0.36, 0.54, base - 0.16, base - 0.05, 0xC7C2BA)
                    face.box(x, 0.48, pane + 0.29, 0.064, base + 0.48, base + 0.56, 0x465566, "metal")
                    for u in (-0.4, 0, 0.4):
                        face.box(
                            x + u * pane, 0.478, 0.032, 0.047, base - 0.086, base + 0.525, 0x445563, "metal"
                        )
        if top:
            face.box(0, 0.083, w, 0.2, h - 0.48, h - 0.18, IVORY)
            if residence:
                face.box(0, 0.077, w, 0.17, 3.60, 3.85, 0x773B37)
            else:
                for i in range(1, floors):
                    y = i * h / floors
                    face.box(0, 0.055, w, 0.131, y - 0.12, y + 0.082, 0xE9E7DD)
    _threshold(g, key)
    for side in (-1, 1):
        g.box(4.43 * side, 0.36, 0.48, 0.88, 0.01, h - 0.2, 0xA45442 if residence else IVORY, block=True)
        g.pane(side * 2.05, 0.2, 3.79, 5.46, h - 0.45, 0x396483, bars=3, metal=ASH)
    for k in range(2, floors):
        y = k * h / floors
        g.box(0, 0.229, 8.41, 0.16, y - 0.1, y + 0.095, 0xB1B9B8)
    if residence:
        g.box(0, -9, 8.37, 18.77, h, h + 2.28, 0xB7B7B2)
        g.box(0, -9, 9.01, 19.21, h + 2.28, h + 2.58, ASH)
        g.box(-29, -16, 4.35, 2.7, h, h + 2.91, ASH)
        for x in (-21, 18):
            g.box(x, -11.8, 14.36, 2.82, h + 0.16, h + 0.36, 0x4A687F)
            for m in range(8):
                g.box(x + (m - 3.5) * 1.8, -11.8, 0.043, 2.82, h + 0.36, h + 0.4, 0xCFD9D9)
    else:
        _hip(
            g,
            (59.0, 80.3, 86.8)[index],
            (18.93, 21.22, 17.91)[index],
            h + 0.11,
            3.48,
            (0x78655B, 0x725951, 0x884343)[index],
        )
    return shape


def _lecture(g, key, shape, h):
    _shell(g, shape, h, IVORY, 0x919CA2)
    for f, w, front in _faces(g, shape):
        count = 7 if w > 20 else 4
        bay = (w - 1.0) / count
        for j in range(count):
            u = bay * (j - (count - 1) * 0.5)
            if front and u < -6.8:
                continue
            f.pane(u, 0.018, bay - 0.73, 1.27, 3.41, GLASS[(j + 1) % 4], deep=True)
            f.pane(u, 0.018, bay - 0.73, 4.62, 7.01, GLASS[j % 4], deep=True)
            f.box(u, 0.26, bay - 0.46, 0.6, 3.41, 3.56, IVORY)
            f.box(u, 0.26, bay - 0.46, 0.6, 7.01, 7.16, IVORY)
        f.box(0, 0.03, w + 0.83, 0.85, 7.32, 7.56, IVORY)
        f.box(0, 0.15, w + 0.82, 0.66, 7.22, 7.32, 0x708299)
    _threshold(g, key)
    g.box(-9.17, 0.026, 5.0, 0.12, 0.0, h, 0xDFD8C7)
    for side in (-1, 1):
        g.box(-9.17 + side * 2.41, 0.13, 0.21, 0.34, 0.14, h + 0.37, IVORY, block=True)
    g.box(-9.17, -1.2, 5.22, 3.12, h, h + 0.43, IVORY)
    for x in (-3.3, 2.1, 7.5):
        g.box(x, -6.7, 2.3, 7.25, h, h + 0.22, 0x647B85)
        for z in range(6):
            g.box(x, z * 1.15 - 9.6, 2.34, 0.071, h + 0.19, h + 0.29, IVORY)
    g.pin("南阶教室", -9.22, 1.24)
    return shape


def _office(g, key, shape, h):
    _shell(g, shape, h, 0xEDE9DE, 0x828A90)
    for f, w, front in _faces(g, shape):
        if w < 4.3:
            continue
        count = max(1, int(w / 2.7))
        bay = w / count
        f.box(0, 0.03, w + 0.24, 0.34, 3.55, 3.92, IVORY)
        f.box(0, 0.037, w + 0.64, 0.61, h - 0.56, h - 0.19, 0x67747F)
        for j in range(count):
            u = bay * (j - (count - 1) * 0.5)
            if front and abs(u) < 3.24:
                continue
            f.pane(u, 0.027, 1.55, 1.07, 3.04, GLASS[j % 4], deep=True)
            f.pane(u, 0.027, 1.55, 4.92, 6.94, GLASS[(j + 2) % 4], deep=True)
    g.box(0, 0.022, 17.1, 0.089, 0, 3.54, 0xB57B5A)
    _threshold(g, key)
    g.box(-0.36, 0.62, 16.62, 1.34, 3.67, 3.92, 0xD5D1C8, block=True)
    g.pane(0, 0.04, 3.4, 5.51, 7.08, 0x416482, bars=3)
    for side in (-1, 1):
        g.box(5.89 * side, 1.28, 5.32, 0.19, 3.84, 4.57, IVORY)
        g.box(5.89 * side, 1.28, 5.32, 0.11, 4.75, 4.84, ASH)
        for j in range(6):
            g.box(side * (3.32 + j), 1.27, 0.046, 0.049, 4.47, 4.76, ASH, "metal")
    # Concrete return stair and a shallow upper landing on the west gable.
    left = -7.75
    for i in range(1, 24):
        level = i * 3.92 / 23
        z = 10.32 - 0.336 * (i - 0.5)
        g.box(left, z, 1.93, 0.337, 0.036, level, 0xCCC9BD)
        g.data["steps"].append([contour(g.rect(left, z, 1.93, 0.338)), round(level, 4)])
    g.box(left, 1.32, 1.93, 2.64, 3.62, 3.92, IVORY)
    g.data["steps"].append([contour(g.rect(left, 1.32, 1.93, 2.64)), 3.92])
    g.pane(left, 0.047, 1.55, 3.953, 6.37, INK)
    for dx in (-0.923, 0.923):
        u = left + dx
        g.line((u, 2.61, 4.98), (u, 10.32, 1.06), 0.048, ASH)
        g.line((u, 2.61, 4.44), (u, 10.32, 0.52), 0.024, ASH)
        for i in range(12):
            v = 10.32 - 0.672 * (i + 0.5)
            y = (i + 0.5) * 3.92 / 11.5
            g.line((u, v, y - 0.13), (u, v, y + 1.07), 0.025, ASH)
        g.barrier(u, 6.47, 0.084, 7.75, 0.0, 4.94)
    g.line((left - 0.923, 0.11, 4.98), (left - 0.923, 2.61, 4.98), 0.048, ASH)
    return shape


def _blue_roof(g, shape, h):
    # The small west-bank auxiliary has no independent name on the map.
    _shell(g, shape, h, IVORY, 0x4481A9)
    for f, w, front in _faces(g, shape):
        bays = int(w / 3.5)
        for i in range(bays):
            u = (i - (bays - 1) * 0.5) * w / bays
            entrance = cos(f.yaw - g.yaw) > 0.95 and abs(u) < 1.0
            f.pane(u, 0.05, 2.42, 0.19 if entrance else 1.19, 3.33, GLASS[i % 4], deep=True)
            f.pane(u, 0.05, 2.42, 4.93, 7.23, GLASS[(i + 1) % 4], deep=True)
        for side in (-1, 1):
            f.box(side * (w / 2 - 0.21), 0.07, 0.42, 0.29, 0.06, h, 0xCAD7E2, block=True)
        f.box(0, 0.041, w + 0.16, 0.3, 3.75, 3.99, 0x7C99A9)
    for k in range(-10, 11):
        g.box(0, k * 1.1, 17.95, 0.066, h, h + 0.12, 0x87AEBC, "metal")
    g.box(0, 13.26, 5.41, 2.15, 3.64, 3.82, 0x5783A0, block=True)


def _old_hall(g, key, h):
    # Masonry piers divide two continuous rows curving back into the facade.
    arc = [(x, -2.24 * (1 - (x / 18) ** 2)) for x in range(-18, 19, 3)]
    shape = g.polygon(
        [
            (-35.97, 0),
            *arc,
            (35.96, 0),
            (37.5, -10.38),
            (35.42, -26.86),
            (16.85, -34.0),
            (-7.27, -35.0),
            (-39.71, -31.66),
        ]
    )
    _shell(g, shape, h, BRICK)
    for f, w, front in _faces(g, shape):
        if w < 1.5:
            continue
        count = max(1, round(w / 4.55))
        bay = w / count
        f.box(0, 0.045, w + 0.04, 0.29, h - 0.73, h - 0.38, 0xF1E5D8)
        for j in range(count):
            u = (j - (count - 1) / 2) * bay
            f.pane(u, 0.073, bay - 0.59, 0.92, 4.16, GLASS[j % 4], bars=2, deep=True)
            f.box(u, 0.087, bay - 0.44, 0.24, 4.16, 6.42, 0xD3D5CE)
            f.pane(u, 0.073, bay - 0.59, 6.45, h - 0.89, GLASS[(j + 1) % 4], bars=2, deep=True)
            f.box(u - bay * 0.5, 0.11, 0.46, 0.36, 0.04, h - 0.62, 0xA44837)
    g.box(0, -1.1, 8.35, 2.74, 5.33, 5.63, IVORY)
    _threshold(g, key)
    g.mass(0, -1.42, 8.12, 2.84, 0, 5.33, BRICK)
    for x in (-15.7, 15.7):
        g.box(x, -12.42, 1.98, 2.01, h, h + 1.81, BRICK)
        g.box(x, -12.42, 2.18, 2.13, h + 1.81, h + 2.14, IVORY)
        g.box(x, -7.4, 0.192, 12.54, h, h + 0.192, 0xF8F1E7)
    g.box(-1.03, -22.8, 22.6, 17.72, h, h + 0.45, 0x71A9C8)
    for u in range(-11, 10, 2):
        g.box(u, -22.8, 0.078, 17.72, h + 0.45, h + 0.54, 0xC3D3DD)
    for side in (-1, 1):
        u = 22.3 * side
        g.box(u, -19.0, 18.12, 10.02, h, h + 1.32, BRICK)
        g.box(u, -19.0, 18.45, 10.31, h + 1.32, h + 1.55, 0xE1E4E0)
        for j in range(5):
            g.pane(u + (j - 2) * 3.4, -13.91, 2.33, h + 0.21, h + 1.1, INK, bars=1, split=False)
    return shape


def _new_hall(g, key, h):
    # A rounded east end, long glazed gallery and two white stair ends.
    nose = [(37.9 + 8.1 * cos(pi / 2 - j * 0.209), -8.1 + 8.1 * sin(pi / 2 - j * 0.209)) for j in range(14)]
    shape = g.polygon([(-39.11, 0), *nose, (-24.24, -41.19)])
    _shell(g, shape, h, IVORY, 0xD3D8D8)
    for f, w, front in _faces(g, shape):
        radius = w < 2
        count = max(1, round(w / 4.16))
        bay = w / count
        for k in range(3):
            y = h / 3 * k
            if radius:
                f.box(0, 0.057, w + 0.11, 0.184, y + 0.42, y + 3.85, 0x37618B)
                f.box(-w * 0.49, 0.161, 0.064, 0.094, y + 0.37, y + 3.9, 0xA6C3D9, "metal")
                f.box(0, 0.151, w + 0.16, 0.081, y + 2.74, y + 2.83, 0x678DA7, "metal")
            else:
                for j in range(count):
                    u = (j - (count - 1) * 0.5) * bay
                    if front and abs(u) < 5.14 and k == 0:
                        continue
                    wide = front and abs(u) < 19.0
                    col = 0x3671A3 if wide else GLASS[(k + j) % len(GLASS)]
                    f.pane(
                        u,
                        0.044,
                        bay - (0.15 if wide else 0.89),
                        y + (0.59 if wide else 0.94),
                        y + 3.68,
                        col,
                        bars=2,
                        deep=True,
                    )
                    if wide:
                        f.box(u - bay / 2, 0.1, 0.215, 0.23, y + 0.1, y + 3.88, IVORY)
        f.box(0, 0.04, w + 0.14, 0.39, h - 0.35, h + 0.24, 0xF6F3ED)
        f.box(0, 0.049, w + 0.04, 0.22, 0.16, 0.68, 0xAFAE9F)
        if not front and not radius:
            for side in (-1, 1):
                f.box(side * (w * 0.227), 0.19, 1.33, 0.45, 0.11, h - 0.47, 0xCB9B65)
    _threshold(g, key)
    g.box(-15, -19, 8.37, 12.94, h, h + 1.65, 0xD5CBBB)
    g.box(-15, -19, 8.91, 13.28, h + 1.65, h + 1.92, IVORY)
    for k in range(3):
        g.box(1 + 6 * k, -8, 3.67, 6.91, h, h + 0.395, 0x7993A5)
        for j in range(-3, 4):
            g.box(1 + 6 * k, -8 + j, 3.72, 0.114, h + 0.383, h + 0.43, IVORY)
    return shape


def _staff_hall(g, key, shape, h):
    _shell(g, shape, h, 0xF1F0E9, 0xCECECC)
    for f, w, front in _faces(g, shape):
        count = round(w / 3.65)
        bay = w / count
        for i in range(count):
            u = (i - (count - 1) * 0.5) * bay
            if front and abs(u) < 5.4:
                continue
            for j in range(2):
                y = j * h * 0.5
                f.pane(u, 0.02, bay - 1.03, y + 0.92, y + 3.76, GLASS[(i + j) % 5], deep=True)
                if front or cos(f.yaw - g.yaw) < -0.9:
                    f.box(u, 0.39, bay - 0.29, 0.77, y + 3.84, y + 4.12, 0x364959)
                    for s in (-1, 1):
                        f.box(u + s * (bay * 0.32), 0.29, 0.057, 0.58, y + 3.57, y + 3.88, 0x35434D, "metal")
            if i % 3 == 0:
                f.box(u - bay / 2, 0.095, 0.55, 0.28, 0.01, h + 0.04, 0xE3E0D4)
    g.box(0, -2.34, 9.31, 5.21, 5.31, h + 0.83, IVORY)
    for i in range(-2, 3):
        g.pane(i * 1.59, 0.31, 1.28, 5.79, h - 0.65, 0x4D728C)
    _threshold(g, key)
    g.box(7.6, -26.4, 7.88, 12.1, h, h + 3.18, IVORY)
    g.box(7.6, -26.4, 8.18, 12.4, h + 3.18, h + 3.43, 0xDEDDD5)
    for i in range(-1, 2):
        g.pane(7.6 + 2.17 * i, -20.29, 1.27, h + 0.95, h + 2.49, INK, split=False, bars=0)
    g.box(-13, -12, 13, 4.48, h, h + 1.04, 0xECE8DE)
    return shape


def bake(pack, data, slots):
    root = Frame(pack, data, 0, 0, 0)
    for name, _, points, key, *_ in data["buildings"]:
        if key not in REPLACES:
            continue
        shape = Polygon(points)
        g = root.site(*_frame(shape, key))
        h = REPLACES[key]
        if key == LECTURE:
            shape = _lecture(g, key, shape, h)
        elif key == OFFICE:
            shape = _office(g, key, shape, h)
        elif key == BLUE_ROOF:
            _blue_roof(g, shape, h)
        elif key == OLD:
            shape = _old_hall(g, key, h)
        elif key == NEW:
            shape = _new_hall(g, key, h)
        elif key == STAFF:
            shape = _staff_hall(g, key, shape, h)
        else:
            shape = _dorm(g, key, shape, h)
        if key in RESIDENCES or key in (OLD, NEW, STAFF):
            g.pin(name, 0, 2.65, kind="commons" if key in RESIDENCES else "building")
        g.register(key, name, h, slots[key], plan=shape)

    near = root.path("access-lecture", [(-1979.144, 277.31), (-1976.79, 282.78), (-1976.27, 292.08)], 2.42)
    far = root.path("access-mingyuan", [(-1920.0, 63.43), (-1918.67, 75.45), (-1893.21, 75.45)], 2.4)
    for walk in (near, far):
        root.batch("slabs").floor(walk.buffer(0.17).difference(walk), 0.08, 0x9E9F99, 4.3)

    # Keep a gap in the roadside canopy on the axis of each nameplate.
    clear = unary_union([box(-1982.4, 280.3, -1967.2, 286.2), box(-1918.3, 65.5, -1910.5, 69.5)])
    verges = [(-1986.0, 284.0), (-1971.0, 254.0), (-1904.0, 69.0), (-1935.0, 68.0), (-1961.0, 253.0)]
    move_fixtures(pack, data, clear, clear.buffer(1.48), verges, "South classroom doors")
