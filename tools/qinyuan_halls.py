"""Qinyuan courts. Model coordinates are metres, x east and z south.

Campus photographs show pale curved window bands, paired condenser stacks and
a single-storey, round-front common entrance at 36/37. The same type at 33/34
is based on the resident's description. The roof profiles, setbacks, door
widths and landscaping are estimates fitted to the original street geometry.
No image, identifying detail or new material is loaded at runtime.
"""

from math import atan2, cos, hypot, pi, sin
from shapely.geometry import LineString, Point, Polygon
from shapely.geometry.polygon import orient
from geometry import tint
import facade_design as style
from street_detail import Face

# 31, 32, 33, 35, 40 already have enclosed north windows in aerials 37/39.
# 40 uses central air. Do not add condensers or infer the shape of the rest
# of the residence area from a single view of two adjacent buildings.
NORTH = {"1316148867", "1316148866", "1316148865", "862959356", "1316148868"}
PAIRED = {"1316148865", "862959355", "862959357", "862959358"}
# [first building, distance west along its approach, offset toward second,
#  half width of the glazed vestibule, half width of the open front doors].
COURTS = ((33, 14.80, 2.36, 4.08, 1.73), (36, 14.60, 1.78, 3.46, 1.56))
SHELL = 0xE1E7E5
BRUSHED = 0xA3ADAF
INK = 0x252F38
STONE = 0x52616B
TRIM = 0x7D8789
# Coordinates of stock dorm atlas sunroom mullions. Join facets exactly at
# window posts so the glass in each individual sash stays planar.
POSTS = (0, 134, 252, 370, 504)


def walls(i, f, width, front):
    import survey_sites

    if i in survey_sites.EAST:
        return front and f.c > 0.76 and width > 32.0
    return (
        (i in NORTH and f.c < -0.76 and not front) or (i in PAIRED and abs(f.c) > 0.76)
    ) and width > 12.0


def layout(width, front):
    """Long elevation segments. Plain wall on either side of the door tower."""
    half = width / 2
    zones = []
    if front and width >= 32:
        zones.extend(((-half, -4.69), (4.69, half)))
    else:
        zones.append((-half, half))
    for a, b in zones:
        count = max(1, round((b - a) / 7.36))
        pitch = (b - a) / count
        gap = min(2.10, pitch * 0.29)
        for j in range(count):
            yield a + (j + 0.5) * pitch, pitch - gap, pitch


