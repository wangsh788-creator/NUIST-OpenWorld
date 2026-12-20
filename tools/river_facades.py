"""Two west-campus teaching facades along service way 682188164.

The view looking NW beside Binjiang Plaza shows Lanjiang's projecting glass
screen and open top loggia in front of Yuejiang's tiled return. The unseen
sides and all bay measurements are inferred. Keep the two original outlines,
roof heights, granite skirts, signed west portals and street clearances.
"""

from math import atan2, dist, pi
from shapely.geometry.polygon import orient

import facade_design as style
from geometry import tint
from street_detail import Face

LANJIANG = "685183294"
YUEJIANG = "1114843833"

IVORY = 0xF1E6D5
BONE = 0xD8CEBF
STONE = 0xD9D9D5
FRAME = 0xB6BDBE
DARK = 0x3E4B51


def _face(f, left, right, d, bottom, top, finish, tint_low, tint_high=None):
    """An uninterrupted swatch from the existing office atlas."""
    u0, v0, u1, _, _, v1, _, _ = style.uv(style.tile(finish))
    u1 = u0 + (u1 - u0) * min(1.0, (right - left) / 4.0)
    v1 = v0 + (v1 - v0) * min(1.0, (top - bottom) / 4.0)
    hi = tint_low if tint_high is None else tint_high
    f.mesh("office").quad(
        f.p(left, d, bottom),
        f.p(right, d, bottom),
        f.p(right, d, top),
        f.p(left, d, top),
        tint_low,
        (u0, v0, u1, v0, u1, v1, u0, v1),
        shade=(tint_low, tint_low, hi, hi),
    )


def _pane(f, x, d, y, w, h, colour, contrast=0.79):
    # Only complete quads enter this batch. InstallWindows uses each bottom
    # corner to seed a light after dusk and lifts the light by 13.2 mm.
    f.panel(x, d, y, w, h, tint(colour, contrast), "window", tint(colour, 1.12))


def _blade(f, x, w, back, out, y, top, col):
    """A pier or standing seam. Its ends meet the soffit and the sill."""
    l, r = x - w / 2, x + w / 2
    f.panel(x, out, y, w, top - y, tint(col, 0.92), upper=col)
    for a, b, c in ((l, back, out), (r, out, back)):
        f.quad((a, b, y), (a, c, y), (a, c, top), (a, b, top), tint(col, 0.82))


def _slab(f, l, r, back, out, y, h, col):
    x = (l + r) / 2
    d = (back + out) / 2
    f.panel(x, out, y, r - l, h, tint(col, 0.85), upper=col)
    f.tiletop(x, d, y, r - l, out - back, tint(col, 0.58), down=True)
    f.tiletop(x, d, y + h, r - l, out - back, col)
    for a, b, c in ((l, back, out), (r, out, back)):
        f.quad((a, b, y), (a, c, y), (a, c, y + h), (a, b, y + h), tint(col, 0.86))


def _rail(f, l, r, y):
    """Fine horizontals and square uprights behind a solid gallery apron."""
    x = (l + r) / 2
    for rise in (0.11, 0.285, 0.46, 0.64):
        f.panel(x, -0.16, y + rise, r - l, 0.045 if rise < 0.60 else 0.072, 0x646564, "metal", 0xBABBB7)
    count = round((r - l) / 1.46)
    for j in range(1, count):
        f.panel(l + j * (r - l) / count, -0.145, y - 0.025, 0.053, 0.75, 0x8F938E, "metal")


