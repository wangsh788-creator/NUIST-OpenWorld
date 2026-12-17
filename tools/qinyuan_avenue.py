"""Qinyuan 25 / 26. Flat tiled wings facing the avenue by Fengyun Theatre.

The two mapped footprints include both returns of each stair court. Derive
the glazing from those returns, retaining the interactive doors on the rear
walk. Room spacing, setback of the rail and planting are estimates from the
resident's street view. No individual condensers on this central-air row.
"""

from math import atan2, cos, floor, hypot, pi, sin
from shapely.geometry import Point, Polygon, LineString
from shapely.geometry.polygon import orient
from geometry import tint
from street_detail import Face
import facade_design as style

ROW = {"1114843835", "1114843836"}
STREET = "586028697"
NOTICE = "超速和违停车辆限制入校"
CLEAR = "道路狭窄"
FRAME = 0x242E35
BISCUIT = 0xF6CB94
HEADER = 0xDDD2BB
SHADOW = 0x3B4547
RIM = 0xD7D2BF

# The regular roadside planting pattern put three trunks in front of the
# stair court and the flower bed. Keep each mesh and collision ID paired.
REPLANT = {
    (-2068.43, 441.35): (-2049.25, 442.90),
    (-2062.15, 421.64): (-2063.00, 413.82),
    (-2062.89, 440.71): (-2046.77, 440.30),
}
LAMP_MOVES = {(-2060.24, 423.91): (-2056.16, 423.36), (-2058.40, 437.46): (-2053.60, 436.80)}


def _street_edge(pack, data, drive):
    """Move both arrays in place, preserving plant type, size and azimuth."""
    for name, groups, plan in (
        ("trees", ("plane1", "osmanthus"), REPLANT),
        ("lamps", ("lamp",), LAMP_MOVES),
    ):
        source = {tuple(p[:2]): p for p in data[name] if tuple(p[:2]) in plan}
        for group in groups:
            for item in pack.instances.get(group, ()):
                key = round(item[0], 2), round(item[2], 2)
                if key not in source:
                    continue
                target = plan[key]
                if drive.distance(Point(target)) < 0.64:
                    raise ValueError("Qinyuan verge moved into traffic at " + str(target))
                item[0], item[2] = target
                source.pop(key)[:2] = target
        if source:
            raise ValueError("Unpaired Qinyuan street fixtures: " + str(list(source)))


def _tile(f, left, right, low, high, h, colour):
    """Continuous ivory ceramic courses across the deep window reveals."""
    if right - left < 0.001 or high - low < 0.001:
        return
    l, b, r, _, _, t, _, _ = style.uv(style.tile(style.TILE))
    # Divide on a fixed storey grid so that even the narrowest jambs
    # retain their scale. No bleed from neighbouring cells on the atlas.
    pitch = 4.34
    storey = floor((low + 0.12) / h + 0.0001)
    origin = storey * h - 0.12
    ya = b + (t - b) * max(0, (low - origin) / h)
    yb = b + (t - b) * min(1, (high - origin) / h)
    if yb <= ya:
        raise ValueError("tile crosses a floor")
    v0 = tint(colour, 0.885 + 0.117 * min(1.0, (low + 0.12) / (2 * h)))
    v1 = tint(colour, 0.885 + 0.117 * min(1.0, (high + 0.12) / (2 * h)))
    x = left
    while x < right - 0.0001:
        k = (x + 24.0 + 1.0e-5) // pitch
        u = k * pitch - 24.0
        end = min(u + pitch, right)
        a = l + (r - l) * max(0, (x - u) / pitch)
        e = l + (r - l) * min(1, (end - u) / pitch)
        f.mesh("office").quad(
            f.p(x, 0, low),
            f.p(end, 0, low),
            f.p(end, 0, high),
            f.p(x, 0, high),
            colour,
            (a, ya, e, ya, e, yb, a, yb),
            shade=(v0, v0, v1, v1),
        )
        x = end


def _courses(f, w, y, h, windows, base):
    """Fine horizontal grout, interrupted by each recessed opening."""
    cut = sorted((x - width * 0.5, x + width * 0.5, b, b + hh) for x, width, b, hh, _ in windows)
    for j in range(1, 15):
        sill = h * j / 15
        colour = tint(base, 0.74 if j % 5 else 0.67)
        left = -w * 0.5
        for a, b, lo, hi in cut:
            if lo - 0.02 < sill < hi + 0.02:
                if a - left > 0.01:
                    f.panel((a + left) * 0.5, 0.003, y + sill, a - left, 0.014, colour)
                left = b
        right = w * 0.5
        if right - left > 0.01:
            f.panel((left + right) * 0.5, 0.003, y + sill, right - left, 0.014, colour)


