"""Library and south quadrangle. Rebuilt from the nadir roof plan and public façade views."""

from facades import *
from yifu import mansard
from old_gate import raised

stone = mat("Jura", "c7c6c5")
cut = mat("PaleLimestone", "d7d7d5")
cap = mat("PolishedMarble", "e6e4df")
baseband = mat("Sandstone", "aeaead")
soffit = mat("Undercut", "827f7c")
gilt = mat("GoldLeaf", "ffdc74", "metal")
gilt_edge = mat("LetterEdge", "9b692c", "metal")
grey = mat("GreyGranite", "bfbfbf")
flute_dark = mat("Fluting", "b7b6b6")
flute_light = mat("FlutedRidge", "e1e0df")
seam = mat("MarbleJoint", "7f8082")
bronze_trim = mat("DarkReveal", "3d4349", "metal")
reflect = mat("ReflectiveSteel", "647483", "glass")
indigo = mat("LibraryGlass", "293a4d", "glass")
denim = mat("ReadingRoomGlass", "405369", "glass")
cloud = mat("SkyHighlight", "91a3b5", "glass")
bronzel = mat("CastBronze", "4a554a", "metal")
aged = mat("AntiqueBronze", "333d38", "metal")
patina = mat("Patina", "667266", "metal")
pave = mat("Paved", "d5cfc4")
grout = mat("PavingEdge", "bbb6ad")
border = mat("ChinaBlack", "776e66")
olive = mat("Holly", "4e6b34")
greenbright = mat("Juniper", "789446")
wood = mat("Bark", "66533e")
blueglass = mat("BlueGreyGlass", "648490", "glass")
agate = mat("PaleBlueGlass", "7998a4", "glass")
tiled = mat("Terrace", "a8a49b")
cerulean = mat("Sapphire", "729cbc", "glass")
leaf = mat("Planting", "425d30")


def casting(s, w, d, z, height, tw, td, col, lip=0.10):
    def contour(a, b, y):
        a *= 0.5
        b *= 0.5
        return [
            (x, v, y)
            for x, v in [
                (-a + lip, -b),
                (a - lip, -b),
                (a, -b + lip),
                (a, b - lip),
                (a - lip, b),
                (-a + lip, b),
                (-a, b - lip),
                (-a, -b + lip),
            ]
        ]

    P = contour(w, d, z)
    Q = contour(tw, td, z + height)
    for i in range(8):
        s.face(col, P[i - 1], P[i], Q[i], Q[i - 1])
    s.face(col, *Q)


def relief(s, w, h):
    for sign in (-1, 1):
        # Mirrored key-fret scrolls in raised bronze on all sides of the vessel.
        k = s.place(sign * w * 0.238, 0, 0.47 * h)
        p = [
            (0.06, -0.20),
            (0.18, -0.21),
            (0.19, 0.25),
            (-0.18, 0.25),
            (-0.175, -0.02),
            (0.08, -0.02),
            (0.08, 0.115),
            (-0.05, 0.115),
        ]
        k.loop(patina, [(sign * x * w, -0.026, y * h) for x, y in p], 0.036, 5, False)
        p = [
            (-0.19, -0.086),
            (-0.085, -0.086),
            (-0.085, -0.218),
            (-0.025, -0.218),
            (-0.025, -0.122),
            (0.092, -0.122),
        ]
        k.loop(bronzel, [(sign * x * w, -0.014, y * h) for x, y in p], 0.044, 5, False)
        k.tube(bronzel, (0, -0.009, 0), (0, -0.074, 0), 0.082, 9, 0.054, True)
    s.box(bronzel, 0, -0.018, 0.12, 0.082, 0.059, h * 0.84)
    for z in (0.12, h - 0.11):
        s.box(bronzel, 0, -0.024, z, w, 0.069, 0.061)