def _gallery(f, l, r, count, y, high, *, under_roof=False, has_rail=True):
    """Loggia with a real, shaded, 1.8 m recess behind the full-height piers."""
    bay = (r - l) / count
    for j in range(count):
        a = l + j * bay
        b = a + bay
        for k in (0, 1):
            # The rear wall uses the existing divided-window artwork. A
            # narrow sill on the room side catches light through each bay.
            p = a + bay * 0.5 * k
            q = p + bay * 0.5
            slot = (j + k + int(y)) % 2
            f.mesh("office").quad(
                f.p(p, -1.83, y),
                f.p(q, -1.83, y),
                f.p(q, -1.83, high),
                f.p(p, -1.83, high),
                0x8C887F,
                style.uv(style.tile(slot)),
                shade=(0xA19D93, 0xA19D93, 0x686660, 0x686660),
            )
        if has_rail:
            _rail(f, a, b, y + 0.64)
    _slab(f, l, r, -1.83, 0.015, y, 0.62, BONE)
    f.panel((l + r) * 0.5, 0.024, y + 0.605, r - l, 0.048, 0xE3DBCD)
    # On lower levels the underside of the next slab is already the ceiling.
    if under_roof:
        f.tiletop((l + r) * 0.5, -0.915, high, r - l, 1.83, 0x817D78, down=True)
    for j in range(1, count):
        _blade(f, l + j * bay, 0.62, -1.83, 0.085, y, high, IVORY)
    # Reveals close both ends of a gallery where it meets a deeper pier.
    for a, b, c in ((l, 0.0, -1.83), (r, -1.83, 0.0)):
        f.quad((a, b, y), (a, c, y), (a, c, high), (a, b, high), 0xADA59A)


def _curtain(f, l, r, floor, top, levels):
    """A gridded glass box with visible dark returns and an oversailing sill."""
    centre = (l + r) / 2
    width = r - l
    cols = max(5, round(width / 1.85))
    span = width / cols
    front = 1.38
    y0, y1 = floor + 0.29, top - 0.16
    # Vary the transom heights; each floor has a knee, view and fanlight.
    breaks = (0.0, 0.225, 0.76, 1.0)
    _slab(f, l - 0.14, r + 0.14, 0.0, front + 0.19, floor - 0.12, 0.41, 0xCAC7BD)
    _slab(f, l - 0.14, r + 0.14, 0.0, front + 0.12, top - 0.16, 0.16, 0xCFCFC9)
    for level in range(levels):
        for section, (a, b) in enumerate(zip(breaks, breaks[1:])):
            y = y0 + (level + a) * (y1 - y0) / levels
            up = y0 + (level + b) * (y1 - y0) / levels
            # The continuous sky gradient is softer than the reflected
            # foliage at street height. The returns look away from the sky.
            shade = (0x526465, 0x718487, 0x899EA5, 0x9EAFB7)[min(3, level)]
            for j in range(cols):
                k = (j * 13 + level * 17) % 11
                factor = (0.68 if section == 0 else 0.96) + (k - 5) * 0.014
                if j in (0, cols - 1):
                    factor *= 0.84
                _pane(f, l + (j + 0.5) * span, front, y, span, up - y, tint(shade, factor), 0.89)
            # End glass turns 90 degrees at each corner.
            for x, start, end in ((l, 0.0, front), (r, front, 0.0)):
                col = tint(shade, 0.49 if section == 0 else 0.64)
                f.quad(
                    (x, start, y),
                    (x, end, y),
                    (x, end, up),
                    (x, start, up),
                    col,
                    "window",
                    (col, col, tint(col, 1.19), tint(col, 1.19)),
                )
            thick = 0.078 if section == 0 else 0.056
            f.panel(centre, front + 0.042, y, width, thick, 0x9FA6A3, "metal", 0xDFE0DA)
            for x, start, end in ((l - 0.018, 0.0, front), (r + 0.018, front, 0.0)):
                f.quad(
                    (x, start, y),
                    (x, end, y),
                    (x, end, y + thick),
                    (x, start, y + thick),
                    FRAME,
                    "metal",
                )
    for j in range(cols + 1):
        _blade(f, l + j * span, 0.081 if j % 3 == 0 else 0.062, front, front + 0.079, y0, y1, 0xC9CCC7)
    # A deep ledge and inset lights make the projection read from below.
    f.panel(centre, front + 0.201, floor - 0.061, width + 0.24, 0.044, 0x8D8F8C)
    for x in (l + 0.7, centre, r - 0.7):
        f.tiletop(x, 0.79, floor - 0.128, 0.62, 0.21, 0xF3E6CC, down=True)


