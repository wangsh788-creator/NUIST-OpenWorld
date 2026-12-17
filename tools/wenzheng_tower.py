"""Residential skyline west of the Wenzheng lawn, seen past the staff dining hall.

Dimensions are estimates from the eastern gable and a parallax-corrected roof
outline. The rear elevation is inferred. Keep this unlabelled background
building out of the numbered map, interaction and saved building arrays.
"""

from math import atan2, pi
from shapely.geometry import Point

from street_detail import Face
from geometry import tint
import central_detail as detail

EAST = (-2141.0, 233.0)
ANGLE = atan2(10.0, 71.0)
HALF, DEPTH = 35.85, 7.39
GAP = 6.18
BANK = (2 * HALF - 3 * GAP) / 4
STOREYS, PITCH, START = 18, 3.0, 0.60
ROOF = START + PITCH * STOREYS
BASE, DADO, CROWN = START + 2 * PITCH, START + 16 * PITCH, ROOF + 0.68
STONE, LIGHT, RIM = 0xBCB19E, 0xD1C6B5, 0x9D9486
SHALE, IRON, TRIM = 0x736F6C, 0x303C44, 0x4C565B
# Use a single existing central campus material and the original window batch.
TONES = (detail.DARK, detail.BLUED, detail.TAUPE, detail.FOREST, detail.BLUED)


def frame(pack):
    ref = Face(pack, *EAST, ANGLE)
    return ref.at(-HALF, 0)


def _window(f, u, d, y, w, h, seed, n=2):
    """Grouped apartment casements. Whole quads are required for evening lights."""
    colour = (0x48565E, 0x45575D, 0x526469, 0x8B8C87)[seed % 4]
    f.panel(u, d + 0.009, y - 0.04, w + 0.116, h + 0.088, 0x564F4C, upper=0x2C302F)
    f.panel(u, d + 0.022, y, w, h, IRON)
    detail.part(f, u, d + 0.032, y + 0.035, w - 0.079, h - 0.068, TONES[seed % len(TONES)], 0xD6D5D3)
    # The curtains behind a few sashes stay shut. Neighbours are lit separately.
    if seed % 5 != 2:
        width = (w - 0.094) / n
        x = u + (seed % n - (n - 1) / 2) * width
        f.panel(x, d + 0.04, y + 0.057, width - 0.054, h - 0.114, tint(colour, 0.72), "window", colour)
    for i in range(1, n):
        f.panel(u + (i / n - 0.5) * w, d + 0.052, y, 0.05, h, IRON)
    if n == 1 or seed % 4 == 0:
        f.panel(u, d + 0.056, y + 0.297 * h, w, 0.049, TRIM)
    f.box(u, d + 0.079, y - 0.101, w + 0.198, 0.205, 0.088, STONE)
    f.panel(u, d + 0.027, y - 0.192, w + 0.133, 0.092, 0x716D68, upper=0x605C58)


def _courses(f, l, r, d=0.0):
    """Grey stone at the first two levels, warm render on the main wall."""
    for low, top, slot, col in [
        (0.012, BASE - 0.15, detail.CONCRETE, 0x999593),
        (BASE - 0.15, DADO, detail.LIME, 0xE0DCD5),
        (DADO, CROWN, detail.CREAM, 0xF1EEE6),
    ]:
        detail.render_wall(f, l, r, d + 0.007, low, top, slot, col, span=7.1, split=5.86)


def _edge(f, l, r, d, depth, y, h, col):
    f.box((l + r) / 2, d + depth / 2 - 0.034, y, r - l, depth + 0.068, h, col)