def tripod(s):
    # The real square ding has four narrow legs and two upright loop handles.
    s.box(border, 0, 0, 0.072, 3.02, 2.27, 0.069)
    for x in [-1.031, 1.031]:
        for y in [-0.638, 0.638]:
            s.cyl(aged, x, y, 0.142, 0.176, 0.36, 12, 0.155)
            s.cyl(bronzel, x, y, 0.501, 0.155, 0.53, 12, 0.20)
            for z in (0.32, 0.377, 0.805, 0.98):
                s.cyl(patina, x, y, z, 0.191, 0.034, 12)
            s.box(aged, x, y, 1.015, 0.433, 0.42, 0.235)
            a = s.place(x, y, 0, pi if y > 0 else 0)
            a.tube(bronzel, (0, -0.129, 1.112), (0, -0.28, 1.112), 0.108, 10, 0.081, True)
    casting(s, 2.14, 1.32, 1.05, 0.24, 2.58, 1.78, aged)
    casting(s, 2.58, 1.78, 1.29, 0.92, 2.58, 1.78, aged)
    casting(s, 2.59, 1.79, 2.21, 0.084, 2.83, 2.05, bronzel)
    casting(s, 2.84, 2.055, 2.294, 0.072, 2.84, 2.055, patina)
    s.floor(aged, 0, 0, 2.372, 2.47, 1.694)
    for j in range(4):
        a = s.place(angle=j * pi / 2)
        w, d = (2.38, 0.89) if j % 2 == 0 else (1.56, 1.29)
        relief(a.place(0, -d, 1.226), w, 1.012)
    for sign in [-1, 1]:
        h = s.place(sign * 1.145, 0, 2.366, sign * pi / 2)
        for x in [-0.36, 0.36]:
            h.box(bronzel, x, 0.02, 0, 0.122, 0.206, 0.542)
            h.box(patina, x, -0.09, 0.051, 0.061, 0.03, 0.424)
        h.box(bronzel, 0, 0.02, 0.54, 0.842, 0.203, 0.135, bottom=True)
        h.box(patina, 0, -0.09, 0.57, 0.792, 0.033, 0.052)
    s.rect_blocker(0, 0, 2.81, 1.97)


def planter(s):
    s.box(baseband, 0, 0, 0.072, 2.42, 2.42, 0.53)
    s.box(cut, 0, 0, 0.598, 2.59, 2.59, 0.158, bottom=True)
    s.cyl(soffit, 0, 0, 0.754, 0.726, 0.223, 18, 0.643)
    s.cyl(cut, 0, 0, 0.97, 0.633, 1.01, 18, 1.47)
    s.ring(cap, 0, 0, 1.948, 1.525, 0.138, 0.094, 18)
    s.cyl(wood, 0, 0, 1.936, 0.159, 0.833, 8)
    s.ball(olive, (0, 0, 3.201), 1.21, 1.21, 1.12, 10, 5)
    for j in range(9):
        a = j * TAU / 9
        s.ball(
            (olive, greenbright, leaf)[j % 3],
            (0.81 * cos(a), 0.81 * sin(a), 3.1 + 0.32 * cos(a * 3)),
            0.55,
            0.55,
            0.58,
            6,
            4,
        )
    s.rect_blocker(0, 0, 2.48, 2.48)