def _lobby(f, l, r, floor):
    parts = max(4, round((r - l) / 1.26))
    bay = (r - l) / parts
    _face(f, l, r, 0.0, -0.12, floor, style.GRANITE, 0x96968C, 0xB6B6AD)
    for k in range(parts):
        x = l + (k + 0.5) * bay
        _pane(
            f,
            x,
            0.025,
            1.04,
            bay - 0.074,
            floor - 1.44,
            (0x384E56, 0x415762, 0x455655, 0x43595B)[k % 4],
        )
        f.panel(x, 0.055, 1.48, bay - 0.078, 0.093, 0x779DB3)
    f.panel((l + r) / 2, 0.055, floor - 0.94, r - l, 0.083, 0x8C9597, "metal")


def _lanjiang(f, width, height, n):
    """Lanjiang, NE side. Glazed end bays flank open galleries."""
    half = width * 0.5
    centre = width * 0.248
    floor = height / n
    edge = half - 2.15
    pier = 2.58
    # A solid entrance level sits inside the old granite skirt. Above, the
    # walking galleries recess into the block instead of projecting into trees.
    # The glazed stair halls meet a more solid, shadowed lower corridor.
    bay = centre / 4
    for k in range(8):
        a = -centre + k * bay
        b = a + bay
        _face(f, a, b, 0.0, -0.12, floor, style.PLASTER, 0x998F83, 0xC2B6A4)
        if k in (0, 3, 4, 7):
            x = (a + b) / 2.0
            f.panel(x, 0.027, 1.36, 3.22, 1.95, DARK)
            for j in range(3):
                _pane(f, x + 1.057 * (j - 1), 0.045, 1.412, 0.98, 1.86, 0x42535C)
            f.panel(x, 0.078, 2.71, 3.22, 0.061, FRAME)
        if k:
            _blade(f, a, 0.62, -0.038, 0.086, -0.12, floor, BONE)
    for j in range(1, n - 1):
        _gallery(f, -centre, centre, 8, j * floor, (j + 1) * floor)
    for s in (-1, 1):
        l, r = sorted((s * (centre + pier), s * edge))
        _lobby(f, l, r, floor)
        for k in range(1, 4):
            _blade(f, l + (r - l) * k * 0.25, 0.48, -0.035, 0.088, -0.12, floor, STONE)
        _curtain(f, l, r, floor, (n - 1) * floor, n - 2)
        # The front columns reach the eaves between the open wings.
        x = s * (centre + pier * 0.5)
        _blade(f, x, pier, -0.012, 0.105, -0.12, height, IVORY)
        for j in range(1, n):
            f.panel(x, 0.112, j * floor, pier, 0.024, 0xB7AEA1)
        a, b = sorted((s * edge, s * half))
        _face(f, a, b, 0.0, -0.12, height, style.PLASTER, 0xE4D9C7, 0xFFF8E9)
        _gallery(f, l, r, 4, (n - 1) * floor, height, under_roof=True, has_rail=False)
    _gallery(f, -centre, centre, 8, (n - 1) * floor, height, under_roof=True)
    _slab(f, -half - 0.19, half + 0.19, -0.11, 1.97, height - 0.21, 0.455, 0xD7D3CA)
    f.panel(0.0, 1.982, height + 0.143, width + 0.38, 0.061, 0x6C7479)
    return 8 + 2 * 4