def _cornice(f, l, r, d=0.0):
    """Alternating drip ledges, shadow grooves and a projecting parapet cap."""
    for y, h, depth, col in [
        (BASE - 0.477, 0.142, 0.237, RIM),
        (BASE - 0.335, 0.295, 0.327, SHALE),
        (BASE - 0.048, 0.115, 0.432, STONE),
        (DADO - 0.245, 0.18, 0.186, LIGHT),
        (DADO - 0.074, 0.111, 0.299, RIM),
        (DADO + 0.039, 0.106, 0.346, LIGHT),
        (ROOF - 0.448, 0.115, 0.261, RIM),
        (ROOF - 0.318, 0.121, 0.328, LIGHT),
        (ROOF - 0.147, 0.258, 0.394, STONE),
        (ROOF + 0.106, 0.095, 0.493, LIGHT),
        (CROWN - 0.13, 0.154, 0.315, RIM),
    ]:
        _edge(f, l - depth * 0.28, r + depth * 0.28, d, depth, y, h, col)


def _gable(f):
    # The two uneven stacks facing the statue are visible even from 120 m.
    w = DEPTH
    _courses(f, -w, w)
    centre = 1.405
    for x in (-w + 0.59, w - 0.59):
        f.box(x, 0.044, 0.024, 1.181, 0.223, CROWN - 0.081, STONE)
        f.box(x, 0.102, 0.039, 1.237, 0.304, BASE - 0.091, SHALE)
        f.box(x, 0.155, CROWN - 0.043, 2.142, 0.437, 0.107, LIGHT)
    for x in (centre - 1.932, centre + 1.932):
        f.box(x, 0.219, 0.021, 1.083, 0.49, CROWN - 0.026, STONE)
        f.box(x, 0.264, 0.027, 1.123, 0.583, BASE - 0.112, SHALE)
        f.panel(x, 0.473, BASE, 0.965, CROWN - BASE, 0xC2B9AE, upper=0xD6CBBA)
    f.box(centre, 0.208, 0.039, 2.871, 0.417, CROWN - 0.05, LIGHT)
    for y, h in [(0.037, 1.17), (START + 2.476, PITCH - 1.923)]:
        f.panel(centre, 0.427, y, 2.836, h, SHALE)
    for row in range(STOREYS):
        y = START + row * PITCH
        _window(f, centre, 0.419, y + 0.714, 2.702, 1.711, 19 * row + 7, 3)
        _window(f, -1.977, 0.014, y + 0.614, 0.72, 1.432, 13 * row + 6, 1)
        f.box(-1.977, 0.068, y + 2.101, 0.931, 0.174, 0.09, RIM)
        f.box(centre, 0.493, y + 2.476, 2.887, 0.159, 0.088, RIM)
        if row and row < 16:
            for x in (centre - 1.918, centre + 1.918):
                f.panel(x, 0.484, y, 1.052, 0.034, 0x847F76)
        for k in range(5):
            b = y + k * 0.597
            if BASE - 0.5 < b < DADO or DADO + 0.16 < b < ROOF - 0.31:
                f.panel(-4.509, 0.027, b, 3.341, 0.028, 0x948D83)
                f.panel(5.061, 0.027, b, 2.223, 0.028, 0x948D83)
    _cornice(f, -w, w, 0.087)
    _cornice(f, centre - 2.541, centre + 2.541, 0.478)
    for side in (-1, 1):
        x = side * (w - 1.03)
        f.box(x, 0.073, CROWN - 0.073, 2.266, 0.464, 0.288, RIM)
        f.box(x, 0.12, CROWN + 0.209, 2.381, 0.533, 0.096, LIGHT)