def plaza(m):
    # The service road is 11.8 m wide; leave the south verge open.
    m.floor(pave, 0, -64.61, 0.071, 31.64, 56.86)
    for x in span(13, 2.4):
        m.floor(grout, x, -64.61, 0.074, 0.018, 56.87)
    for y in span(23, 2.4, -64.61):
        m.floor(grout, 0, y, 0.075, 31.64, 0.018)
    for s in (-1, 1):
        for offset, stretch, width in [(5.23, 6.34, 0.98), (1.78, 3.79, 0.84)]:
            for k in (-1, 1):
                y0 = -68.56 + k * stretch
                end = -36.17 if k == 1 else -93.04
                m.floor(border, s * offset, (y0 + end) * 0.5, 0.081, width, abs(end - y0) + 0.016)
                m.floor(border, s * (offset + 2.041), y0, 0.082, 4.86, width)
            m.floor(border, s * (offset + 4.011), -68.56, 0.083, width, stretch * 2 + 0.88)
    tripod(m.place(0, -68.56))
    for s in (-1, 1):
        planter(m.place(7.66 * s, -34.95))
    m.box(pave, 0, -25.935, 0.003, 39.63, 16.71, 0.68)
    m.step(0, -25.935, 39.63, 16.71, 0.683)
    stairs(m.place(0, -34.29), 39.63, 2.89, 0.683, 5, False)
    for x in (-19.75, 19.75):
        m.rect_blocker(x, -34.12, 0.41, 5.93)
        m.box(baseband, x, -34.12, 0.04, 0.36, 5.93, 0.87)
        m.box(cut, x, -34.12, 0.91, 0.445, 6.14, 0.082)


def arched(s, w, h, z, col, full=False):
    """A round-topped light, full rim, fanlight and reveal, seen from -Y."""
    r = 0.5 * w
    base = z + h - r
    s.panel(soffit, 0, -0.017, z - 0.069, w + 0.21, h - r + 0.1)
    s.panel(col, 0, -0.059, z, w, h - r)
    s.panel(iron, 0, -0.089, base - 0.046, w, 0.067)
    for x in (-w / 2, w / 2):
        s.panel(baseband, x, -0.071, z, 0.178, h - r)
    count = 12 if full else 8
    for j in range(count):
        a = j * pi / count
        b = (j + 1) * pi / count

        def arcpoint(v, r0, d):
            return (r0 * cos(v), -d, base + r0 * sin(v))

        s.face(col, (0, -0.059, base), arcpoint(a, r, 0.059), arcpoint(b, r, 0.059))
        y = 0.416 if full else 0.118
        if full:
            s.face(
                soffit,
                arcpoint(a, r, 0.091),
                arcpoint(a, r, y),
                arcpoint(b, r, y),
                arcpoint(b, r, 0.091),
            )
        s.face(
            baseband,
            arcpoint(a, r + 0.107, y),
            arcpoint(b, r + 0.107, y),
            arcpoint(b, r, y),
            arcpoint(a, r, y),
        )
        s.face(
            cut,
            arcpoint(a, r + 0.239, y + 0.027),
            arcpoint(b, r + 0.239, y + 0.027),
            arcpoint(b, r + 0.107, y),
            arcpoint(a, r + 0.107, y),
        )
    if full:
        s.box(baseband, 0, -0.244, z + h - 0.035, 0.246, 0.499, 0.236, bottom=True)
        for sign in (-1, 1):
            s.box(grey, sign * (w * 0.5 + 0.097), -0.213, z, 0.178, 0.418, h - r, bottom=True)
    s.panel(frame, 0, -0.092, z, 0.055, h)
    s.panel(rim, 0, -0.099, z + (h - r) * 0.42, w, 0.056)
    s.box(
        baseband, 0, -0.196 if full else -0.057, z - 0.117, w + 0.306, 0.478 if full else 0.268, 0.097
    )


def rosette(s, z):
    # Recess in the stone spandrel, with a projecting raised annulus.
    for i in range(13):
        a = i * TAU / 13
        b = (i + 1) * TAU / 13

        def p(t, r, d):
            return (r * cos(t), -d, z + r * sin(t))

        s.face(soffit, p(a, 0.317, 0.378), p(b, 0.317, 0.378), p(b, 0.255, 0.421), p(a, 0.255, 0.421))
        s.face(cut, p(a, 0.255, 0.421), p(b, 0.255, 0.421), p(b, 0.203, 0.438), p(a, 0.203, 0.438))
        s.face(seam, p(a, 0.203, 0.438), p(b, 0.203, 0.438), p(b, 0.175, 0.384), p(a, 0.175, 0.384))