def _yuejiang(f, width, height, n, short, portal):
    """Yuejiang. Tall punched openings below a continuous dark clerestory."""
    half, floor = width * 0.5, height / n
    edge = 7.62 if short else 2.41
    bays = max(5, round((width - 2 * edge) / (3.65 if short else 2.38)))
    bay = (width - 2 * edge) / bays
    step = width / round(width / 5.0)
    for j in range(n):
        y = j * floor
        for k in range(round(width / step)):
            x = k * step - half
            # Keep tile courses continuous across the blind return and corner.
            _face(
                f,
                x,
                x + step,
                0.0,
                -0.12 if j == 0 else y,
                y + floor,
                style.PLASTER if short else style.TILE,
                0xE5E2D9 if j == 0 else 0xF2F4F6,
                0xFAFAFA,
            )
        # Quarter-storey joints run across the entire return, stopping at
        # the reveals of each window, with vertical vents one bay in.
        if short:
            for level in range(4):
                f.panel(0.0, 0.008, y + level * floor * 0.25, width, 0.023, 0xC4C2BD)
            for s in (-1, 1):
                for line in range(1, 5):
                    f.panel(s * (half - edge * 0.2 * line), 0.013, y, 0.022, floor, 0xC1C2BE)
                x = s * (half - edge + 0.11)
                f.panel(x, 0.025, y, 1.06, floor, 0x83969D)
                _pane(f, x, 0.044, y + 0.068, 0.91, floor - 0.142, 0x59707A)
                f.panel(x, 0.071, y + 0.58 * floor, 1.06, 0.135, 0xAEB9C1)
        if j == n - 1:
            # A continuous dark fascia behind the top row of narrow lights.
            cap = edge + (0.65 if short else 0.0)
            start, stop = -half + cap, half - cap
            f.panel(0.0, 0.024, y + 0.18, stop - start, floor - 0.33, DARK)
            light = (stop - start) / (2 * bays)
            for k in range(2 * bays):
                x = start + (k + 0.5) * light
                _pane(f, x, 0.045, y + 0.31, light - 0.088, floor - 0.59, 0x405566)
                f.panel(x, 0.076, height - 1.0, light - 0.04, 0.068, 0x7A8589)
            _slab(f, start, stop, 0.026, 0.165, y + 0.11, 0.162, STONE)
            continue
        if not short:
            f.panel(0.0, 0.01, y + 0.053, width, 0.043, 0xC0C1BD)
        for k in range(bays):
            x = -half + edge + (k + 0.5) * bay
            if portal and abs(x) < 4.44 + bay * 0.5 and j < 2:
                continue
            w = bay * (0.57 if not short else 0.61)
            h = floor * 0.657
            low = y + (0.99 if j else 1.146)
            col = (0x596973, 0x71818B, 0x505B64, 0x5F7078, 0x687778)[(j * 7 + k * 3) % 5]
            # Folded white reveals at grazing angles, grey aluminium on
            # the window edge and a fanlight near the top of each light.
            f.panel(x, 0.021, low - 0.062, w + 0.166, h + 0.142, DARK)
            _pane(f, x, 0.035, low, w, h, col)
            f.panel(x, 0.069, low + h * 0.71, w, 0.066, FRAME, "metal")
            for s in (-1, 1):
                a = x + s * w * 0.5
                b = a + s * 0.108
                p = (a, 0.043, low)
                q = (b, 0.091, low - 0.082)
                t = (b, 0.091, low + h + 0.086)
                u = (a, 0.043, low + h)
                rim = (p, q, t, u) if s > 0 else (q, p, u, t)
                f.quad(*rim, 0xBBBDBB)
            f.panel(x, 0.093, low - 0.08, w + 0.23, 0.078, 0xC0C5C5, upper=0xE6E5E2)
            f.panel(x, 0.083, low + h + 0.027, w + 0.23, 0.055, 0xC8CBC7)
    _slab(f, -half, half, 0.027, 0.24, height - 0.18, 0.18, 0x73777A)
    return bays