def arc(width):
    depth = min(0.75, width * 0.14)
    for k in range(9):
        f = (k // 4 + POSTS[k % 4] / 504) * 0.5
        yield (f - 0.5) * width, depth * (1 - (2 * f - 1) ** 2)


def _door_stack(f, n, h):
    """Leave both the original 8 m portal and its 5.3 m sign clear."""
    for level in range(n):
        y = h * level - 0.12
        f.mesh("office").quad(
            f.p(-4.69, 0, y),
            f.p(4.69, 0, y),
            f.p(4.69, 0, y + h),
            f.p(-4.69, 0, y + h),
            0xEAF4F7,
            style.uv(style.tile(style.TILE)),
        )
        if level >= 2:
            for sign in (-1, 1):
                f.panel(1.0 * sign, 0.018, y + 0.74, 1.85, 1.96, 0x33444D, upper=0x7E9397)
                f.panel(1.0 * sign, 0.033, y + 2.25, 1.86, 0.062, 0xD6DFDD)
                f.panel(0.78 * sign, 0.037, y + 0.72, 0.056, 1.99, 0xD6DFDD)
            f.box(0, 0.033, y + 0.64, 4.09, 0.21, 0.105, 0xC3CAC9)
    for sign in (-1, 1):
        f.box(2.04 * sign, 0.025, 2 * h - 0.085, 0.156, 0.21, (n - 2) * h - 0.31, SHELL)


def _pane(f, x, d, dx, dd, y, h, k, seed, lamps):
    """Seat a real sash between the two uprights on a facet of the bow."""
    width = hypot(dx, dd)
    u0, u1 = POSTS[k % 4 : k % 4 + 2]
    left = width * (16 + 118 * (k % 4) + 11 - u0) / (u1 - u0)
    w = 96 * width / (u1 - u0)
    g = f.at(x, d, -atan2(dd, dx))
    mid = left + w / 2
    sill = y + h * (1 - 305 / 504)
    high = h * (305 - 111) / 504
    if seed % 17 == 0:
        # A few vent windows hinge outward. In elevation this only changes
        # the reflection. At the courtyard entrance the open return is visible.
        a = mid - w / 2
        b = mid + w / 2
        p = ((a, 0.222, sill), (b, 0.222, sill), (b, 0.024, sill + high), (a, 0.024, sill + high))
        g.quad(*p, 0x49616C, "glass")
        g.box(mid, 0.22, sill - 0.035, w + 0.07, 0.041, 0.074, BRUSHED)
        for u in (a, b):
            g.mesh("metal").rod(
                g.p(u, 0.22, sill), g.p(u, 0.028, sill + high), 0.024, 0xB4BCB8, sides=4, cap=False
            )
    elif seed % 11 < 7:
        # InstallWindows in the game selects only some of these quads.
        # No permanent yellow rectangles painted onto the daytime facade.
        lamps.append((g, mid, sill, w, high, seed))


def curved(f, width, n, h, seed, front, split_units, lamps, appliance):
    """Six-storey closed bay assemblies, steel skirting and paired machines."""
    dorm = f.mesh("dorm")
    solid = f.mesh("solid")
    ul, vb, ur, _, _, vt, _, _ = style.uv(style.tile(7))
    soffit = h - 0.12
    height = n * h - 0.12
    groups = units = 0
    if front:
        _door_stack(f, n, h)
    for j, (cx, w, pitch) in enumerate(layout(width, front)):
        groups += 1
        top = height - 0.027
        gap = (pitch - w) * 0.5
        # A shaded service recess links the ends of two curved bands.
        for s in (-1, 1):
            sx = cx + s * (pitch + w) * 0.25
            l, r = sx - gap / 2, sx + gap / 2
            for level in range(n):
                y = h * level - 0.12
                lower = 0x9FACAD if level == 0 else 0xE6EFF0
                f.mesh("office").quad(
                    f.p(l, 0, y),
                    f.p(r, 0, y),
                    f.p(r, 0, y + h),
                    f.p(l, 0, y + h),
                    0xE6F1F3,
                    style.uv(style.tile(style.TILE)),
                    shade=(lower, lower, 0xF8FDFF, 0xF8FDFF),
                )
            if s == -1:
                f.box(l + 0.043, 0.032, 1.04, 0.087, 0.124, top - 1.18, 0xB6BFBB)
            if split_units:
                scale = min(1.0, (gap - 0.144) / 0.88)
                for level in range(1, n):
                    # Maintain a gap for the vertical pipe between the units.
                    appliance(f, sx - s * 0.047, level * h + 0.292, scale)
                    units += 1
            else:
                for level in range(1, n):
                    f.panel(sx, 0.023, level * h + 0.98, gap * 0.58, 1.43, 0x49616A, upper=0x899A9D)
                    f.panel(sx, 0.035, level * h + 2.06, gap * 0.6, 0.058, SHELL)
        # Straight ground floor behind vertical grilles. All geometry here
        # stays inside the 110 mm stone skirt. The upper floor bows above it.
        for s in (-1, 1):
            x = cx + s * w * 0.25
            dorm.quad(
                f.p(x - w * 0.25, 0, -0.12),
                f.p(x + w * 0.25, 0, -0.12),
                f.p(x + w * 0.25, 0, soffit),
                f.p(x - w * 0.25, 0, soffit),
                0xABBABE,
                style.uv(style.tile(7)),
            )
        for k in range(25):
            f.panel(
                cx - w * 0.5 + (k + 0.5) * w / 25,
                0.062,
                1.060,
                0.033,
                soffit - 1.15,
                0x555F61,
                upper=0x8D9590,
            )
        f.panel(cx, 0.075, 2.18, w, 0.065, 0x707C7B)
        profile = list(arc(w))
        for k, ((x, a), (x1, b)) in enumerate(zip(profile, profile[1:])):
            l, r = cx + x, cx + x1
            u0, u1 = POSTS[k % 4 : k % 4 + 2]
            u = ul + (ur - ul) * u0 / 504.0
            t = ul + (ur - ul) * u1 / 504.0
            for level in range(1, n):
                y = level * h - 0.12
                code = seed + j * 43 + level * 29 + k * 101
                col = (0xF6FFFF, 0xEAF5FC, 0xF2FCFF, 0xEEFBFC)[(seed + level + j) % 4]
                low = tint(col, 0.946)
                dorm.quad(
                    f.p(l, a, y),
                    f.p(r, b, y),
                    f.p(r, b, y + h),
                    f.p(l, a, y + h),
                    col,
                    (u, vb, t, vb, t, vt, u, vt),
                    shade=(low, low, col, col),
                )
                _pane(f, l, a, r - l, b - a, y, h, k, code, lamps)
                # Thin projected sill and its shadow above the pale spandrel.
                y += h * 0.331
                f.quad(
                    (l, a + 0.052, y),
                    (r, b + 0.052, y),
                    (r, b + 0.052, y + 0.085),
                    (l, a + 0.052, y + 0.085),
                    0x838F92,
                    shade=(0x77868A, 0x77868A, 0xD4DDDC, 0xD4DDDC),
                )
            for y, down, col in ((soffit, True, 0x7C898D), (height, False, 0xC4CECE)):
                points = [f.p(l, a, y), f.p(r, b, y)]
                if b > 0.0001:
                    points.append(f.p(r, 0, y))
                if a > 0.0001:
                    points.append(f.p(l, 0, y))
                if down:
                    points.reverse()
                if len(points) == 3:
                    solid.tri(*points, col)
                else:
                    solid.quad(*points, col)
            f.quad(
                (l, a + 0.042, height - 0.15),
                (r, b + 0.042, height - 0.15),
                (r, b + 0.042, height + 0.055),
                (l, a + 0.042, height + 0.055),
                SHELL,
            )
            f.quad(
                (l, a + 0.034, soffit),
                (r, b + 0.034, soffit),
                (r, b + 0.034, soffit + 0.18),
                (l, a + 0.034, soffit + 0.18),
                0xA9B6B7,
            )
    return groups * 2, units


def gable(f, w, h, n):
    """Pale solid end with one reveal per floor and a folded double eave."""
    mat = f.mesh("office")
    for level in range(n):
        y = h * level - 0.12
        m = max(2, round(w / 5.2))
        for j in range(m):
            a = (j / m - 0.5) * w
            b = ((j + 1) / m - 0.5) * w
            col = 0xE7F1F0 if level else 0xA8B2B1
            mat.quad(
                f.p(a, 0, y),
                f.p(b, 0, y),
                f.p(b, 0, y + h),
                f.p(a, 0, y + h),
                col,
                style.uv(style.tile(style.TILE)),
            )
        if level:
            f.panel(0, 0.011, y, w, 0.042, 0x839191)
            f.panel(0, 0.012, y + 0.042, w, 0.033, 0xF0F1EA)
    for side in (-1, 1):
        f.panel(side * (w * 0.5 - 0.14), 0.016, 1.05, 0.11, h * n - 1.48, 0xB4C1C3)
    top = h * n - 0.12
    f.box(0, 0.113, top - 0.33, w + 0.14, 0.44, 0.161, 0xAAB8B8)
    f.box(0, 0.124, top + 0.01, w + 0.29, 0.58, 0.125, 0xE6EAE4)


def dormer(f, w, top, front):
    """Small gabled roof light and thin rails along the dark tiled roof."""
    if w < 43:
        return
    h = top + 0.64
    co = f.at(-0.04 * w if front else 0.04 * w, -1.14)
    for s in (-1, 1):
        side = co.at(s * 1.94, 0, s * pi / 2)
        side.panel(2.58 * s, 0, h - 0.04, 5.16, 1.70, 0x60666B)
        co.panel(0.682 * s, 0.013, h + 0.38, 0.96, 1.025, 0x3E515A, upper=0x708894)
        for j in range(6):
            co.panel(0.682 * s, 0.051, h + 0.405 + j * 0.162, 0.93, 0.065, 0x617176)
        co.box(1.78 * s, 0.033, h, 0.217, 0.146, 1.646, 0xE0E6E2)
    co.panel(0, 0, h - 0.02, 3.88, 1.72, 0xE0E4DE)
    co.mesh("solid").tri(co.p(-1.94, 0, h + 1.7), co.p(1.94, 0, h + 1.7), co.p(0, 0, h + 2.58), SHELL)
    for left, right, a, b in ((-2.2, 0, 1.705, 2.679), (0, 2.2, 2.679, 1.705)):
        co.quad(
            (left, 0.209, h + a),
            (right, 0.209, h + b),
            (right, -5.17, h + b),
            (left, -5.17, h + a),
            0x404753,
        )
        co.quad(
            (left, 0.209, h + a - 0.174),
            (right, 0.209, h + b - 0.174),
            (right, 0.209, h + b),
            (left, 0.209, h + a),
            0xCDD4D1,
        )
        co.quad(
            (right, 0.209, h + b - 0.174),
            (left, 0.209, h + a - 0.174),
            (left, 0, h + a - 0.174),
            (right, 0, h + b - 0.174),
            0x818888,
        )
    for s in (-1, 1):
        lo, hi = sorted((s * (w * 0.5 - 0.54), 2.51 * s))
        f.box((lo + hi) / 2, -0.28, h + 0.292, hi - lo, 0.019, 0.022, 0x6A7274)
        count = max(1, round((hi - lo) / 3.3))
        for j in range(count + 1):
            f.panel(lo + j * (hi - lo) / count, -0.28, h - 0.035, 0.024, 0.35, 0x5C6363)


def _vertices(f, points):
    return [[round(x, 5), round(z, 5)] for x, _, z in (f.p(a, d, 0) for a, d in points)]


def _collide(data, f, points, top, bottom):
    data.setdefault("siteSolids", []).append([_vertices(f, points), round(top, 4), round(bottom, 4)])


def _block(data, f, l, r, back, front, top, bottom=-0.07):
    _collide(data, f, [(l, back), (r, back), (r, front), (l, front)], top, bottom)


def upper_solids(data, sites):
    # Use the final facade footprint, after street clearance. Avoid expanding
    # the collision skirt at foot level or renumbering legacy breakable walls.
    for name, top, p, i, _ in data["buildings"]:
        if i not in sites:
            continue
        poly = orient(Polygon(p), sign=1)
        points = list(poly.exterior.coords)
        for a, b in zip(points, points[1:]):
            w = hypot(b[0] - a[0], b[1] - a[1])
            f = Face(
                None, (a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5, pi - atan2(b[1] - a[1], b[0] - a[0])
            )
            front = f.c > 0.76
            if not walls(i, f, w, front):
                continue
            bottom = (top + 0.12) / round(top / 3.26) - 0.12
            for cx, width, pitch in layout(w, front):
                outline = [(cx + x, d + 0.04) for x, d in arc(width)]
                outline += [(cx + 0.5 * width, -0.02), (cx - 0.5 * width, -0.02)]
                _collide(data, f, outline, top + 0.055, bottom)


# The passage runs east to west. All x/d below are relative to the centre
# of the curved lintel: x positive towards the second hall, d toward the road.
REAR = -5.54
SAG = 1.30
FLOOR = 0.049
HEIGHT = 3.10
HEAD = 2.40


def _outline(f, l, r, radius):
    coords = [(l, REAR), (r, REAR), (r, -SAG), (radius, -SAG)]
    coords.extend((radius * t / 8.0, -SAG * (t / 8.0) ** 2) for t in range(7, -9, -1))
    coords.append((l, -SAG))
    return _vertices(f, coords)


def _stone(f, l, r, d, y, h, colour=STONE):
    # Each stainless-steel reveal falls at a 600 mm stone panel joint.
    n = max(1, round((r - l) / 0.61))
    if r - l < 0.015:
        return
    for k in range(n):
        a = l + (r - l) * k / n
        b = l + (r - l) * (k + 1) / n
        c = tint(colour, (0.99, 1.06, 0.94, 1.03)[k % 4])
        f.mesh("office").quad(
            f.p(a, d, y),
            f.p(b, d, y),
            f.p(b, d, y + h),
            f.p(a, d, y + h),
            c,
            style.uv(style.tile(style.GRANITE)),
        )
        if k:
            f.panel(a, d + 0.009, y, 0.012, h, INK)
    for k in range(1, round(h / 0.33)):
        f.panel((l + r) / 2, d + 0.010, y + k * 0.33, r - l, 0.010, INK)


def _wing_face(f, d, l, r, data):
    # The inside of each wing has its own darker returns. Translucent panels
    # on both sides of the hall enclose the desk while keeping clear sightlines.
    n = max(1, round((r - l) / 2.94))
    for j in range(n):
        left = l + (r - l) * j / n
        right = l + (r - l) * (j + 1) / n
        w = right - left
        x = 0.5 * (left + right)
        f.box(x, d, 0.021, w, 0.22, 0.83, STONE)
        f.box(x, d, 2.57, w, 0.22, 0.67, STONE)
        f.box(left + 0.114, d, 0.047, 0.228, 0.26, 2.58, STONE)
        f.box(right - 0.103, d, 0.047, 0.206, 0.26, 2.58, STONE)
        _stone(f, left, right, d + 0.121, 0.061, 0.73)
        _stone(f, left, right, d + 0.121, 2.61, 0.59)
        f.box(x, d + 0.025, 0.805, w - 0.34, 0.264, 0.072, TRIM)
        f.box(x, d + 0.025, 2.516, w - 0.34, 0.254, 0.081, TRIM)
        f.panel(x, d, 0.871, w - 0.42, 1.65, 0x708586, "glass")
        f.box(x, d + 0.038, 2.12, w - 0.32, 0.098, 0.060, BRUSHED)
        f.box(x, d + 0.013, 0.866, 0.061, 0.076, 1.70, BRUSHED)
        # A shallow grille return on the outer face of the high windows.
        count = max(3, round((w - 0.47) / 0.132))
        for k in range(count):
            f.panel(x + (w - 0.47) * ((k + 0.5) / count - 0.5), d + 0.092, 0.853, 0.029, 1.72, 0x909E9F)
    _block(data, f, l, r, d - 0.133, d + 0.133, HEIGHT)


def _roof(f, l, r, radius, data):
    points = _outline(f, l, r, radius)
    data.setdefault("siteSolids", []).append([points, 4.08, HEIGHT])
    base = Polygon(points)
    f.mesh("solid").floor(base, 4.06, 0x707A80)
    f.tiletop((l + r) / 2, (REAR - SAG) / 2, HEIGHT, r - l, -REAR - SAG, 0x9FAAA9, down=True)
    # Keep the same central roof line over the front doors. Twenty-four
    # shallow stone panels pick up individual highlights along the curve.
    for j in range(24):
        a = radius * (j / 12.0 - 1.0)
        b = radius * ((j + 1) / 12.0 - 1.0)
        p = -SAG * (a / radius) ** 2
        q = -SAG * (b / radius) ** 2
        angle = -atan2(q - p, b - a)
        w = hypot(b - a, q - p)
        side = f.at((a + b) / 2, (p + q) / 2, angle)
        _stone(side, -w / 2, w / 2, 0, HEIGHT, 0.964, tint(STONE, (1.0, 0.915, 1.07)[j % 3]))
        side.panel(-w / 2, 0.013, HEIGHT, 0.013, 0.966, INK)
        side.box(0, 0.005, HEIGHT - 0.042, w + 0.019, 0.156, 0.081, 0x93A0A2)
        side.box(0, 0.007, 4.036, w + 0.018, 0.167, 0.085, INK)
        points = [f.p(a, -SAG, HEIGHT), f.p(b, -SAG, HEIGHT)]
        if q > -SAG + 0.0001:
            points.append(f.p(b, q, HEIGHT))
        if p > -SAG + 0.0001:
            points.append(f.p(a, p, HEIGHT))
        if len(points) == 3:
            f.mesh("solid").tri(*points, 0xB8C2C0)
        else:
            f.mesh("solid").quad(*points, 0xB8C2C0)
    for a, b in ((l, -radius), (radius, r)):
        _stone(f, a, b, -SAG + 0.14, HEIGHT, 0.964)
        f.box((a + b) / 2, -SAG + 0.041, 4.023, b - a + 0.04, 0.245, 0.091, INK)
        f.box((a + b) / 2, -SAG + 0.041, HEIGHT - 0.033, b - a + 0.04, 0.23, 0.09, TRIM)
    for s in (-1, 1):
        # Close the return between the recessed curve and the wing's stone.
        f.box(s * radius, -SAG + 0.035, HEIGHT - 0.043, 0.082, 0.235, 1.024, 0x495863)
    reverse = f.at(0, REAR, pi)
    _stone(reverse, -r, -l, 0.149, HEIGHT, 0.964)
    reverse.box(-(l + r) / 2, 0.062, 4.03, r - l + 0.04, 0.26, 0.105, INK)
    # Actual soffit seams, recessed perimeter trim, evenly spaced lamps.
    for j in range(1, 4):
        f.tiletop((l + r) / 2, REAR + 1.054 * j, HEIGHT - 0.009, r - l, 0.018, 0x6B7375, down=True)
    for s in (-1, 1):
        f.tiletop(s * radius * 0.91, -2.723, HEIGHT - 0.009, 0.022, 3.99, 0x62696B, down=True)
    for x in (-radius * 0.63, 0, radius * 0.63):
        for d in (-1.08, -3.02, -4.79):
            f.box(x, d, HEIGHT - 0.057, 0.689, 0.269, 0.054, BRUSHED)
            f.box(x, d, HEIGHT - 0.073, 0.571, 0.208, 0.028, 0xFFEDB6, "glow")
    for a, b in ((l, -radius), (radius, r)):
        for k in range(max(1, round((b - a) / 2.2))):
            x = a + (k + 0.5) * (b - a) / max(1, round((b - a) / 2.2))
            f.box(x, -3.332, HEIGHT - 0.042, 0.44, 0.202, 0.037, 0xFFEFD1, "glow")


def _threshold(f, radius, gap, data, first):
    face = -0.562
    for s in (-1, 1):
        x = s * (radius - 0.226)
        f.box(x, face - 0.232, 0.018, 0.481, 0.65, HEIGHT, INK)
        _stone(f, x - 0.242, x + 0.242, face + 0.117, 0.053, HEIGHT - 0.08, 0x45515B)
        f.box(x, face + 0.081, 0.046, 0.512, 0.109, 0.154, TRIM)
        f.box(x, face + 0.077, 2.946, 0.501, 0.103, 0.091, TRIM)
        # Infill between the curved edge and the recessed sliding door.
        x = s * (radius - 0.19)
        f.box(x, (-SAG + face) / 2 - 0.061, 0.039, 0.40, SAG + face + 0.137, HEIGHT - 0.035, STONE)
        _block(data, f, x - 0.198, x + 0.198, -SAG - 0.06, face + 0.11, HEIGHT)
        x = s * (radius - 0.486 + gap) * 0.5
        w = radius - 0.486 - gap
        f.panel(x, face, 0.09, w, HEAD - 0.09, 0x517489, "glass")
        f.box(x, face, 0.062, w, 0.13, 0.087, TRIM)
        f.box(x, face + 0.012, 1.117, w, 0.052, 0.158, 0x9ACED6)
        f.box(x, face + 0.029, 1.064, w, 0.063, 0.032, 0xE5ECEA)
        f.box(x, face + 0.029, 1.293, w, 0.063, 0.023, 0xE5ECEA)
        # Polished vertical reveals and brushed handles on parked leaves.
        for u in (s * gap, s * (radius - 0.495)):
            f.box(u, face, 0.049, 0.068, 0.111, HEAD - 0.014, BRUSHED, "metal")
        f.box(s * (gap + 0.113), face + 0.117, 0.867, 0.039, 0.041, 0.698, BRUSHED, "metal")
        for h in (0.908, 1.511):
            f.box(s * (gap + 0.113), face + 0.060, h, 0.037, 0.129, 0.045, BRUSHED, "metal")
        _block(data, f, x - w / 2 - 0.034, x + w / 2 + 0.034, face - 0.065, face + 0.142, HEAD)
    f.box(0, face, HEAD, radius * 2 - 0.63, 0.186, 0.107, 0xA8B5B8, "metal")
    f.box(0, face, HEIGHT - 0.103, radius * 2 - 0.63, 0.197, 0.10, TRIM)
    f.panel(0, face - 0.01, HEAD + 0.10, radius * 2 - 0.72, HEIGHT - HEAD - 0.19, 0x668897, "glass")
    f.box(0, face, 2.683, 2.52, 0.167, 0.418, 0x83979D)
    for s in (-1, 1):
        f.box(1.236 * s, face, 2.47, 0.039, 0.092, 0.572, BRUSHED, "metal")
    _block(data, f, -radius, radius, face - 0.102, face + 0.099, HEIGHT, HEAD)
    x, y, z = f.p(0, face + 0.101, 2.683)
    data["signs"].append(
        [
            f"沁园{first}、{first + 1}栋",
            round(x, 4),
            y,
            round(z, 4),
            2.44,
            0.383,
            round(-f.angle, 7),
            "qinyuan",
            "",
        ]
    )
    f.box(0, face, 0.048, 2.0 * gap, 0.167, 0.006, BRUSHED)
    f.tiletop(0, face - 0.41, 0.053, 2.0 * gap - 0.15, 0.571, 0x655555)
    for s in (-1, 1):
        x = s * (radius - 0.146)
        f.box(x, REAR + 0.111, 0.041, 0.34, 0.34, HEIGHT, STONE)
        _block(data, f, x - 0.17, x + 0.17, REAR - 0.059, REAR + 0.281, HEIGHT)
    f.box(0, REAR + 0.032, 2.81, radius * 2 - 0.27, 0.278, 0.325, STONE)
    _block(data, f, -radius, radius, REAR - 0.043, REAR + 0.235, HEIGHT, 2.81)


def _inside(f, limit, radius, data, first):
    # The cabinet and bench face each other from the sides of the passage,
    # well clear of the two original dorm approach lines. Numbered plates use
    # the same readable address atlas as the matching exterior doors.
    x = limit - 0.371
    f.box(x, -3.38, 0.065, 0.434, 2.46, 2.34, 0x596570)
    _block(data, f, x - 0.226, x + 0.226, -4.61, -2.15, 2.415)
    g = f.at(x - 0.219, -3.38, -pi / 2)
    for row in range(4):
        for col in range(5):
            x0 = (col - 2) * 0.476
            y = 0.205 + row * 0.537
            c = (0x9CAEAC, 0xCABCA4, 0xBAC9C0, 0xB1BBBF)[(row * 3 + col * 5) % 4]
            g.panel(x0, 0.005, y, 0.454, 0.521, c)
            g.panel(x0 + 0.129, 0.019, y + 0.319, 0.062, 0.081, 0x384951)
            g.panel(x0 - 0.091, 0.019, y + 0.354, 0.153, 0.046, 0xF1ECDD)
    for side, number in ((-1, first), (1, first + 1)):
        code = next(i for i, row in style.LINKS.items() if row["name"] == f"沁园{number}栋")
        # Address labels are on the inside face of the pierced wall. They
        # identify the flanking wings without creating a false door prompt.
        plaque = f.at(side * (radius - 0.88), REAR + 0.172, 0)
        plaque.box(0, 0, 2.786, 1.296, 0.056, 0.314, 0x566063)
        plaque.mesh("college").quad(
            plaque.p(-0.628, 0.037, 2.80),
            plaque.p(0.628, 0.037, 2.80),
            plaque.p(0.628, 0.037, 3.086),
            plaque.p(-0.628, 0.037, 3.086),
            0xFFFFFF,
            style.uv(style.plate(code)),
        )
    if limit - radius > 4.0:
        centres = (radius + 1.61, limit - 2.49)
    else:
        centres = (radius - 0.96,)
    for x in centres:
        d = REAR + 0.61
        for j, c in enumerate((0xB78758, 0xC39264, 0xAE7C50, 0xC38C5C)):
            f.box(x, d - 0.18 + 0.12 * j, 0.439, 1.93, 0.108, 0.081, c)
        for j, c in enumerate((0xA5724C, 0xB6845B, 0xC39264)):
            f.box(x, d - 0.216, 0.583 + j * 0.12, 1.92, 0.052, 0.111, c)
        for s in (-1, 1):
            f.box(x + s * 0.73, d, 0.051, 0.105, 0.459, 0.41, 0x344249)
            f.box(x + s * 0.73, d - 0.202, 0.39, 0.072, 0.038, 0.512, 0x3B4A50)
        _block(data, f, x - 0.965, x + 0.965, d - 0.243, d + 0.243, 0.936, 0.047)


def _tile(f, l, r, back, front, mat, slot, col, y, scale=3.2):
    """A non-repeating border and whole courses inside a single atlas cell."""
    nx = max(1, round((r - l) / scale))
    nz = max(1, round((front - back) / scale))
    for j in range(nx):
        for k in range(nz):
            a = l + (r - l) * j / nx
            b = l + (r - l) * (j + 1) / nx
            p = back + (front - back) * k / nz
            q = back + (front - back) * (k + 1) / nz
            f.mesh(mat).quad(
                f.p(a, q, y), f.p(b, q, y), f.p(b, p, y), f.p(a, p, y), col, style.uv(style.tile(slot))
            )


def _garden(f, l, r, radius):
    # The red/grey court stops before the first row of existing street trees.
    # A central pale panel and two narrow edging courses sit flush at grade.
    left = max(l + 0.41, -4.29)
    right = min(r - 0.41, 5.07)
    _tile(f, l + 0.094, r - 0.094, REAR, -0.571, "college", style.PAVERS, 0xE2E3D9, FLOOR)
    for back, front, c in ((-0.571, 2.53, 0xC493A1), (2.53, 5.46, 0xE3F3FF), (5.46, 12.31, 0xBC909F)):
        # Ten brick lengths per repeat, aligned with the door threshold.
        u = (right - left) / 2.29
        v = (front - back) / 2.29
        f.mesh("slabs").quad(
            f.p(left, front, 0.046),
            f.p(right, front, 0.046),
            f.p(right, back, 0.046),
            f.p(left, back, 0.046),
            c,
            (0, 0, u, 0, u, v, 0, v),
        )
    for d in (2.46, 5.46):
        f.tiletop((left + right) / 2, d, 0.049, right - left, 0.085, 0xA49187)
    for s, x in ((-1, left), (1, right)):
        f.tiletop(x, 6.0, 0.05, 0.132, 12.71, 0xB4B3AA)
        for k in range(13):
            f.tiletop(x - s * 0.154, k * 0.94, 0.049, 0.089, 0.731, 0xA78879)
    # A planted strip with inset concrete stepping stones along the south wing.
    for k in range(10):
        x = right + (r - right) * 0.47
        f.tiletop(x, 0.71 + k * 1.167, 0.041, min(0.64, (r - right) * 0.57), 0.682, 0xB4B5A9)
    for s, wall, edge in ((-1, l, left), (1, r, right)):
        for j in range(max(1, round(abs(edge - wall) / 1.49))):
            x = edge + s * (0.612 + j * 1.49)
            if abs(wall - x) < 0.39:
                continue
            for k in range(7):
                if (j + k) % 4 == 0 or (j > 1 and k in (3, 4)):
                    continue
                d = 0.111 + k * 1.60
                px, _, pz = f.p(x, d, 0.08)
                sc = 0.76 + 0.214 * ((k + j * 3) % 3)
                f.pack.place("shrub", px, 0.018, pz, 0.441 * k, sc, sc * 1.47, sc, 0xD9EBA6)
    # Two pruned shrubs framing the low return and the glass lobby.
    for s in (-1, 1):
        for j in range(2):
            x = s * (radius - 0.19 + j * 0.295)
            d = 0.158 - j * 0.313
            px, _, pz = f.p(x, d, 0)
            f.pack.place("shrub", px, 0.061, pz, 1.71 * j, 0.74, 1.32 - j * 0.27, 0.76, 0xC0DFAC)


def frame(pack, data, first, distance, offset):
    """West-facing entrance aligned with the original walk, not map north."""
    names = (f"沁园{first}栋", f"沁园{first + 1}栋")
    az = [q[6] for q in data["signs"] if q[0] in names and q[7] == "campus"]
    assert len(az) == 2, names
    angle = -atan2(sum(sin(a) for a in az), sum(cos(a) for a in az)) - pi / 2
    start = next(row["line"][0] for row in style.LINKS.values() if row["name"] == names[0])
    f = Face(pack, *start, angle).at(offset, distance)
    walls = []
    for name in names:
        ring = next(p for n, h, p, i, c in data["buildings"] if n == name)
        local = Polygon(
            [((x - f.x) * f.c - (z - f.z) * f.s, (x - f.x) * f.s + (z - f.z) * f.c) for x, z in ring]
        )
        cut = local.intersection(LineString([(-35.0, -3.41), (35.0, -3.41)]))
        assert not cut.is_empty, name
        walls.append((cut.bounds[2] if name == names[0] else cut.bounds[0]))
    return f, walls[0] - 0.031, walls[1] + 0.031


def bake(pack, data, drive):
    """Append after facade_skin.paths, once the final placements are known."""
    data["pairedHalls"] = []
    upper_solids(data, PAIRED | NORTH)
    for first, distance, offset, radius, gap in COURTS:
        f, l, r = frame(pack, data, first, distance, offset)
        points = _outline(f, l, r, radius)
        footprint = Polygon(points)
        assert l < -radius - 0.62 and r > radius + 0.62 and footprint.is_valid
        assert footprint.distance(drive) > 0.45
        assert not any(footprint.distance(Point(x, z)) < size + 0.35 for x, z, size in data["trees"])
        assert not any(footprint.distance(Point(x, z)) < 0.37 for x, z, *_ in data["lamps"])
        px, _, pz = f.p(0, 2.1, 0)
        yaw = round(-f.angle, 6)
        name = f"沁园{first}、{first + 1}栋连廊"
        data["pairedHalls"].append([name, points, [round(px, 4), round(pz, 4)], yaw])
        _roof(f, l, r, radius, data)
        for a, b in ((l, -radius), (radius, r)):
            _wing_face(f, -SAG, a, b, data)
            _wing_face(f.at(0, REAR, pi), 0, -b, -a, data)
        _threshold(f, radius, gap, data, first)
        _inside(f, r, radius, data, first)
        _garden(f, l, r, radius)
        print(name, round(footprint.area, 1), "m2", round(2 * gap - 0.068, 2), "m clear")
    import qinyuan_avenue

    qinyuan_avenue.bake(pack, data, drive, _block, _collide)