def mould(s, rings, count=24, half=False):
    for j in range(count):
        a = pi * (1 + j / count) if half else TAU * j / count
        b = pi * (1 + (j + 1) / count) if half else TAU * (j + 1) / count
        for (z, r, col), (zz, rr, _) in zip(rings, rings[1:]):
            s.face(
                col, arc(0, 0, z, r, a), arc(0, 0, z, r, b), arc(0, 0, zz, rr, b), arc(0, 0, zz, rr, a)
            )


def grooves(s, r, lo, height, count, start=0, angle=TAU):
    # A flute is a concave section and a thin land. Both have real depth.
    profile = [
        (0.0, 1.0, cut),
        (0.16, 0.947, cut),
        (0.47, 0.931, flute_dark),
        (0.78, 0.949, cut),
        (0.929, 1.0, flute_light),
        (1.0, 1.0, flute_light),
    ]
    for j in range(count):
        for (a, ra, col), (b, rb, _) in zip(profile, profile[1:]):
            A = arc(0, 0, lo, r * ra, start + (j + a) * angle / count)
            B = arc(0, 0, lo, r * rb, start + (j + b) * angle / count)
            s.face(col, A, B, add(B, (0, 0, height)), add(A, (0, 0, height)))


def pilaster(s, x, z, h, w=0.84, col=cut, full=False):
    if full:
        a = s.place(x, -0.261, z)
        grooves(a, 0.425 * w, 0.217, h - 0.632, 9, pi, pi)
        mould(
            a,
            [(0.004, 0.569, baseband), (0.166, 0.52, cut), (0.206, 0.446, cap), (0.252, 0.42, cut)],
            8,
            True,
        )
        mould(
            a,
            [
                (h - 0.502, 0.406, baseband),
                (h - 0.389, 0.445, cut),
                (h - 0.335, 0.536, cap),
                (h - 0.175, 0.581, cut),
                (h, 0.594, cap),
            ],
            8,
            True,
        )
    else:
        s.box(col, x, -0.126, z, w, 0.324, h, top=False)
        for level in (z, z + h - 0.254):
            s.panel(baseband, x, -0.367, level, w + 0.162, 0.238)
            s.panel(cap, x, -0.413, level + 0.17, w + 0.24, 0.111)


def elevation(s, w, n, rng, full=False, upperOnly=False):
    # Seven floors, the 4th and 7th with blind archivolts.
    step = (w - 0.85) / n
    for x in span(n, step):
        f = s.place(x, 0)
        for k in range(4 if upperOnly else 0, 7):
            z = 0.831 + 4.054 * k
            ww = min(2.68, step * (0.573 if full else 0.536))
            if k in [3, 6]:
                arched(f, ww, 2.911, z - 0.132, rng.choice((reflect, indigo, denim, denim)), full)
            else:
                windows(
                    f,
                    0,
                    z,
                    ww,
                    2.559,
                    rng,
                    cols=2,
                    sill=not full,
                    palette=(reflect, denim, indigo, denim),
                    blinds=False,
                    lightChance=0.015 if full else 0.059,
                )
                if full:
                    # Deep reveals, not lines painted over the façade.
                    f.box(baseband, 0, -0.219, z - 0.127, ww + 0.198, 0.449, 0.127, bottom=True)
                    f.panel(bronze_trim, 0, -0.092, z + 0.076, 0.061, 2.425)
                    f.panel(bronze_trim, 0, -0.091, z + 1.849, ww, 0.063)
                    for sign in (-1, 1):
                        f.box(
                            grey, sign * (ww * 0.5 + 0.075), -0.172, z, 0.148, 0.347, 2.564, top=False
                        )
                    if k in (1, 2, 4, 5):
                        f.box(stone, 0, -0.169, z + 2.559, step - 0.268, 0.375, 1.226, bottom=True)
                        rosette(f, z + 3.177)
            if full:
                width = (step - ww) * 0.5
                for sign in (-1, 1):
                    f.box(
                        stone,
                        sign * (step - width) * 0.5,
                        -0.132,
                        z - 0.301,
                        width - 0.072,
                        0.298,
                        3.966,
                        top=False,
                    )
                    f.panel(seam, sign * (step - width) * 0.5, -0.298, z + 2.831, width - 0.068, 0.016)
    for x in span(n + 1, step):
        if not upperOnly:
            pilaster(s, x, 0.57, 3.49, 0.83, cut)
            pilaster(s, x, 4.59, 11.27, 0.98, cut, full)
        pilaster(s, x, 16.59, 11.45, 0.98, cut, full)
    for z, h, d, c in [
        (0.10, 0.53, 0.21, baseband),
        (4.069, 0.294, 0.46, baseband),
        (4.353, 0.22, 0.601, cut),
        (15.81, 0.187, 0.53, soffit),
        (15.989, 0.41, 0.572, baseband),
        (16.353, 0.197, 0.681, cap),
        (28.08, 0.24, 0.496, baseband),
        (28.32, 0.256, 0.56, cap),
    ]:
        if upperOnly and z < 15.8:
            continue
        s.box(c, 0, -d * 0.64, z, w + 0.21, d * 1.398, h, bottom=True)