def _lanjiang_rooms(f, width, height, n, portal):
    """The remaining faces repeat the warmer stone and grouped classrooms."""
    count = round(width / 4.45)
    step, floor = width / count, height / n
    for j in range(n):
        bottom, top = j * floor, (j + 1) * floor
        for k in range(count):
            x = (k + 0.5) * step - width * 0.5
            _face(
                f,
                x - step * 0.5,
                x + step * 0.5,
                0.0,
                bottom if j else -0.12,
                top,
                style.PLASTER,
                0xECE3D5 if j else 0xC3BCAB,
                0xFCF6E8,
            )
            if (portal and abs(x) < 4.41 + step * 0.5 and j < 2) or k in (0, count - 1):
                continue
            w = step * 0.762
            y = bottom + 1.087
            h = floor - 1.51
            f.panel(x, 0.016, y - 0.056, w + 0.11, h + 0.12, 0x798183)
            for leaf in (-1, 0, 1):
                _pane(
                    f,
                    x + leaf * w / 3,
                    0.042,
                    y,
                    w / 3 - 0.074,
                    h,
                    (0x667980, 0x616D73, 0x819399, 0x505E65)[(k + j + leaf) % 4],
                )
            f.panel(x, 0.078, y + 0.67 * h, w, 0.065, FRAME, "metal")
            f.panel(x, 0.089, y - 0.104, w + 0.29, 0.108, BONE, upper=IVORY)
        if j:
            if portal and j == 1:
                for s in (-1, 1):
                    f.panel(s * (width * 0.25 + 2.23), 0.088, bottom, width * 0.5 - 4.46, 0.147, BONE)
            else:
                f.panel(0.0, 0.088, bottom, width, 0.147, BONE)
    return count