def _curtain(f, x, b, w, h, seed):
    """Silhouettes of a drawn curtain or a few pieces on the drying rail."""
    dim = (0x34333A, 0x16242C, 0x454743, 0x564943, 0x39444A)
    if seed % 4 in (1, 2):
        side = -1 if seed & 1 else 1
        width = w * (0.18 + 0.065 * (seed % 5))
        x += side * (w * 0.5 - width * 0.5 - 0.007)
        fabric = dim[(seed // 5) % len(dim)]
        for j in range(3):
            a = x + width * (-0.5 + j / 3)
            y = b + 0.025 + ((seed + j) % 3) * 0.036
            f.panel(
                a + width / 6,
                -0.056,
                y,
                width / 3,
                b + h - y - 0.026,
                tint(fabric, 0.64 if j % 2 else 0.92),
                upper=fabric,
            )
        return
    f.panel(x, -0.063, b + h - 0.092, w, 0.019, 0x404547)
    for j in range(2 + seed % 3):
        cx = x + ((seed // 4 + j * 3) % 11 - 5) * w * 0.072
        width = min(w * 0.185, 0.335)
        top = b + h - 0.156
        hem = top - h * (0.29 + 0.084 * ((seed + j) % 5))
        col = dim[(seed + j) % len(dim)]
        f.panel(cx, -0.061, top, 0.015, 0.082, col)
        # Folded fabric with sloping shoulders and hems at different levels.
        depth = -0.059 + j * 0.003
        f.quad(
            (cx - width * 0.46, depth, hem),
            (cx + width * 0.52, depth, hem + 0.033),
            (cx + width * 0.408, depth, top),
            (cx - width * 0.39, depth, top),
            col,
        )
        for sign in (-1, 1):
            a = cx + sign * width * 0.39
            f.quad(
                (a - width * 0.08, depth, top - 0.14),
                (a + width * 0.08, depth, top - 0.14),
                (a + width * 0.1 - sign * 0.042, depth, top),
                (a - width * 0.1 - sign * 0.042, depth, top),
                col,
            )


def _window(f, x, b, w, h, mode, seed, lamps):
    """Opaque recessed panes. The two light systems share no coplanar faces."""
    l, r, t = x - w * 0.5, x + w * 0.5, b + h
    # The inset returns at the top and bottom read from the footpath.
    out = 0.014
    back = -0.095
    f.quad((l, out, b), (l, back, b), (l, back, t), (l, out, t), 0x827966)
    f.quad((r, back, b), (r, out, b), (r, out, t), (r, back, t), 0x817763)
    f.tiletop(x, (back + out) / 2, b, w, out - back, RIM)
    f.tiletop(x, (back + out) / 2, t, w, out - back, 0x615C55, down=True)
    f.panel(x, 0.016, b - 0.023, w + 0.055, 0.038, 0x9C917F)
    f.panel(x, -0.093, b, w, h, FRAME)
    w -= 0.105
    h -= 0.109
    b += 0.052
    landing = mode in ("stair", "landing")
    cols = 2 if w < 1.64 else (4 if mode == "landing" else 3)
    cut = 0.0 if mode in ("landing", "slot") else 0.238 * h
    if landing:
        # Cool-white circulation lights on the existing day/night glow
        # material. A brighter short fluorescent tube sits over each flight.
        ice = (0xBECFD1, 0xBAC8C4, 0xB0CDD6, 0xD4D7CE)[seed % 4]
        f.panel(x, -0.086, b, w, h, tint(ice, 0.47), "glow", tint(ice, 0.78))
        f.panel(x, -0.074, b + h * 0.699, w * 0.796, 0.044, 0xE9F8FF, "glow")
        if cut:
            f.panel(x, -0.072, b + h - cut, w, cut, 0x42535A, upper=0x66747A)
            f.panel(x, -0.065, b + h - cut + 0.042, w * 0.918, 0.042, 0xC6DAD6, "glow")
        if mode == "landing" and seed % 3 == 1:
            f.quad(
                (x - w * 0.5, -0.066, b),
                (x + w * 0.13, -0.066, b),
                (x - w * 0.43, -0.066, b + h * 0.57),
                (x - w * 0.5, -0.066, b + h * 0.57),
                0x666C6D,
            )
    else:
        col = (0x495C65, 0x425667, 0x617078, 0x374958, 0x717F84, 0x536575)[seed % 6]
        f.panel(x, -0.084, b, w, h, tint(col, 0.59), upper=tint(col, 1.18))
        if mode == "room":
            if seed % 8 != 1:
                j = (seed // 11) % cols
                lamps.append(
                    (
                        f.at(0, -0.096),
                        x + (j + 0.5 - cols / 2) * w / cols,
                        b,
                        w / cols - 0.026,
                        h - cut,
                        seed,
                    )
                )
            if seed % 7 in (1, 3, 4, 6):
                room = (0x829997, 0x7892B0, 0xB1997B, 0x69789B)[seed % 4]
                f.panel(x, -0.081, b, w, h, tint(room, 0.58), "glow", tint(room, 0.31))
                j = ((seed // 7) % cols + 0.5 - cols / 2) * w / cols
                f.panel(x + j, -0.071, b + 0.026, w / cols - 0.065, 0.104, 0x829DAB, "glow")
            if seed % 5:
                f.panel(x, -0.068, b + h - cut + 0.031, w, cut - 0.031, 0x29353A, upper=0x45515B)
            if seed % 9 != 2:
                _curtain(f, x, b, w, h - cut, seed)
    # Aluminium frames sit above all light layers, including the runtime
    # window glow (normal offset 13.2 mm).
    if cut:
        f.panel(x, -0.039, b + h - cut - 0.026, w, 0.052, FRAME)
        f.panel(x, -0.038, b + h - cut - 0.026, w, 0.011, 0x96A09C)
    for j in range(1, cols):
        a = x + w * (j / cols - 0.5)
        f.panel(a, -0.034, b, 0.046, h - cut, FRAME)
        f.panel(a + 0.017, -0.031, b, 0.009, h - cut, 0x7F8A8E)
    if mode == "room" and seed % 8 == 0:
        # Inward sliding leaf drawn half open.
        a = x + w * (0.5 - 0.57 / cols)
        f.panel(a, -0.043, b, w * 0.98 / cols, h - cut - 0.021, 0x253139, upper=0x445058)
        f.panel(a - w * 0.49 / cols, -0.033, b, 0.048, h - cut, FRAME)


def _modules(w, front, stair, apron, inner, side, level, h):
    # x centre, width, lower sill and height within the storey, pane type
    if stair:
        for s in (-1, 1):
            yield s * w * 0.233, 1.397, 1.221 if not level else 0.77, 1.706, "stair"
    elif inner:
        for s in (-1, 1):
            yield s * (w * 0.5 - 1.47), 2.525, 1.29 if not level else 0.48, 1.153, "landing"
        step = (w - 6.71) / 6
        for j in range(6):
            yield (j - 2.5) * step, step * 0.548, 1.18 if not level else 0.987, 1.66, "room"
    elif apron:
        # Blank warm tiled end with its small street-side number plate.
        yield side * (w * 0.5 - 0.668), 0.963, 1.164, 1.594, "slot"
    elif front:
        for j in range(12):
            x = (j - 5.5) * w / 12
            if level < 2 and abs(x) < 4.625:
                continue
            yield x, 2.29, 1.169 if not level else 0.93, 1.702, "room"
    else:
        for j in range(5):
            x = (j - 2) * w / 5
            mode = "stair" if j == 2 else "room"
            yield x, 1.497 if mode == "stair" else 1.78, 1.17 if not level else 0.965, 1.64, mode


def elevation(f, i, w, front, n, h, seed, lamps, plate):
    """Flat-window row. All offsets fit behind the original stone skirt."""
    height = h * n - 0.12
    stair = abs(f.s) > 0.83 and w < 10
    inner = f.c < -0.83 and w > 22.0
    apron = f.c < -0.83 and w < 12.0
    side = 1 if f.x < (-2055.0 if i == "1114843835" else -2001.0) else -1
    base = HEADER if stair else BISCUIT
    count = 0
    for k in range(n):
        y = k * h - 0.12
        entries = list(_modules(w, front, stair, apron, inner, side, k, h))
        # Clip only the window openings. Room-to-room tile courses stay
        # aligned even where the gallery windows are half a level lower.
        left = -w * 0.5
        for j, (x, width, b, hh, mode) in enumerate(sorted(entries)):
            l, r = x - width * 0.5, x + width * 0.5
            assert l >= left and r < w * 0.5 and b + hh < h, (i, w, l, r)
            _tile(f, left, l, y, y + h, h, base)
            _tile(f, l, r, y, y + b, h, base)
            _tile(f, l, r, y + b + hh, y + h, h, base)
            _window(f, x, y + b, width, hh, mode, seed * 19 + k * 53 + j * 97, lamps)
            left = r
        _tile(f, left, w * 0.5, y, y + h, h, base)
        if inner or apron:
            _courses(f, w, y, h, entries, base)
        count = max(count, len(entries))
    if stair or inner or apron:
        # Complete both outside corners of the broad eaves, leaving the
        # concave court soffits tucked into the adjacent stair walls.
        extra = 0.491 if apron else 0.0
        f.box(0, 0.129, height - 0.284, w + extra * 2, 0.718, 0.143, 0xE0D6C0)
        f.box(0, 0.176, height - 0.141, w + extra * 2 + 0.046, 0.678, 0.12, 0x574237)
        f.box(0, 0.191, height + 0.081, w + extra * 2, 0.538, 0.067, 0x6D5044)
        if stair:
            side = 1 if f.s > 0 else -1
            x = -side * (w * 0.5 - 0.334)
            f.mesh("solid").rod(
                f.p(x, 0.048, 0.96), f.p(x, 0.048, height - 0.20), 0.061, 0xC7C2AD, sides=7
            )
            for j in range(n):
                f.box(x, 0.056, 1.35 + j * h, 0.147, 0.097, 0.057, 0x757470)
        elif apron:
            x = -side * 0.36
            f.box(x, 0.034, 3.86, 1.293, 0.065, 0.431, 0x474441)
            plate(f, x, 0.073, 3.899, 1.231, 0.354, "college", style.plate(i))
            # A shallow cornice and thin shadow lines on the end walls.
            for k in range(1, n):
                f.panel(0, 0.007, k * h - 0.172, w, 0.035, 0xC3AB8E)
            f.box(0, 0.077, height + 0.148, w + 0.033, 0.316, 0.109, 0xC1A383)
        else:
            # Dark narrow strip above the two top landings, then the
            # small tiled rain hoods over the ground-level grille.
            for s in (-1, 1):
                x = s * (w * 0.5 - 1.47)
                f.panel(x, 0.011, height - 1.183, 2.51, 0.565, FRAME, upper=0x526064)
                f.quad(
                    (x - 1.424, 0.692, 2.913),
                    (x + 1.424, 0.692, 2.913),
                    (x + 1.424, 0, 3.23),
                    (x - 1.424, 0, 3.23),
                    0x70493D,
                )
                f.box(x, 0.358, 2.827, 2.851, 0.718, 0.09, 0xCBBCA5)
                for j in range(11):
                    f.panel(x + (j - 5) * 0.222, 0.029, 1.153, 0.022, 1.198, SHADOW)
    else:
        f.box(0, 0.096, height - 0.026, w + 0.109, 0.388, 0.097, 0x675342)
    return count


def _sign(f, data, text, x, d, y, width, height, sub=""):
    px, _, pz = f.p(x, d, y)
    data["signs"].append(
        [text, round(px, 4), y, round(pz, 4), width, height, round(-f.angle, 7), "road", sub]
    )


def _notice(f, data, x):
    """Blue traffic notice with three raised, enamelled roundels."""
    f.box(x, 0.046, 0.212, 4.506, 0.056, 0.591, 0x1B4059)
    for y in (0.226, 0.784):
        f.panel(x, 0.079, y, 4.476, 0.018, 0xD8DAD3)
    _sign(f, data, NOTICE, x + 0.562, 0.077, 0.506, 3.274, 0.521)
    for index in range(3):
        a = x - 2.018 + index * 0.367

        # The discs sit clear of the text atlas and the separator grille.
        def disc(radius, d, colour):
            c = f.p(a, d, 0.532)
            rim = [
                f.p(a + radius * cos(j * pi / 10), d, 0.532 + radius * sin(j * pi / 10))
                for j in range(20)
            ]
            for l, r in zip(rim[-1:] + rim[:-1], rim):
                f.mesh("solid").tri(c, l, r, colour)

        disc(0.159, 0.079, 0xE0E1CD)
        disc(0.139, 0.083, 0xBD3828 if index else 0x283A43)
        if index == 2:
            f.panel(a, 0.087, 0.501, 0.218, 0.062, 0xFDF1D5)
        elif index == 1:
            disc(0.105, 0.087, 0xEBE9DC)
            f.quad(
                (a - 0.101, 0.091, 0.598),
                (a + 0.078, 0.091, 0.429),
                (a + 0.103, 0.091, 0.457),
                (a - 0.079, 0.091, 0.628),
                0xAF2A21,
            )
        else:
            f.box(a, 0.091, 0.489, 0.189, 0.013, 0.053, 0xE4E1CF)
            f.box(a, 0.091, 0.542, 0.113, 0.013, 0.044, 0xE4E1CF)
            for q in (-0.057, 0.057):
                f.box(a + q, 0.09, 0.46, 0.036, 0.015, 0.031, 0xE4E1CF)
        f.panel(a, 0.079, 0.298, 0.148, 0.023, 0xE8E3CB)


def _rail(f, data, length, label, back, block):
    """White separators and a second, open stainless fence at the planting."""
    left, right = -length / 2, length / 2
    steps = round(length / 2.44)
    step = length / steps
    colour = 0x9C9F98 if back else 0xE2E5DF
    high = 1.052 if back else 0.837
    for j in range(steps + 1):
        a = left + j * step
        f.box(a, 0, 0.023, 0.068, 0.068, high - 0.014, colour)
        if not back:
            f.box(a, 0, 0.018, 0.244, 0.284, 0.115, 0x3C4244)
            f.box(a, 0, 0.42, 0.072, 0.073, 0.173, 0xBC4630)
            f.box(a, 0, high + 0.015, 0.079, 0.081, 0.042, 0xB95D47)
    if back:
        for k in range(1, 6):
            f.box(0, 0, high * k / 5, length, 0.028, 0.048 if k == 5 else 0.016, colour)
    else:
        for y in (0.204, 0.563, high - 0.022):
            f.box(0, 0, y, length, 0.054, 0.048, colour)
        for j in range(steps * 8):
            x = (j + 0.5) * step / 8 + left
            f.box(x, 0, 0.232, 0.032, 0.029, 0.604, colour)
        if label:
            _notice(f, data, left + 2.46)
    block(data, f, left - 0.117, right + 0.117, -0.131, 0.131, high + 0.035)


def _flowerbed(f, data, collide):
    """Retain a mature street tree inside two stepped cast-stone rings."""
    batch = f.mesh("solid")
    for rad, y, t, col in (
        (1.634, 0.012, 0.37, 0xA29B8F),
        (1.676, 0.37, 0.45, 0xD2C8B2),
        (0.962, 0.45, 0.834, 0x9B9384),
        (1.003, 0.834, 0.903, 0xC9BFA9),
    ):
        p = Point(f.x, f.z).buffer(rad, quad_segs=8)
        # A single UV-free prism per course. Tile seams are the reveals
        # immediately under each light cap.
        batch.walls(p, y, t, col)
        batch.floor(p, t, col)
    collide(
        data, f, [(1.68 * cos(i * pi / 9), 1.68 * sin(i * pi / 9)) for i in range(18)], 0.456, -0.07
    )
    collide(data, f, [(cos(i * pi / 8), sin(i * pi / 8)) for i in range(16)], 0.905, 0.45)
    for j in range(17):
        a = j * pi * 2 / 17
        px, _, pz = f.p(1.297 * cos(a), 1.297 * sin(a), 0)
        f.pack.place("shrub", px, 0.433, pz, a, 0.398, 0.426, 0.358, 0xD1D291)
        px, _, pz = f.p(0.708 * cos(a), 0.708 * sin(a), 0)
        f.pack.place("shrub", px, 0.892, pz, -a, 0.327, 0.454, 0.311, 0x8DB781)
        for k in range(3):
            r = 1.253 + 0.093 * k
            angle = a + (k - 1) * 0.086
            sprig = f.at(r * cos(angle), r * sin(angle), pi / 2 - angle)
            h = 0.721 + 0.061 * ((j + k) % 4)
            sprig.panel(0, 0, h, 0.123, 0.072, 0x9C314A, upper=0xD77B85)
            sprig.tiletop(0, 0, h + 0.062, 0.123, 0.098, 0xC65369)
    p = f.at(1.246, -0.241, pi / 2 + 0.39)
    p.box(0, 0, 0.374, 0.057, 0.064, 0.973, 0x626D71)
    p.box(0, 0.033, 1.026, 0.926, 0.079, 0.652, 0x315178)
    _sign(p, data, CLEAR, 0, 0.084, 1.51, 0.899, 0.308)
    _sign(p, data, "严禁停放", 0, 0.084, 1.192, 0.899, 0.307)
    # Low garden lamp with a tapered frosted head just inside the coping.
    lamp = f.at(-0.694, -0.313)
    for a, b, r, t, col, mat in (
        (0.812, 1.064, 0.138, 0.091, 0x43494B, "metal"),
        (1.064, 3.327, 0.065, 0.041, 0x404343, "metal"),
        (3.327, 3.433, 0.057, 0.158, 0x555B5B, "metal"),
        (3.433, 3.807, 0.163, 0.344, 0xE3E9D5, "glow"),
        (3.807, 3.876, 0.379, 0.394, 0x3E4948, "metal"),
        (3.876, 3.956, 0.394, 0.093, 0x67706E, "metal"),
    ):
        lamp.mesh(mat).rod(lamp.p(0, 0, a), lamp.p(0, 0, b), r, col, rb=t, sides=9)
    for h in range(4):
        s = lamp.at(0, 0, h * pi / 2)
        s.mesh("metal").rod(s.p(0.159, 0, 3.415), s.p(0.34, 0, 3.819), 0.018, 0x363E3C, sides=5)


def bake(pack, data, drive, block, collide):
    """Keep both original routes, through traffic and the crosswalk clear."""
    _street_edge(pack, data, drive)
    start = len(data.setdefault("siteSolids", []))
    road = next(q for w, n, t, q, i in data["roads"] if i == STREET)

    def run(near):
        a, b = min(zip(road, road[1:]), key=lambda pair: abs((pair[0][0] + pair[1][0]) * 0.5 - near))
        return Face(pack, (a[0] + b[0]) * 0.5, (a[1] + b[1]) * 0.5, -atan2(b[1] - a[1], b[0] - a[0]))

    west = run(-2072.0)
    east = run(-1998.0)
    for base, a, b, label in (
        (west, -10.97, 8.014, True),
        (west, 14.16, 21.47, False),
        (run(-2039.0), -10.21, 5.07, False),
        (run(-2019.0), -6.62, 9.416, True),
        (east, -10.54, 0.04, False),
        (east, 5.52, 11.08, False),
    ):
        mid = (a + b) / 2
        _rail(base.at(mid, 6.245, pi), data, b - a, label, False, block)
        _rail(base.at(mid, 8.343, pi), data, b - a, False, True, block)
    # Reuse the existing tree line. No reroll of any foliage or street lamps.
    trees = data["trees"]
    for base, px, pz in ((west, -2065.48, 421.62), (run(-1973.0), -1975.09, 406.97)):
        x, z, r = min(trees, key=lambda q: hypot(q[0] - px, q[1] - pz))
        if hypot(x - px, z - pz) > 0.61:
            x, z = px, pz
        ring = Face(pack, x, z, base.angle)
        _flowerbed(ring, data, collide)
        if base is west:
            # Continue the grey approach from the stripes round the planter
            # into the side walk, without painting over the asphalt.
            apron = Polygon(
                [
                    ring.p(u, d, 0)[::2]
                    for u, d in ((0.6, -6.4), (9.27, -6.4), (9.27, 4.78), (0.6, 4.78))
                ]
            )
            apron = apron.difference(drive.buffer(0.043)).difference(Point(x, z).buffer(1.65))
            ring.mesh("slabs").floor(apron, 0.049, 0x98948F, 4.3)
    # The two pedestrian crossings have matching breaks in both rails.
    for base, at in ((west, 10.88), (east, 2.63)):
        for j in range(-6, 7):
            base.tiletop(at, j * 0.815, 0.084, 3.105, 0.377, 0xE1E1D4, "paint")
    for f in (west.at(4.4, 10.17), east.at(-0.67, 10.62)):
        for j in range(9):
            x, _, z = f.p((j - 4) * 0.833, 0.22 * (j % 2), 0)
            f.pack.place("shrub", x, 0.016, z, j * 0.729, 0.797, 0.892, 0.826, 0xBCC98E)
    walks = [LineString(style.LINKS[i]["line"]) for i in ROW]
    for pts, top, bottom in data["siteSolids"][start:]:
        p = Polygon(pts)
        if not p.is_valid or p.distance(drive) < 0.086 or min(p.distance(w) for w in walks) < 1.32:
            raise ValueError("Check Qinyuan rail placement at " + str(p.centroid))
    print("Qinyuan 25/26: two tile courts,", len(data["siteSolids"]) - start, "roadside solids")