def pediment(s, z, w=2.62):
    s.box(cut, 0, -0.095, z, w, 0.828, 1.74)
    s.panel(blueglass, 0, -0.522, z + 0.16, w - 0.51, 1.31)
    s.panel(silver, 0, -0.53, z + 0.18, 0.049, 1.28)
    s.box(baseband, 0, -0.041, z + 1.61, w + 0.189, 1.093, 0.121, bottom=True)
    P = (-w / 2 - 0.126, -0.616, z + 1.741)
    Q = (w / 2 + 0.126, -0.616, z + 1.741)
    R = (0, -0.616, z + 2.39)
    s.face(cut, P, Q, R)
    for A, B in [(P, R), (R, Q)]:
        s.face(baseband, A, B, add(B, (0, 1.28, 0)), add(A, (0, 1.28, 0)))
        s.tube(cap, A, B, 0.079, 4)


def fluted(s):
    mould(
        s,
        [
            (0.68, 1.083, baseband),
            (0.886, 1.083, cap),
            (0.906, 0.996, grey),
            (0.994, 1.039, cut),
            (1.079, 1.029, cap),
            (1.175, 0.893, grey),
            (1.346, 0.845, cut),
            (1.389, 0.938, cap),
            (1.457, 0.87, cut),
            (1.491, 0.794, cut),
        ],
        28,
    )
    grooves(s, 0.843, 1.439, 13.503, 36)
    mould(
        s,
        [
            (14.863, 0.784, cut),
            (14.921, 0.901, grey),
            (15.034, 0.902, cap),
            (15.067, 0.931, baseband),
            (15.169, 0.922, cut),
            (15.279, 1.013, cut),
            (15.43, 1.065, cap),
            (15.591, 1.072, cut),
            (15.689, 1.12, cap),
            (15.837, 1.12, cut),
        ],
        28,
    )
    for h in (3.692, 6.046, 8.414, 10.736, 13.112):
        s.cyl(baseband, 0, 0, h, 0.845, 0.019, 36, cap=False)
    s.rect_blocker(0, 0, 2.107, 2.107)


def tower(s, w, d, rng, full=True, two=True):
    s.box(stone, 0, 0, -0.22, w, d, 28.944)
    mansard(s, w, d, 29.007, 4.307, 1.891)
    for j in range(4):
        a = s.place(angle=j * pi / 2)
        wid, dep = (w, d) if j % 2 == 0 else (d, w)
        f = a.place(0, -dep * 0.5)
        if j == 0 or ((j == 1 or j == 3) and two):
            elevation(f, wid, 3, rng, full and j == 0)
        if j % 2 == 0:
            pediment(f, 29.06, 2.81)
    s.floor(tiled, 0, 0, 33.329, w - 3.311, d - 3.311)