def _south(f):
    # Four bright projecting banks separated by three narrower shaded bays.
    gap, width = GAP, BANK
    for j in range(4):
        a = -HALF + j * (width + gap)
        b = a + width
        _courses(f, a, b)
        _cornice(f, a, b)
        for x in (a + 0.331, b - 0.331):
            f.box(x, 0.029, 0.021, 0.663, 0.285, CROWN - 0.041, STONE)
            f.box(x, 0.052, 0.024, 0.697, 0.303, BASE - 0.081, SHALE)
        for k in range(4):
            u = a + 0.259 + (k + 0.5) * (width - 0.518) / 4
            for row in range(STOREYS):
                y = START + row * PITCH
                _window(
                    f,
                    u,
                    0.014,
                    y + 0.709,
                    2.28 if k in (0, 3) else 2.057,
                    1.763,
                    j * 19 + k * 37 + row * 13,
                    3 if k in (0, 3) else 2,
                )
                if row >= 2:
                    f.panel(u, 0.036, y + 0.141, 2.062, 0.413, 0xCAC0AF, upper=0xD4CBBA)
        f.box((a + b) / 2, -0.615, ROOF - 0.046, width, 1.242, 0.145, RIM)
        f.box((a + b) / 2, 0.027, CROWN - 0.16, width + 0.16, 0.452, 0.303, STONE)
        f.box((a + b) / 2, 0.094, CROWN + 0.128, width + 0.287, 0.561, 0.086, LIGHT)
        if j == 3:
            continue
        g = f.at(b + gap / 2, -1.233)
        _courses(g, -gap / 2, gap / 2)
        for side in (-1, 1):
            _courses(g.at(side * gap / 2, 0.617, -side * pi / 2), -0.618, 0.618)
        for row in range(STOREYS):
            y = START + row * PITCH
            _window(g, 0, 0.029, y + 0.486, 4.743, 2.062, 11 * j + row + 1, 4)
            g.box(0, 0.537, y + 0.034, gap, 0.988, 0.147, RIM)
            g.panel(0, 1.034, y + 0.097, gap, 0.072, LIGHT)
            if row > 0:
                g.panel(0, 0.833, y + 0.178, 5.252, 0.847, 0x405461, "glass")
                g.panel(0, 0.847, y + 1.021, 5.364, 0.059, TRIM)
                for x in (-2.593, -1.312, 0, 1.312, 2.593):
                    g.panel(x, 0.845, y + 0.158, 0.047, 0.908, IRON)
        for y in (BASE, DADO, ROOF):
            g.box(0, 0.481, y - 0.221, gap, 0.983, 0.247, RIM)
        g.box(0, 0.505, ROOF - 0.027, gap, 1.045, 0.742, STONE)
        _cornice(g, -gap / 2, gap / 2, 0.933)


def _rear(f):
    # The north/service side is inferred from the paired roof cores.
    _courses(f, -HALF, HALF)
    _cornice(f, -HALF, HALF)
    for j in range(4):
        x = (j - 1.5) * HALF / 2
        f.box(x, 0.485, 0.022, 4.377, 1.038, CROWN - 0.069, STONE)
        f.box(x, 0.482, 0.031, 4.412, 1.109, BASE - 0.083, SHALE)
        _cornice(f, x - 2.188, x + 2.188, 1.029)
        for k in (-2, -1, 1, 2):
            u = x + k * 3.427
            for row in range(STOREYS):
                _window(
                    f, u, 0.014, START + row * PITCH + 0.867, 1.692, 1.46, 73 * j + 13 * k + 7 * row
                )
        for row in range(1, STOREYS):
            y = START + row * PITCH
            _window(f, x, 1.055, y + 0.473, 1.806, 2.051, 17 * j + row, 2)
            detail.part(f, x - 1.545, 1.057, y + 0.583, 0.763, 1.711, detail.SHADE)
        detail.part(f, x, 1.051, 0.127, 3.16, 2.977, detail.DARK)
        for s in (-1, 1):
            f.box(x + s * 1.369, 1.142, 0.053, 0.253, 0.312, 3.135, TRIM)
            f.box(x + s * 0.105, 1.081, 1.09, 0.046, 0.092, 1.0, LIGHT)
        f.box(x, 1.146, 0.068, 0.082, 0.112, 3.073, IRON)
        f.box(x, 1.725, 3.198, 3.927, 1.573, 0.259, RIM)
        f.tiletop(x, 1.917, 3.192, 0.86, 0.195, 0xFFE2B3, "glow", down=True)