def elevation(pack, g, x, z, i, name, kind, height, n):
    """Return whether this module drew the wall surfaces below the roof."""
    if i not in (LANJIANG, YUEJIANG):
        return False
    from facade_skin import _STATS, porch

    corners = list(orient(g, sign=1.0).exterior.coords)
    edges = list(zip(corners, corners[1:]))
    if len(edges) != 4 or g.interiors or n < 4:
        # These floor plans describe the two bundled OSM quadrilaterals only.
        return False
    portal = max(edges, key=lambda p: dist(*p) * (1.10 if p[1][0] < p[0][0] else 1.0))
    mat, row, ink = style.style(i, name, kind)
    bays = 0
    for a, b in edges:
        width = dist(a, b)
        angle = pi - atan2(b[1] - a[1], b[0] - a[0])
        f = Face(pack, (a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5, angle, (x, z))
        front = (a, b) == portal
        if front:
            porch(f, i, name, width, mat, row, ink)
        if i == YUEJIANG:
            bays += _yuejiang(f, width, height, n, width < 60.0, front)
        elif f.s > 0.8 and f.c < 0.0:
            bays += _lanjiang(f, width, height, n)
        else:
            bays += _lanjiang_rooms(f, width, height, n, front)
    _STATS[i] = dict(
        name=name,
        kind=mat,
        row=row,
        level=n,
        bays=bays,
        ac=0,
        porch=True,
        elevation="lanjiang" if i == LANJIANG else "yuejiang",
    )
    return True


def _street_plane(pack, group, seed):
    """Small, pruned plane with a sparse winter crown, biased away from glass."""
    from math import cos, sin, tau
    from random import Random

    rng = Random(seed)
    near = pack.prefab(group, "bark")
    far = pack.prefab(group, "bark", 1)
    bark = 0xACABA7
    stem = [
        (0.0, -0.075, 0.0),
        (0.013, 0.34, 0.009),
        (-0.045, 1.3, 0.013),
        (0.017, 2.52, -0.048),
        (0.085, 3.66, -0.074),
        (0.037, 4.75, -0.20),
    ]
    radii = [0.237, 0.165, 0.126, 0.102, 0.076, 0.044]
    for j, (a, b) in enumerate(zip(stem, stem[1:])):
        # Overlap adjacent tapered cylinders at each change of bearing.
        extra = radii[j] * 0.52 / dist(a, b) if j else 0.0
        root = tuple(x + extra * (x - y) for x, y in zip(a, b))
        near.rod(root, b, radii[j], bark, radii[j + 1], 7, False)
    far.rod(stem[0], stem[-1], 0.142, bark, 0.035, 5, False)

    def turn(p, direction, spread, rise):
        x, h, z = p
        # Local X is parallel to the street. +Z looks into the building.
        depth = z + spread * sin(direction)
        if depth > 0.55:
            depth = 0.55 + (depth - 0.55) * 0.34
        return x + spread * cos(direction), h + rise, depth

    def twig(start, angle, length, r, depth):
        # Three bent, tapering lengths with finer forks at two heights.
        end = start
        for j in range(3):
            a = angle + rng.uniform(-0.35, 0.35)
            tip = turn(end, a, length * rng.uniform(0.10, 0.23), length * rng.uniform(0.23, 0.43))
            near.rod(
                end,
                tip,
                r * (1.0 - 0.28 * j),
                0x827C70,
                r * (0.72 - 0.28 * j),
                3 if depth == 0 else 4,
                False,
            )
            if depth and j != 1:
                twist = rng.uniform(0.45, 1.7) * (1.0 if j == 0 else -1.0)
                twig(tip, angle + twist, length * rng.uniform(0.43, 0.71), r * 0.52, depth - 1)
            end = tip
        return end

    # The tall, pruned trunks stay visible below the summer canopy. Reuse
    # the same stem origin for near and far leaves, including when it falls.
    leaves = pack.prefab(group, "branch")
    distant = pack.prefab(group, "branch", 1)

    def spray(mesh, at, angle, width, height):
        x, y, z = at
        across, depth = width * cos(angle), width * sin(angle)
        corners = [
            (x + a * across, y + b * height, z + a * depth + b * 0.19)
            for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))
        ]
        mesh.quad(*corners, 0xFFFFFF, n=(0, 1, 0), shade=(0xB2C393, 0xABB88F, 0xF5FFE4, 0xEDFFDC))

    for j in range(7):
        base = stem[3 + j // 3]
        angle = j * tau / 7.0 + rng.uniform(-0.29, 0.29)
        fork = turn(base, angle, rng.uniform(0.32, 0.69), rng.uniform(0.62, 1.34))
        near.rod(base, fork, 0.059, bark, 0.039, 5, False)
        end = twig(fork, angle, rng.uniform(1.33, 2.28), 0.042, 2)
        twig(fork, angle + rng.uniform(0.7, 1.7), rng.uniform(1.10, 1.85), 0.029, 1)
        far.rod(base, end, 0.055, 0x8E8577, 0.017, 3, False)
        at = (end[0] * 0.89, end[1] - 0.08, min(0.25, end[2] - 0.28))
        spray(leaves, at, angle * 0.24, 1.72, 1.38)
        spray(leaves, at, angle * 0.24 + 1.45, 1.41, 1.20)
    for j in range(3):
        spray(distant, (0, 5.54, -0.36), j * tau / 6, 2.76, 2.5)


def place_winter_trees(m, data):
    """Keep the tree registry and transforms' origins, replace only local crowns.

    A 'plane' prefix and LOD 0/1 put both meshes in the runtime's NearTrees
    and FarTrees lists. BreakVisual matches the two origins to the unchanged
    collision centre from data['trees'] when a trunk falls or is repaired.
    """
    # Lanjiang's long NE wall runs from the northwest corner toward the
    # southeast. Use its surveyed frame to exclude the opposite evergreen row.
    outline = next(p for _, _, p, key, _ in data["buildings"] if key == LANJIANG)
    a = min(outline, key=lambda p: p[1])
    b = max(outline, key=lambda p: p[0])
    span = dist(a, b)
    dx, dz = (b[0] - a[0]) / span, (b[1] - a[1]) / span
    heading = atan2(dz, dx)
    centres = {(round(x, 2), round(z, 2)) for x, z, r in data["trees"]}
    for variant, old in enumerate(("plane0", "plane1")):
        group = "planeLanjiang" + str(variant)
        entries = m.instances.get(old, [])
        keep = []
        winter = []
        for row in entries:
            u, v = row[0] - a[0], row[2] - a[1]
            along, out = dx * u + dz * v, dz * u - dx * v
            if not (-36.0 < along < 77.0 and 0.0 < out < 7.0):
                keep.append(row)
                continue
            # Source instances keep millimetres and collision points keep cm.
            x, z = row[0], row[2]
            if (round(x, 2), round(z, 2)) not in centres:
                assert any(dist((x, z), p) < 0.011 for p in centres)
            replacement = row[:]
            replacement[3] = round(heading + 0.14 * (row[3] / pi - 1.0), 4)
            winter.append(replacement)
        if winter:
            _street_plane(m, group, 219 + variant)
            entries[:] = keep
            m.instances[group].extend(winter)