def portal(s, rng, front=True):
    s.panel(bronze_trim, 0, -0.025, 0.67, 30.61, 15.20)
    for k in range(4):
        h, z = (4.10, 0.697) if k == 0 else (3.043, 5.064 + 3.874 * (k - 1))
        for x in span(16, 1.895):
            s.panel(rng.choice((indigo, indigo, denim, denim, reflect)), x, -0.052, z, 1.851, h)
        for x in span(17, 1.895):
            s.panel(rim, x, -0.066, z, 0.055, h)
        s.panel(rim, 0, -0.082, z + h * 0.65, 30.438, 0.077)
        s.box(grey, 0, -0.181, z + h, 30.48, 0.403, 0.72 if k > 0 else 0.16, bottom=True)
        if k > 0:
            for x in span(15, 2.003):
                s.panel(soffit, x, -0.398, z + h + 0.019, 0.014, 0.682)
    for x in (-12.25, -8.16, -4.08, 4.08, 8.16, 12.25):
        p = s.place(x, -0.279, 0.683)
        grooves(p, 0.551, 0.31, 14.291, 10, pi, pi)
        mould(p, [(0.0, 0.692, baseband), (0.207, 0.699, cap), (0.331, 0.526, cut)], 9, True)
        mould(
            p,
            [(14.474, 0.535, grey), (14.589, 0.583, cap), (14.763, 0.749, cut), (15.245, 0.815, cut)],
            9,
            True,
        )
    storefront(s.place(0, -0.429), 8.12, 0.697, 3.84, 6)
    s.box(silver, 0, -0.337, 4.53, 8.68, 0.87, 0.202, bottom=True)
    for x in (-3.77, 3.77):
        s.box(rim, x, -0.621, 0.695, 0.098, 0.053, 3.824)
    for x in (-12.25, -8.16, -4.08, 4.08, 8.16, 12.25):
        fluted(s.place(x, -3.61))
    s.box(cut, 0, -2.49, 15.816, 31.96, 5.168, 0.415, bottom=True)
    s.box(cap, 0, -2.56, 16.197, 31.89, 5.259, 0.192, bottom=True)
    s.box(stone, 0, -2.55, 16.348, 31.54, 5.308, 12.268)
    for x in span(15, 2.038):
        s.box(seam, x, -2.587, 15.794, 0.021, 5.052, 0.022, bottom=True)
    for y in (-4.812, -3.211, -1.61):
        s.box(seam, 0, y, 15.796, 31.541, 0.018, 0.023, bottom=True)
    for x in span(7, 4.067):
        s.cyl(bronze_trim, x, -1.97, 15.771, 0.153, 0.047, 12)
        s.cyl(luminous, x, -1.97, 15.753, 0.113, 0.026, 12)
    f = s.place(0, -5.205)
    elevation(f, 31.54, 8, rng, True, True)
    for x in span(3, 4.207):
        for sign in (-1, 1):
            f.box(bronze_trim, x + 0.618 * sign, -1.036, 16.545, 0.035, 0.036, 2.068)
            for z in (16.792, 18.526):
                f.box(bronze_trim, x + 0.618 * sign, -0.691, z, 0.037, 0.732, 0.043, bottom=True)
        f.box(bronze_trim, x, -1.034, 16.552, 1.364, 0.064, 0.056)
    raised(
        f.place(0, -1.067),
        "图书馆",
        [(x, 17.838) for x in span(3, 4.207)],
        2.308,
        2.278,
        gilt,
        gilt_edge,
        depth=0.119,
    )
    for x in span(4, 4.16):
        pediment(f.place(x, 0), 29.074, 2.817)
    if not front:
        stairs(s, 31.64, 2.13, 0.693, 5, False)