def _roof(f):
    f.tiletop(0, -0.62, ROOF + 0.016, HALF * 2, DEPTH * 2 - 1.235, 0x9B9A91)
    for sign in (-1, 1):
        f.box(sign * (HALF - 0.127), -0.615, ROOF, 0.255, DEPTH * 2 - 1.228, 0.709, STONE)
        f.box(0, sign * (DEPTH - 0.747) - 0.616, ROOF, 2 * HALF, 0.26, 0.652, STONE)
    for j in range(4):
        x = (j - 1.5) * HALF / 2
        f.box(x, -3.973, ROOF, 4.021, 4.154, 0.941, RIM)
        f.box(x, -3.973, ROOF + 0.935, 4.237, 4.399, 0.147, LIGHT)
        for side in (-1, 1):
            detail.part(f, x + side * 0.917, -1.887, ROOF + 0.174, 1.296, 0.55, detail.SHADE)
        for k in (-1, 1):
            f.mesh("metal").rod(
                f.p(x + k * 3.089, -4.769, ROOF),
                f.p(x + k * 3.089, -4.769, ROOF + 0.733),
                0.134,
                0x78746C,
                sides=7,
            )


def _contacts(f, data):
    # Keep genuine full-height recesses under each balcony. The service
    # entrance canopies are passable underneath, with their own upper contacts.
    detail.block(
        data, detail.shape(f, -HALF - 0.217, HALF + 0.217, -DEPTH - 0.237, DEPTH - 1.164), CROWN
    )
    for side in (-1, 1):
        g = f.at(side * HALF, 0, side * pi / 2)
        detail.block(data, detail.shape(g, -1.13, 3.936, 0.014, 0.588), CROWN)
    for j in range(4):
        a = -HALF + j * (BANK + GAP)
        detail.block(data, detail.shape(f, a, a + BANK, DEPTH - 1.217, DEPTH + 0.199), CROWN + 0.217)
        x = (j - 1.5) * HALF / 2
        detail.block(data, detail.shape(f, x - 2.222, x + 2.222, -DEPTH - 1.293, -DEPTH + 0.051), CROWN)
        detail.block(
            data, detail.shape(f, x - 1.97, x + 1.97, -DEPTH - 2.539, -DEPTH - 1.0), 3.462, 3.174
        )
        if j != 3:
            left = a + BANK
            detail.block(
                data, detail.shape(f, left, left + GAP, DEPTH - 1.212, DEPTH - 0.19), CROWN, 0.61
            )


def bake(pack, data, drive):
    f = frame(pack)
    body = detail.shape(f, -HALF - 0.917, HALF + 0.917, -DEPTH - 2.566, DEPTH + 0.591)
    if body.distance(drive) < 0.877:
        raise ValueError("Check the residential tower setback")
    # Preserve the old contact IDs and move their LOD meshes in the same step.
    for source, dest in [((-2138.46, 239.6), (-39.07, -5.28)), ((-2145.28, 242.11), (-39.07, 4.25))]:
        detail.transplant(pack, data, source, detail.xy(f, *dest))
    planting = body.buffer(0.703)
    for row in pack.instances.get("shrub", ()):
        if planting.contains(Point(row[0], row[2])):
            row[0], row[2] = [
                round(v, 3) for v in detail.xy(f, -23.0 + (row[0] % 13), 12.145 + (row[2] % 0.947))
            ]
    pavement = body.buffer(0.82, join_style=2)
    f.mesh("paving").floor(pavement, 0.038, 0xDAD4C9, 4.3)
    for sign in (-1, 1):
        _gable(f.at(sign * HALF, 0, sign * pi / 2))
    _south(f.at(0, DEPTH))
    _rear(f.at(0, -DEPTH, pi))
    _roof(f)
    _contacts(f, data)