def rooflight(m, z):
    m.box(rim, 0, 0.40, z, 24.97, 13.11, 0.48)
    for x in span(12, 2.04):
        for y in span(6, 2.09, 0.40):
            A = (x - 0.997, y - 1.02, z + 0.48)
            B = (x + 0.997, y - 1.02, z + 0.48)
            C = (x + 0.997, y + 1.02, z + 0.48)
            D = (x - 0.997, y + 1.02, z + 0.48)
            p = (x, y, z + 1.56)
            m.face(cerulean, A, B, p)
            m.face(sea, B, C, p)
            m.face(agate, C, D, p)
            m.face(blueglass, D, A, p)
    for j in (1, -1):
        m.box(cut, 0, 0.40 + j * 6.48, z + 0.36, 25.36, 0.31, 0.36)
        m.box(cut, j * 12.53, 0.40, z + 0.36, 0.17, 12.94, 0.34)


def make():
    m = Model("library", [-2386.63, 381.03], 6.953, ["862952701"])
    rng = random.Random(38)
    plaza(m)
    m.box(stone, 0, 0, -0.26, 31.66, 35.24, 28.93)
    m.box(stone, 0, 19.65, -0.133, 31.69, 5.24, 28.95)
    m.building_blocker(0, 2.33, 31.68, 39.90)
    portal(m.place(0, -17.62), rng)
    north = m.place(0, 22.27, 0, pi)
    elevation(north, 31.72, 8, rng, False)
    storefront(north.place(0, -0.34), 8.15, 0.679, 3.4, 6)
    stairs(north, 16.42, 2.61, 0.681, 5, False)
    north.box(putty, 0, -1.44, 4.57, 10.58, 3.01, 0.279, bottom=True)
    # The atrium skylight and condenser court are visible from the S8 fly-in.
    mansard(m, 31.76, 45.38, 29.005, 4.324, 1.943)
    m.floor(tiled, 0, 0, 33.345, 28.28, 41.78)
    rooflight(m, 33.37)
    for y in (12.44, 16.63):
        fanunit(m, -10.83, y, 33.39, 12, 1.429)
    for sign in (-1, 1):
        side = m.place(30.16 * sign, 0)
        side.box(stone, 0, 0, -0.23, 28.70, 37.36, 29.15)
        side.building_blocker(0, 0, 28.47, 37.18)
        elevation(side.place(14.35 * sign, 0, 0, sign * pi / 2), 37.36, 8, rng, False)
        for direction in (-1, 1):
            a = side.place(13.402 * sign, 12.11 * direction)
            a.box(cut, 0, 0, -0.18, 2.28, 2.91, 29.31)
            a.box(cap, 0, 0, 29.13, 2.43, 3.08, 0.271)
        roof(side, 28.70, 37.36, 28.935)
        side.floor(tiled, 0, 0, 28.998, 28.185, 36.942)
        for q in span(8, 3.484):
            side.floor(putty, q, 0, 29.011, 0.047, 36.78)
        for q in span(9, 3.86):
            side.floor(putty, 0, q, 29.013, 28.14, 0.049)
        core = m.place(sign * 20.35, 0.52)
        core.box(stone, 0, 0, 28.912, 7.84, 16.16, 3.372)
        roof(core, 7.84, 16.16, 32.285, 0.24)
        fanunit(side, 3.17 * sign, -5.288, 29.023, 3)
        for x in [-1.41, 4.11]:
            side.cyl(slate, x, 7.16, 29.032, 0.36, 0.766, 8, 0.451)
            side.cyl(silver, x, 7.16, 29.798, 0.552, 0.147, 8)
        for j in (-1, 1):
            outer = m.place(35.89 * sign, 25.43 * j, 0, pi if j > 0 else 0)
            tower(outer, 16.61, 16.63, rng, j < 0)
            outer.building_blocker(0, 0, 16.58, 16.63)
            inner = m.place(21.77 * sign, 16.61 * j, 0, pi if j > 0 else 0)
            tower(inner, 11.88, 12.59, rng, j < 0, False)
            inner.building_blocker(0, 0, 11.88, 12.56)
            if sign == -1 and j == 1:
                outer.box(silver, 2.82, 0, 33.355, 7.781, 12.265, 0.54)
    m.export()


if __name__ == "__main__":
    make()
